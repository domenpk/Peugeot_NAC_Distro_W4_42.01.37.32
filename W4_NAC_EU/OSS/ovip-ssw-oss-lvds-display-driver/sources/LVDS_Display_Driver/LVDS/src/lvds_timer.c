/*
 *  LVDS Driver Wave1_5: hrtimer wrapper
 *  For more details look to LVDS_Network_Layer design object under LVDS_TimerManager.
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Changes History:
 *  Date                 Author                 Reason
 *  13.12.2014           Andrei Zanoaga         patched for kernel 3.10 (no device tree)
 *  26.03.2013           Ovidiu Farauanu        Initial check-in
 *  14.04.2014           Alexandru Oana         Fixed timer expiration
 *  24.04.2014           Alexandru Oana         Fixed timer expiration v2
 *  25.07.2014           Alexandru OANA         Fixed ICR A findings
 *  13.07.2015           Ionut Lismanu          Fixed get remaing timer function when timer expired(OvipRbt#39322)
 */
#include <linux/version.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/completion.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/limits.h>
#include <linux/sched.h>

#include "lvds_timer.h"

/* Uset to test timer module isolated */
/* #define TEST_TIMER*/

#define N_TIMERS            16U
#define INIT_EXPIRE_COUNT   (-1)
#define DEFAULT_ITIME_US    100U

#define NULL_PTR            0
#define ASSIGNED_PTR(x)     (NULL_PTR != (x))


/* Private */

typedef struct T_Timer {
    struct hrtimer      m_hr_timer;
    TimerType           m_timerType;    /* readonly after init */
    bool                m_running;
    int                 m_expire_count;
    int                 m_timeout;      /* readonly after start */

    wait_queue_head_t   m_waitq;
    bool                m_bcondition;

    struct mutex        m_timer_mutex;
    AsyncEventHandler   m_user_function;
    TimerHandle         m_timer_id;
} privTimer;

static privTimer        g_timers[N_TIMERS];
static int              g_last_timer = 0;

DEFINE_MUTEX(g_mutex);  /* statically initialized */

/**
 * Callback function. Used to be called by Linux HRTIMER module.
 * All timers created by this module use this function.
 */

/* function declaration */
static enum hrtimer_restart timer_expired( struct hrtimer* timer );
int32_t Timer_getRemaining( TimerHandle timer_id, RelativeTime* remaining );

/* code below */

/**
* @brief      Callback called on timer expiration.
* @param[in]  timer    timer
* @return     hrtimer_restart
*/
static enum hrtimer_restart timer_expired( struct hrtimer* timer )
{

    enum hrtimer_restart retval = HRTIMER_NORESTART;

    if (timer != NULL )
    {
        privTimer* target = container_of(timer, privTimer, m_hr_timer);
        if (target->m_running)    /* the timer is running */
        {
            target->m_expire_count = (target->m_expire_count + 1) % INT_MAX;
            if (ASSIGNED_PTR(target->m_user_function))
            {
                target->m_user_function(target->m_timer_id);
            }
            /* monotoic timers don't need to unlock waiting threads */
            if (TimerType_SimpleTimer != target->m_timerType)
            {
                target->m_bcondition = true;
                wake_up(&target->m_waitq);    /* unlock waiting thread */
            }
        }

        if (TimerType_PeriodicTimer == target->m_timerType)
        {
            hrtimer_forward_now(timer, ktime_set(0, target->m_timeout ));
            retval = HRTIMER_RESTART;
        }
    }
    /* not allowed to retrigger one shot timer */
    return retval;  /* default return value is HRTIMER_NORESTART */
}

/**
 * @brief      Creates a new timer.
 * @param[in]  timerType   The type of the timer
 *                         TimerType_OneShotTimer   - fire only once
 *                         TimerType_PeriodicTimer  - fires cyclically
 *                         TimerType_SimpleTimer    - does not fire (polling only)
 * @return      new timer ID(>=0), (-ENOMEM) - not enough memory to create a new timer
 */
int32_t Timer_create( TimerType timerType )
{
    return Timer_create_cb( timerType, NULL_PTR );
}


/**
 * @brief      Create a new timer callback.
 * @param[in]  timerType   The type of the timer
 * @param[in]  timer_cb    AsyncEventHandler
 * @return     new timer ID(>=0), (-ENOMEM) - not enough memory to create a new timer
 */
