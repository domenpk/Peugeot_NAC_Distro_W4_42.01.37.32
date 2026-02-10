#ifndef CSR_FRAMEWORK_EXT_TYPES_H__
#define CSR_FRAMEWORK_EXT_TYPES_H__
/*****************************************************************************

        Copyright (c) 2015 The Linux Foundation.All rights reserved.


        Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

        NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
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
*****************************************************************************/

#include "csr_synergy.h"
#include "csr_types.h"

#ifdef __KERNEL__
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#else
#include <pthread.h>
#include <time.h>
#include <signal.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __KERNEL__

struct CsrEvent
{
    /* wait_queue for waking the kernel thread */
    wait_queue_head_t wakeup_q;
    spinlock_t        lock;
    unsigned long     lock_flag;
    unsigned int      wakeup_flag;
};

typedef struct CsrEvent CsrEventHandle;
typedef struct semaphore CsrMutexHandle;
typedef struct task_struct *CsrThreadHandle;

#define CSR_HAVE_SPINLOCK
typedef struct
{
    spinlock_t    lock;
    unsigned long flags;
} CsrSpinlock;

#define CSR_SPINLOCK_DEFINE(lock__) CsrSpinlock lock__ = {__SPIN_LOCK_INITIALIZER(lock), 0}
#define CsrSpinlockCreate(lock__) spin_lock_init(&(lock__)->lock)
#define CsrSpinlockDestroy(lock__)
#define CsrSpinlockLock(lock__) spin_lock_irqsave(&(lock__)->lock, (lock__)->flags)
#define CsrSpinlockUnlock(lock__) spin_unlock_irqrestore(&(lock__)->lock, (lock__)->flags)

#define CSR_HAVE_TIMER
typedef struct timer_list CsrTimerHandle;

#define CSR_THREAD_POLICY_REALTIME ((CsrUint16) 0x8000)

#else /* __KERNEL __ */

struct CsrEvent
{
    pthread_cond_t  event;
    pthread_mutex_t mutex;
    CsrUint32       eventBits;
};

typedef struct CsrEvent CsrEventHandle;
typedef pthread_mutex_t CsrMutexHandle;
typedef pthread_t CsrThreadHandle;

#define CSR_HAVE_TIMER
typedef timer_t CsrTimerHandle;

#endif /* __KERNEL__ */

#ifdef __cplusplus
}
#endif

#endif
