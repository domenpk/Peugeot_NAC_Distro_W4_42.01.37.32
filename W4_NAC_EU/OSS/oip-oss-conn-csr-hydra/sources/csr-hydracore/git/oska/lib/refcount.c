/*
 * OSKA generic implementation -- reference counting.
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
#include <oska/spinlock.h>
#include <oska/refcount.h>
#include <oska/types.h>

void os_refcount_init(os_refcount_t *refcount, os_refcount_callback_f func, void *arg)
{
	os_spinlock_init(&refcount->lock);
	refcount->count = 1;
	refcount->func  = func;
	refcount->arg   = arg;
}

void os_refcount_destroy(os_refcount_t *refcount)
{
	os_spinlock_destroy(&refcount->lock);
}

void os_refcount_get(os_refcount_t *refcount)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&refcount->lock, &istate);
	refcount->count++;
	os_spinlock_unlock_intrestore(&refcount->lock, &istate);
}

void os_refcount_put(os_refcount_t *refcount)
{
	bool            is_zero;
	os_int_status_t istate;

	os_spinlock_lock_intsave(&refcount->lock, &istate);
	refcount->count--;
	is_zero = refcount->count == 0;
	os_spinlock_unlock_intrestore(&refcount->lock, &istate);

	if (is_zero)
		refcount->func(refcount->arg);
}