int32_t Timer_create_cb( TimerType timerType, AsyncEventHandler timer_cb )
{
    int32_t retval = (-ENOMEM);

    if (timerType < TimerType_MaxVal)
    {
        mutex_lock(&g_mutex);
        if ( g_last_timer < N_TIMERS )
        {
            privTimer* timer;

            /* get timer and go to next position */
            timer = &g_timers[g_last_timer];
            retval = g_last_timer;  /* SUCCESS */
            timer->m_timer_id = retval;
            g_last_timer++;
            mutex_unlock(&g_mutex);

            init_waitqueue_head(&timer->m_waitq);
            hrtimer_init(&timer->m_hr_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);

            timer->m_user_function      = timer_cb;
            timer->m_hr_timer.function  = &timer_expired;
            timer->m_timerType          = timerType;

            mutex_init(&timer->m_timer_mutex);
            mutex_lock(&timer->m_timer_mutex);
            {
                timer->m_expire_count       = INIT_EXPIRE_COUNT;
                timer->m_running            = false;
            }
            mutex_unlock(&timer->m_timer_mutex);
       }
       else
       {
            mutex_unlock(&g_mutex);
       }
    }
    /* by default (-ENOMEM) will be returned */
    return retval;
}

/**
 * @brief      If the timer was created with type MonotonicTimer and you pass expiration
 *             time value 0 then a default timer period of 100 us is used.
 * @param[in]  timer_id     The handle received at timer creation
 * @param[in]  expiration   Relative expiration time in microseconds
 * @return     0 on success - timer started, (-EINVAL) invalid timer ID
 */
int32_t Timer_start( TimerHandle timer_id, RelativeTime itime_us )
{
    int32_t retval  = (-EINVAL);

    if ( timer_id < g_last_timer )
    {
        privTimer* timer = &g_timers[timer_id];

        if ((TimerType_SimpleTimer == timer->m_timerType) && (0 == itime_us))
        {
            itime_us = DEFAULT_ITIME_US;
        }

        /* timer state change must be consitent */
        mutex_lock(&timer->m_timer_mutex);
        if (!timer->m_running)  /* timer is not running */
        {
            timer->m_timeout = (itime_us*1000);
            timer->m_bcondition = false;
            (void) hrtimer_start(&timer->m_hr_timer, ktime_set(0, timer->m_timeout), HRTIMER_MODE_REL);
            timer->m_running = true;
        }
        mutex_unlock(&timer->m_timer_mutex);

        retval = 0; /* SUCCESS */
    }

    return retval; /* default error code (-EINVAL) */
}

/**
 * @brief      Stops the given timer.
 * @param[in]  timer_id   the handle received at timer creation
 * @return     0 on success, (-EINVAL) invalid timer ID
 */
int32_t Timer_stop( TimerHandle timer_id )
{
    int32_t retval = (-EINVAL);

    if ( timer_id < g_last_timer )
    {
        privTimer* timer = &g_timers[timer_id];

        /* timer state change must be consistent */
        mutex_lock(&timer->m_timer_mutex);
        if (timer->m_running)
        {
            (void) hrtimer_cancel(&timer->m_hr_timer);
            timer->m_running       = false;
            timer->m_expire_count  = INIT_EXPIRE_COUNT;
        }
        mutex_unlock(&timer->m_timer_mutex);

        retval = 0; /* SUCCESS */
    }

    return retval;  /* default error code (-EINVAL) */
}

/**
 * @brief      Restarts the given timer.
 *             If the timer was created with type MonotonicTimer and you pass expiration
 *             time value 0 then a default timer period of 100 us is used.
 * @param[in]  timer_id   the handle for the timer
 * @param[in]  itime_us   for timeout
 * @return     0 on success, (-EINVAL) on invalid timer ID
 */
int32_t Timer_restart( TimerHandle timer_id, RelativeTime itime_us )
{
    int32_t retval = (-EINVAL);

    if ( timer_id < g_last_timer )
    {
        privTimer* timer = &g_timers[timer_id];

        if ((TimerType_SimpleTimer == timer->m_timerType) && (0 == itime_us))
        {
            itime_us = DEFAULT_ITIME_US;
        }

        mutex_lock(&timer->m_timer_mutex);
        {
            if (timer->m_running)
            {
                (void) hrtimer_cancel(&timer->m_hr_timer);
                timer->m_expire_count  = INIT_EXPIRE_COUNT;
            }
            /* at this point timer is stopped */

            timer->m_timeout = (itime_us*1000);
            timer->m_bcondition = false;
            (void) hrtimer_start(&timer->m_hr_timer, ktime_set(0, timer->m_timeout), HRTIMER_MODE_REL);
            timer->m_running = true;
        }
        mutex_unlock(&timer->m_timer_mutex);
        retval = 0;     /* SUCCESS */
    }
    return retval;  /* default error code (-EINVAL) */
}

