/*
 * Operating system kernel abstraction -- timing
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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
#ifndef __OSKA_TIME_H
#define __OSKA_TIME_H

#ifdef __OSKA_API_DOC
/**
 * @defgroup time Timing and delays
 */

/**
 * Return the current time (since an arbitrary point) in milliseconds.
 *
 * The resolution depends on the OS but would typically be 10 ms or
 * better.
 *
 * Callable from: any context.
 *
 * @return current time in ms.
 *
 * @ingroup time
 */
unsigned long os_current_time_ms(void);

/**
 * Sleep for a minimum length of time.
 *
 * Callable from: thread context.
 *
 * @param ms minimum time to sleep (in ms).
 *
 * @ingroup time
 */
int os_sleep_ms(unsigned ms);

/**
 * Delay a minimum length of time.
 *
 * This may busy-wait and should not be used for long delays (use
 * os_sleep_ms() instead).
 *
 * Callable from: any context.
 *
 * @param us minimum time to delay (in us).
 *
 * @ingroup time
 */
int os_delay_us(unsigned us);

/**
 * Check if some time has elapsed.
 *
 * Callable from: any context.
 *
 * @param a a time returned by os_current_time_ms().
 * @param b a time returned by os_current_time_ms().
 *
 * @return true if time a is after time b.
 *
 * @ingroup time
 */
bool os_time_after(unsigned long a, unsigned long b);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_time.h>
#elif defined(ZSDE)
#  include <../zoran/time.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/time.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/time.h>
#else
#  error <oska/time.h> not provided for this OS
#endif

/*
 * A platform might provide a better implementation of os_time_after()
 * (e.g., with stronger type checking).
 */
#ifndef os_time_after
#  define os_time_after(a, b) ((long)(b) - (long)(a) < 0)
#endif

#endif /* #ifndef __OSKA_TIME_H */
