/*
 *  LVDS Driver Wave1_5: hrtimer wrapper interface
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
 *   Changes History:
 *   Date                   Author                           Reason
 *   26.03.2013             Ovidiu Farauanu                  Initial check-in
 */

#ifndef LVDS_TIMER_H
#define LVDS_TIMER_H

/* Public Type */
typedef enum T_TimerType {
    TimerType_OneShotTimer  ,   /*!< Fire only once                 */
    TimerType_PeriodicTimer ,   /*!< Fires cyclically               */
    TimerType_SimpleTimer   ,   /*!< Does not fire (polling only)   */

    TimerType_MaxVal
} TimerType;

/**
 * Relative Time
 */
typedef int32_t     RelativeTime;

/**
 * Timer Handle
 */
typedef int    TimerHandle;

typedef void (*AsyncEventHandler)(TimerHandle timer_id);

/**
 * Creates a new timer.
 *
 * @param[in] timerType     The type of the timer
 *  TimerType_OneShotTimer   - fire only once
 *  TimerType_PeriodicTimer  - fires cyclically
 *  TimerType_SimpleTimer    - does not fire (polling only)
 *
 * @return
 *  (-ENOMEM)   : Not enough memory to create a new timer
 *  >= 0     : new timer ID
 */
int32_t Timer_create( TimerType timerType );
int32_t Timer_create_cb( TimerType timerType, AsyncEventHandler timer_cb );

/**
 * If the timer was created with type MonotonicTimer and you pass expiration
 * time value 0 then a default timer period of 100 us is used.
 *
 * @param[in] timer_id      The handle received at timer creation
 * @param[in] expiration    Relative expiration time in microseconds
 *
 * @return
 *      0       Success, timer started
 *      (-EINVAL)       Invalid timer ID
 */
int32_t Timer_start( TimerHandle timer_id, RelativeTime itime_us );

/**
 * Stops the given timer.
 *
 * @param[in] timer_id      The handle received at timer creation
 * @return
 *      0           Success
 *  (-EINVAL)   Invalid timer ID
 */
int32_t Timer_stop( TimerHandle timer_id );

/**
 * Restarts the given timer.
 *
 * If the timer was created with type MonotonicTimer and you pass expiration
 * time value 0 then a default timer period of 100 us is used.
 *
 * @param[in] timer_id
 * @param[in] itime_us
 * @return
 *          0       Success
 *          (-EINVAL)       Invalid timer ID
 */
int32_t Timer_restart( TimerHandle timer_id, RelativeTime itime_us );

/**
 * Tests if given timer is running. User must check return value before
 * booleanization.
 *
 * @param[in] timer_id      The handle received at timer creation
 * @return
 *      0       - Timer is stopped (you can booleanize this value)
 *      1       - Timer is running (you can booleanize this value)
 *      < 0     - Error:
 *          (-EINVAL)       Invalid timer ID (DO NOT booleanize this value)
 */
int32_t Timer_isRunning( TimerHandle timer_id );


/**
 * Reads expiration count for given timer.
 * Valid values are between 0 and (INT_MAX-1)
 *
 * @param[in] timer_id      The handle received at timer creation
 * @param[out] tick_count   The number of expirations (after terminal count INT_MAX-1 becomes 0)
 * @return
 *      0               Success
 *      (-EINVAL)       Invalid timer ID
 *      (-EPERM)        Timer not expired yet, operation failed.
 */
int32_t Timer_getTickCount( TimerHandle timer_id, int* tick_count );

/**
 * Blocks the calling thread until timer expires.
 * Returns the expire count. Timer count resets after (INT_MAX-1 )
 *
 * WARNING: Please make sure this function is not called from multiple threads
 * for the same timer handle.
 *
 * @param[in] timer_id      The handle received at timer creation
 * @return
 *      >= 0       Success, value of hit count, starting from 0
 *      (-EPERM)      Timer is not running
 *      (-EINVAL)     Invalid input parameter
 */
int32_t Timer_wait( TimerHandle timer_id );

/**
 * Reads remaining time from NOW to timer expiration.
 * The semantic of remaining time is the following:
 *      * positive integer if timer not expired yet
 *      * negative integer if timer expired already
 *
 * @param[in] timer_id      The handle received at timer creation
 * @param[out] remaining    Remaining time in microseconds
 * @return
 *      0           - Success
 *      (-EINVAL)   - Invalid timer ID
 */
int32_t Timer_getRemaining( TimerHandle timer_id, RelativeTime* remaining );

#endif /* LVDS_TIMER_H */


