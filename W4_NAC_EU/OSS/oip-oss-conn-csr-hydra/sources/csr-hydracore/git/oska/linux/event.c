/*
 * Linux event functions.
 *
 * Copyright (c) 2009-2015 The Linux Foundation. All rights reserved.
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
#include <linux/module.h>
#include <linux/sched.h>

#include <oska/event.h>

void os_event_init(os_event_t *evt)
{
	init_waitqueue_head(&evt->wq);
	spin_lock_init(&evt->lock);
	evt->events = 0;
}
EXPORT_SYMBOL(os_event_init);

uint16_t os_event_wait(os_event_t *evt)
{
	uint16_t      e;
	unsigned long flags;

	wait_event(evt->wq, evt->events != 0);

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event_wait);

uint16_t os_event_wait_interruptible(os_event_t *evt)
{
	uint16_t      e;
	unsigned long flags;

	wait_event_interruptible(evt->wq, evt->events != 0);

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event_wait_interruptible);

uint16_t os_event_wait_timed(os_event_t *evt, unsigned timeout_ms)
{
	uint16_t      e;
	unsigned long flags;

	wait_event_interruptible_timeout(evt->wq,
					 evt->events != 0,
					 msecs_to_jiffies(timeout_ms));

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event_wait_timed);

void os_event_raise(os_event_t *evt, uint16_t events)
{
	unsigned long flags;

	spin_lock_irqsave(&evt->lock, flags);
	evt->events |= events;
	/*
	 * Call wake_up() with the spinlock held so we can be sure that
	 * 'evt' remains valid (even if 'evt' is on a thread's stack and
	 * kernel preemption is enabled).
	 */
	wake_up(&evt->wq);
	spin_unlock_irqrestore(&evt->lock, flags);
}
EXPORT_SYMBOL(os_event_raise);


void os_event32_init(os_event32_t *evt)
{
	init_waitqueue_head(&evt->wq);
	spin_lock_init(&evt->lock);
	evt->events = 0;
}
EXPORT_SYMBOL(os_event32_init);

uint32_t os_event32_wait(os_event32_t *evt)
{
	uint32_t      e;
	unsigned long flags;

	wait_event(evt->wq, evt->events != 0);

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event32_wait);

uint32_t os_event32_wait_interruptible(os_event32_t *evt)
{
	uint32_t      e;
	unsigned long flags;

	wait_event_interruptible(evt->wq, evt->events != 0);

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event32_wait_interruptible);

uint32_t os_event32_wait_timed(os_event32_t *evt, unsigned timeout_ms)
{
	uint32_t      e;
	unsigned long flags;

	wait_event_timeout(evt->wq,
			   evt->events != 0,
			   msecs_to_jiffies(timeout_ms));

	spin_lock_irqsave(&evt->lock, flags);
	e = evt->events;
	evt->events &= ~e;
	spin_unlock_irqrestore(&evt->lock, flags);

	return e;
}
EXPORT_SYMBOL(os_event32_wait_timed);

void os_event32_raise(os_event32_t *evt, uint32_t events)
{
	unsigned long flags;

	spin_lock_irqsave(&evt->lock, flags);
	evt->events |= events;
	/*
	 * Call wake_up() with the spinlock held so we can be sure that
	 * 'evt' remains valid (even if 'evt' is on a thread's stack and
	 * kernel preemption is enabled).
	 */
	wake_up(&evt->wq);
	spin_unlock_irqrestore(&evt->lock, flags);
}
EXPORT_SYMBOL(os_event32_raise);