/**
 * @brief      Tests if given timer is running. User must check return value before applying cast to bool.
 * @param[in]  timer_id      The handle received at timer creation
 * @return     0 when timer is stopped (you can cast to bool this value),
 *             1 when timer is running (you can cast to bool this value),
 *             < 0 on error, (-EINVAL) on invalid timer ID (DO NOT cast to bool this value)
 */
int32_t Timer_isRunning( TimerHandle timer_id )
{
    int32_t retval = (-EINVAL);

    if ( timer_id < g_last_timer )
    {
        retval = (int32_t) g_timers[timer_id].m_running;    /* SUCCESS */
    }

    return retval;  /* default error code (-EINVAL) */
}

/**
 * @brief       Reads expiration count for given timer.
 *              Valid values are between 0 and (INT_MAX-1)
 * @param[in]   timer_id      The handle received at timer creation
 * @param[out]  tick_count   The number of expirations (after terminal count INT_MAX-1 becomes 0)
 * @return      0 on success, (-EINVAL) - invalid timer ID, (-EPERM)-timer not expired yet,
 * 				operation failed.
 */
int32_t Timer_getTickCount( TimerHandle timer_id, int* tick_count )
{
    int32_t retval = (-EINVAL);

    if (timer_id < g_last_timer)
    {
        if (ASSIGNED_PTR(tick_count))
        {
            int count_val = g_timers[timer_id].m_expire_count;
            if (count_val >= 0)
            {
                (*tick_count) = count_val;
                retval = 0;     /* SUCCESS */
            }
            else
            {
                retval = (-EPERM);  /* not expired yet, operation failed */
            }
        }
    }

    return retval;  /* default error code (-EINVAL) */
}

/**
 * @brief      Blocks the calling thread until timer expires.
 *             Returns the expire count. Timer count resets after (INT_MAX-1 )
 *             \nWARNING: Please make sure this function is not called from multiple threads
 *             for the same timer handle.
 * @param[in]  timer_id      The handle received at timer creation
 * @return     >= 0 on success, value of hit count, starting from 0
 *             (-EPERM) - timer is not running,(-EINVAL) - invalid input parameter
 */
int32_t Timer_wait( TimerHandle timer_id )
{
    int32_t retval      = (-EINVAL);

    if (timer_id < g_last_timer)
    {
        privTimer* timer = &g_timers[timer_id];

        if (timer->m_running)
        {
            /* don't need to wait for monotonic timers */
            if (TimerType_SimpleTimer != timer->m_timerType)
            {
                wait_event_interruptible(timer->m_waitq, timer->m_bcondition);
                timer->m_bcondition = false;
            }
            retval      = timer->m_expire_count;    /* SUCCESS */

            if (TimerType_OneShotTimer == timer->m_timerType)
            {
                timer->m_running       = false;
                timer->m_expire_count  = INIT_EXPIRE_COUNT;
            }
        }
        else
        {
            /* timer is not running, nothing to wait */
            retval = (-EPERM);
        }
    }
    return retval;  /* default error code (-EINVAL) */
}

/**
 * @brief       Reads remaining time from NOW to timer expiration.
 *              Supports slots within maximum 1 second
 *              The semantic of remaining time is the following:
 *              * positive integer if timer not expired yet
 *              * negative integer if timer expired already
 * @param[in]   timer_id    The handle received at timer creation
 * @param[out]  remaining   Remaining time in microseconds
 * @return      0 on success,(-EINVAL) - invalid timer ID
 */
int32_t Timer_getRemaining( TimerHandle timer_id, RelativeTime* remaining )
{
    int32_t retval = (-EINVAL);

    if ((timer_id < g_last_timer) && ASSIGNED_PTR(remaining))
    {
        struct timeval tv = ktime_to_timeval( hrtimer_expires_remaining(&g_timers[timer_id].m_hr_timer) );

        /* timer expired */
        if( tv.tv_sec < 0 )
        {
            (*remaining)      = 0;    /* remaining time (microseconds) */
        }
        else
        {
            (*remaining)      = tv.tv_usec;    /* remaining time (microseconds) */
        }

        retval = 0; /* SUCCESS */
    }

    return retval;  /* default failure code (-EINVAL) */
}
