/*
 * Linux thread functions.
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
#include <linux/module.h>

#include <oska/thread.h>

static int thread_func(void *data)
{
	os_thread_t *thread = data;

	thread->func(thread->arg);

	/*
	 * kthread_stop() cannot handle the thread exiting while
	 * kthread_should_stop() is false, so sleep until kthread_stop()
	 * wakes us up.
	 */
	set_current_state(TASK_INTERRUPTIBLE);
	if (!kthread_should_stop())
		schedule();

	return 0;
}

int os_thread_create(os_thread_t *thread, const char *name, void (*func)(void *), void *arg)
{
	thread->func = func;
	thread->arg = arg;

	thread->stop = 0;

	thread->task = kthread_run(thread_func, thread, name);
	if (IS_ERR(thread->task))
		return PTR_ERR(thread->task);
	return 0;
}
EXPORT_SYMBOL(os_thread_create);

void os_thread_stop(os_thread_t *thread, os_event_t *evt)
{
	/*
	 * Stop flag must be set before the event is raised so
	 * kthread_should_stop() cannot be used.
	 */
	thread->stop = 1;

	if (evt)
		os_event_raise(evt, ~0);

	kthread_stop(thread->task);
}
EXPORT_SYMBOL(os_thread_stop);

int os_thread_should_stop(os_thread_t *thread)
{
	return thread->stop;
}
EXPORT_SYMBOL(os_thread_should_stop);
