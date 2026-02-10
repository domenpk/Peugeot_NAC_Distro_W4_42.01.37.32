/*
 * OSKA Linux implementation -- events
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
#ifndef __OSKA_LINUX_EVENT_H
#define __OSKA_LINUX_EVENT_H

#include <linux/kernel.h>
#include <linux/wait.h>
#include <linux/spinlock.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TYPEDEF typedef
TYPEDEF struct {
	wait_queue_head_t wq;
	spinlock_t        lock;
	uint16_t          events;
} os_event_t;

TYPEDEF struct {
	wait_queue_head_t wq;
	spinlock_t        lock;
	uint32_t          events;
} os_event32_t;
#undef TYPEDEF

void os_event_init(os_event_t *evt);

static inline void os_event_destroy(os_event_t *evt __attribute__((unused)))
{
}

uint16_t os_event_wait(os_event_t *evt);
uint16_t os_event_wait_interruptible(os_event_t *evt);
uint16_t os_event_wait_timed(os_event_t *evt, unsigned timeout_ms);
void os_event_raise(os_event_t *evt, uint16_t events);


void os_event32_init(os_event32_t *evt);

static inline void os_event32_destroy(os_event32_t *evt __attribute__((unused)))
{
}

uint32_t os_event32_wait(os_event32_t *evt);
uint32_t os_event32_wait_interruptible(os_event32_t *evt);
uint32_t os_event32_wait_timed(os_event32_t *evt, unsigned timeout_ms);
void os_event32_raise(os_event32_t *evt, uint32_t events);

#ifdef __cplusplus
} // extern "C"
#endif

#endif /* #ifndef __OSKA_LINUX_EVENT_H */
