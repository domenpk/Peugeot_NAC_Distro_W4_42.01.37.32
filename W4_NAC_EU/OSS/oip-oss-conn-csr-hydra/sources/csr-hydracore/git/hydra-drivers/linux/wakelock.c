/*
 * Hydra driver -- Android platform wakelock support.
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

#include <hydra/wakelock.h>
#include <oska/trace.h>
#include <oska/util.h>
#include <linux/jiffies.h>

void hydra_wake_lock(struct hydra_wakelock *wl)
{
#ifdef CONFIG_HAS_WAKELOCK
	unsigned long flags;

	if (wl == NULL) {
		os_trace_err("Failed to take wakelock, wl is NULL");
		return;
	}
	spin_lock_irqsave(&wl->hydra_wl_spinlock, flags);
	if (!wl->hydra_wl_counter)
		wake_lock(&wl->hydra_wl);

	wl->hydra_wl_counter++;
	spin_unlock_irqrestore(&wl->hydra_wl_spinlock, flags);
#else
	OS_UNUSED_PARAMETER(wl);
#endif
}

void hydra_wake_unlock(struct hydra_wakelock *wl)
{
#ifdef CONFIG_HAS_WAKELOCK
	unsigned long flags;

	if (wl == NULL) {
		os_trace_err("Failed to unlock the wakelock, wl is NULL");
		return;
	}
	spin_lock_irqsave(&wl->hydra_wl_spinlock, flags);

	if (wl->hydra_wl_counter) {
		wl->hydra_wl_counter--;
		if (!wl->hydra_wl_counter)
			wake_unlock(&wl->hydra_wl);
	} else {
		os_trace_err("Wakelock has already released!");
	}
	spin_unlock_irqrestore(&wl->hydra_wl_spinlock, flags);
#else
	OS_UNUSED_PARAMETER(wl);
#endif
}

void hydra_wake_lock_timeout(struct hydra_wakelock *wl, int timeout)
{
#ifdef CONFIG_HAS_WAKELOCK
	if (wl == NULL) {
		os_trace_err("Failed to take wakelock timeout, wl is NULL");
		return;
	}
	wake_lock_timeout(&wl->hydra_wl, msecs_to_jiffies(timeout));
#else
	OS_UNUSED_PARAMETER(wl);
	OS_UNUSED_PARAMETER(timeout);
#endif
}

int hydra_is_wake_lock_active(struct hydra_wakelock *wl)
{
#ifdef CONFIG_HAS_WAKELOCK
	if (wl == NULL) {
		os_trace_err("Failed to check wakelock status, wl is NULL");
		return 0;
	}

	if (wake_lock_active(&wl->hydra_wl))
		return 1;
#else
	OS_UNUSED_PARAMETER(wl);
#endif
	return 0;
}

void hydra_wake_lock_exit(struct hydra_wakelock *wl)
{
#ifdef CONFIG_HAS_WAKELOCK
	if (wl == NULL) {
		os_trace_err("Failed to destroy the wakelock, wl is NULL");
		return;
	}

	wake_lock_destroy(&wl->hydra_wl);
#else
	OS_UNUSED_PARAMETER(wl);
#endif
}

void hydra_wake_lock_init(struct hydra_wakelock *wl, char *name)
{
#ifdef CONFIG_HAS_WAKELOCK
	if (wl == NULL) {
		os_trace_err("Failed to init the wakelock, wl is NULL");
		return;
	}
	wake_lock_init(&wl->hydra_wl, WAKE_LOCK_SUSPEND, name);
	spin_lock_init(&wl->hydra_wl_spinlock);
#else
	OS_UNUSED_PARAMETER(wl);
	OS_UNUSED_PARAMETER(name);
#endif
}
