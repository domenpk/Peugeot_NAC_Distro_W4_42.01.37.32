/*
 * OSKA Linux implementation -- timers.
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
#ifndef __OSKA_LINUX_TIMER_H
#define __OSKA_LINUX_TIMER_H

#include <linux/kernel.h>
#include <linux/timer.h>
#include <linux/jiffies.h>

#define TYPEDEF typedef
TYPEDEF struct {
	os_timer_func_t   func;
	void              *arg;
	struct timer_list timer;
} os_timer_t;
#undef TYPEDEF

void os_timer_init(os_timer_t *timer, os_timer_func_t func, void *arg);

static inline void os_timer_destroy(os_timer_t *timer)
{
	del_timer_sync(&timer->timer);
}

static inline void os_timer_set(os_timer_t *timer, unsigned long expires_ms)
{
	mod_timer(&timer->timer, jiffies + msecs_to_jiffies(expires_ms));
}

static inline void os_timer_cancel(os_timer_t *timer)
{
	del_timer(&timer->timer);
}

#endif /* #ifndef __OSKA_LINUX_TIMER_H */
