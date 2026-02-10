/*
 * OSKA Linux implementation -- spinlocks
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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
#ifndef __OSKA_LINUX_SPINLOCK_H
#define __OSKA_LINUX_SPINLOCK_H

#include <linux/kernel.h>
#include <linux/spinlock.h>

#define TYPEDEF typedef
TYPEDEF spinlock_t os_spinlock_t;
TYPEDEF unsigned long os_int_status_t;
#undef TYPEDEF

static inline void os_spinlock_init(os_spinlock_t *lock)
{
	spinlock_t *l = (spinlock_t *)lock;

	spin_lock_init(l);
}

static inline void os_spinlock_destroy(os_spinlock_t *lock __attribute__((unused)))
{
	/* no op */
}

static inline void os_spinlock_lock_intsave(os_spinlock_t   *lock,
					    os_int_status_t *int_state)
{
	spinlock_t *l = (spinlock_t *)lock;

	spin_lock_irqsave(l, *int_state);
}

static inline void os_spinlock_unlock_intrestore(os_spinlock_t   *lock,
						 os_int_status_t *int_state)
{
	spinlock_t *l = (spinlock_t *)lock;

	spin_unlock_irqrestore(l, *int_state);
}

#endif /* #ifndef __OSKA_LINUX_SPINLOCK_H */
