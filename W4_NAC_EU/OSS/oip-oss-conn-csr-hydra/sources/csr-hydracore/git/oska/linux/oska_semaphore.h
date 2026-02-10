/*
 * OSKA Linux implementation -- semaphores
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
#ifndef __OSKA_LINUX_SEMAPHORE_H
#define __OSKA_LINUX_SEMAPHORE_H

#include <linux/kernel.h>

#include <linux/kernel-compat.h>

#define TYPEDEF typedef
TYPEDEF struct semaphore os_semaphore_t;
#endif

static inline void os_semaphore_init(os_semaphore_t *sem)
{
	sema_init(sem, 0);
}

static inline void os_semaphore_destroy(os_semaphore_t *sem)
{
}

static inline void os_semaphore_wait(os_semaphore_t *sem)
{
	down(sem);
}

/*
 * down_timeout() was added in 2.6.26 with the generic semaphore
 * implementation.  For now, only support it on recent kernels as
 * semaphores may be replaced by an event API that would be
 * implemented with wait_event(), and wait_event_timeout().
 */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 26)

static inline int os_semaphore_wait_timed(os_semaphore_t *sem,
					  int            time_ms)
{
	if (down_timeout(sem, msecs_to_jiffies(time_ms)) < 0)
		return -ETIMEDOUT;
	return 0;
}

#else

#define OSKA_OS_SEM_WAIT_MS 1

static inline int os_semaphore_wait_timed(os_semaphore_t *sem, int time_ms)
{

	unsigned long now = jiffies;

	do {
		if (!down_trylock(sem))
			return 0;
		msleep(OSKA_OS_SEM_WAIT_MS);
	} while (time_before(jiffies, now + msecs_to_jiffies(time_ms)));

	return -ETIMEDOUT;
}

#endif

static inline void os_semaphore_post(os_semaphore_t *sem)
{
	up(sem);
}

#endif /* __OSKA_LINUX_SEMAPHORE_H */
