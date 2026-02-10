/*
 * Operating system kernel abstraction -- timers.
 *
 * Copyright (c) 2009-2015 The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef __OSKA_TIMER_H
#define __OSKA_TIMER_H

#define OSKA_TIMER_TYPEDEF typedef

#ifdef __OSKA_API_DOC
/**
 * @defgroup timer Timers
 *
 * A timer is an object which calls a user-supplied function at some
 * future time (the expiry time).  Timers may be cancelled before they
 * expire.
 */

/**
 * Implementation defined timer object.
 *
 * @ingroup timer
 */
OSKA_TIMER_TYPEDEF implementation_defined os_timer_t;

/**
 * Timer expiry function.
 *
 * The function called when a timer expires must be of this type.
 *
 * @param arg the argument supplied when the timer was initialized.
 *
 * @ingroup timer
 */
OSKA_TIMER_TYPEDEF void(*os_timer_func_t)(void *arg);

/**
 * Initialize a timer object.
 *
 * Callable from: thread context.
 *
 * @param timer the timer to initialize.
 * @param func  the function to call when the timer expires.
 * @param arg   the argument to pass to \e func.
 *
 * @ingroup timer
 */
void os_timer_init(os_timer_t *timer, os_timer_func_t func, void *arg);

/**
 * Destroy a timer object.
 *
 * If this timer function is currently being executed, this function
 * waits for it to complete before returning.
 *
 * Callable from: thread context.
 *
 * @param timer the timer to destroy.
 */
void os_timer_destroy(os_timer_t *timer);

/**
 * Set a timer's expiry time.
 *
 * This sets the time at which the timer will expire.  If the timer is
 * already set (but not expired) it is cancelled and reset with the
 * new time.  If the timer has expired, the timer is reset.
 *
 * Callable from: any context.
 *
 * @param timer      the timer to start.
 * @param expires_ms elapsed time (in milliseconds) until the timer expires.
 *
 * @ingroup timer
 */
void os_timer_set(os_timer_t *timer, unsigned long expires_ms);

/**
 * Cancel a timer.
 *
 * This cancels a timer that was previously started.  If the timer has
 * already expired this has no effect.
 *
 * Callable from: any context.
 *
 * @note The timer function may still be running after this function
 * returns.
 *
 * @param timer the timer to stop.
 *
 * @ingroup timer
 */
void os_timer_cancel(os_timer_t *timer);

#endif /* __OSKA_API_DOC */

OSKA_TIMER_TYPEDEF void(*os_timer_func_t)(void *arg);

#ifdef linux
#  include <../linux/oska_timer.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/timer.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/timer.h>
#else
#  error <oska/timer.h> not provided for this OS
#endif

#undef OSKA_TIMER_TYPEDEF
#endif /* #ifndef __OSKA_TIMER_H */
