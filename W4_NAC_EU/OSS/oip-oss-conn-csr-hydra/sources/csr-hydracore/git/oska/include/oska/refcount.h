/*
 * Operating system kernel abstraction -- reference counting.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#ifndef __OSKA_REFCOUNT_H
#define __OSKA_REFCOUNT_H

#include <oska/spinlock.h>

#define OSKA_REFCOUNT_TYPEDEF typedef

/**
 * @defgroup refcount Reference Counting
 *
 * A reference count is an atomic counter.  A callback function is
 * called whenever the count reaches zero.
 *
 * A generic implementation is provided that is suitable for all
 * platforms that support the spinlock API in <oska/spinlock.h> (see
 * \ref spinlock).
 */
OSKA_REFCOUNT_TYPEDEF void(*os_refcount_callback_f)(void *arg);

struct __os_refcount_impl {
	unsigned               count;
	os_spinlock_t          lock;
	os_refcount_callback_f func;
	void                   *arg;
};

/**
 * A reference count object.
 *
 * @ingroup refcount
 */
OSKA_REFCOUNT_TYPEDEF struct __os_refcount_impl os_refcount_t;

/**
 * Initialize a reference count to 1.
 *
 * Initialized reference counts must be destroyed by calling
 * os_refcount_destroy().
 *
 * @param refcount the reference count.
 * @param func     the function which will be called when the
 *                 reference count reaches 0.
 * @param arg      an argument to pass to func.
 *
 * @ingroup refcount
 */
void os_refcount_init(os_refcount_t *refcount, os_refcount_callback_f func, void *arg);

/**
 * Destroy a reference count object.
 *
 * @param refcount the reference count.
 *
 * @ingroup refcount
 */
void os_refcount_destroy(os_refcount_t *refcount);

/**
 * Atomically increase the reference count by 1.
 *
 * @param refcount the reference count.
 *
 * @ingroup refcount
 */
void os_refcount_get(os_refcount_t *refcount);

/**
 * Atomically decrease the reference count by 1.
 *
 * The callback function passed to the call to os_refcount_init() is
 * called if the count was decreased to zero.
 *
 * @param refcount the reference count.
 *
 * @ingroup refcount
 */
void os_refcount_put(os_refcount_t *refcount);

#undef OSKA_REFCOUNT_TYPEDEF
#endif /* #ifndef __OSKA_REFCOUNT_H */
