/*
 * Operating system kernel abstraction -- mutexes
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
#ifndef __OSKA_MUTEX_H
#define __OSKA_MUTEX_H

#ifdef __OSKA_API_DOC
#define TYPEDEF typedef
/**
 * @defgroup mutex Mutexes
 */

/**
 * Implementation defined mutex object.
 *
 * @ingroup mutex
 */
TYPEDEF implementation_defined os_mutex_t;
#undef TYPEDEF

/**
 * Initialize a mutex.
 *
 * Callable from: thread context.
 *
 * @param mutex mutex to initialize.
 *
 * @ingroup mutex
 */
void os_mutex_init(os_mutex_t *mutex);

/**
 * Destroy a mutex, freeing any resources the OS may have allocated.
 *
 * Callable from: thread context.
 *
 * @param mutex the mutex to destroy.
 *
 * @ingroup mutex
 */
void os_mutex_destroy(os_mutex_t *mutex);

/**
 * Lock a mutex.
 *
 * Callable from: thread context.
 *
 * @param mutex the mutex to lock.
 *
 * @ingroup mutex
 */
void os_mutex_lock(os_mutex_t *mutex);

/**
 * Unlock a mutex.
 *
 * Callable from: thread context.
 *
 * @param mutex the mutex to unlock.
 *
 * @ingroup mutex
 */
void os_mutex_unlock(os_mutex_t *mutex);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_mutex.h>
#elif defined(ZSDE)
#  include <../zoran/mutex.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/mutex.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/mutex.h>
#else
#  error <oska/mutex.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_MUTEX_H */
