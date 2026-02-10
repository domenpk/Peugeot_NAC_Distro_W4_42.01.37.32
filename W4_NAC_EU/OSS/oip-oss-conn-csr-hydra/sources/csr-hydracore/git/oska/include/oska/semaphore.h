/*
 * Operating system kernel abstraction -- semaphores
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
#ifndef __OSKA_SEMAPHORE_H
#define __OSKA_SEMAPHORE_H

#ifdef __OSKA_API_DOC
#define TYPEDEF typedef
/**
 * @defgroup semaphore Semaphores
 */

/**
 * Implementation defined semaphore object.
 */
TYPEDEF implementation_defined os_semaphore_t;
#undef TYPEDEF

/**
 * Initialize a semaphore to zero.
 *
 * Callable from: thread context.
 *
 * @param sem semaphore to initialize.
 *
 * @ingroup semaphore
 */
void os_semaphore_init(os_semaphore_t *sem);

/**
 * Destroy a semaphore.
 *
 * Destroy a semaphore previously initialized with
 * os_semaphore_init(), freeing any associated resources.
 *
 * Callable from: thread context.
 *
 * @param sem semaphore to destroy
 *
 * @ingroup semaphore
 */
void os_semaphore_destroy(os_semaphore_t *sem);

/**
 * Wait for an event to be posted to the semaphore.
 *
 * Callable from: thread context.
 *
 * @param sem semaphore to wait on.
 *
 * @ingroup semaphore
 */
void os_semaphore_wait(os_semaphore_t *sem);

/**
 * Wait for an event to be posted to the semaphore, or some time has
 * elapsed.
 *
 * Callable from: thread context.
 *
 * @param sem     semaphore to wait on
 * @param time_ms maximum time to wait (in ms).
 *
 * @return 0 the the semaphore was posted.
 * @return -ETIMEDOUT if the maximum time to wait was exceeded.
 *
 * @ingroup semaphore
 */
int os_semaphore_wait_timed(os_semaphore_t *sem, int time_ms);

/**
 * Post an event to a semaphore, waking at least one of the threads
 * waiting on it.
 *
 * Callable from: any context.
 *
 * @param sem semaphore to post to.
 *
 * @ingroup semaphore
 */
void os_semaphore_post(os_semaphore_t *sem);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_semaphore.h>
#elif defined(ZSDE)
#  include <../zoran/semaphore.h>
#else
#  error <oska/semaphore.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_SEMAPHORE_H */
