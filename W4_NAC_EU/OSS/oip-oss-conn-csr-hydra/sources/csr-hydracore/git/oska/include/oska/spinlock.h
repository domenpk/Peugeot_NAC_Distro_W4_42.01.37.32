/*
 * Operating system kernel abstraction -- spinlocks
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
#ifndef __OSKA_SPINLOCK_H
#define __OSKA_SPINLOCK_H

#ifdef __OSKA_API_DOC
#define TYPEDEF typedef
/**
 * @defgroup spinlock Spinlocks
 */

/**
 * Implementation defined spinlock object.
 *
 * @ingroup spinlock
 */
TYPEDEF implementation_defined os_spinlock_t;
#undef TYPEDEF

/**
 * Initialize a spinlock.
 *
 * Callable from: thread context.
 *
 * @param lock pointer to the spinlock to initialize.
 *
 * @ingroup spinlock
 */
void os_spinlock_init(os_spinlock_t *lock);

/**
 * Destroy a spinlock, freeing any resources the OS may have allocated.
 *
 * Callable from: thread context.
 *
 * @param lock pointer to the spinlock to destroy.
 *
 * @ingroup spinlock
 */
void os_spinlock_destroy(os_spinlock_t *lock);

/**
 * Lock a spinlock and disable interrupts (after saving the interrupt
 * state).
 *
 * Callable from: any context.
 *
 * @param lock      pointer to the spinlock to lock.
 * @param int_state for saved interrupt state.
 *
 * @ingroup spinlock
 */
void os_spinlock_lock_intsave(os_spinlock_t *lock, os_int_status_t *int_state);

/**
 * Unlock a spinlock, restoring the prior interrupt state.
 *
 * Callable from: any context.
 *
 * @param lock      spinlock to unlock.
 * @param int_state interrupt state to restore.
 *
 * @ingroup spinlock
 */
void os_spinlock_unlock_intrestore(os_spinlock_t *lock, os_int_status_t *int_state);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_spinlock.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/spinlock.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/spinlock.h>
#else
#  error <oska/spinlock.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_SPINLOCK_H */
