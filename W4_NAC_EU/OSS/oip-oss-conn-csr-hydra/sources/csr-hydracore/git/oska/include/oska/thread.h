/*
 * Operating system kernel abstraction -- threading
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
#ifndef __OSKA_THREAD_H
#define __OSKA_THREAD_H

#include <oska/event.h>

#ifdef __OSKA_API_DOC
#define TYPEDEF typedef
/**
 * @defgroup thread Threading
 *
 * Threading support depends on the event API provided by
 * <oska/event.h> (see \ref event).
 */

/**
 * Implementation defined thread object.
 *
 * @ingroup thread
 */
TYPEDEF implementation_defined os_thread_t;
#undef TYPEDEF

/**
 * Create and start a thread.
 *
 * The thread function should call os_thread_should_stop() and return
 * when it returns true.
 *
 * Callable from: thread context.
 *
 * @param thread pointer to OS-specific thread data.
 * @param name   thread name.
 * @param func   thread entry-point function.
 * @param arg    argument for func.
 *
 * @return 0 on success; negative error code otherwise.
 *
 * @ingroup thread
 */
int os_thread_create(os_thread_t *thread, const char *name, void (*func)(void *), void *arg);

/**
 * Stop a thread and wait for it to exit.
 *
 * If \a evt is non-NULL it will be posted to awaken the thread. The
 * thread will also be awakened if it's asleep (in a os_sleep_ms()
 * call for example).
 *
 * Callable from: thread context.
 *
 * @param thread the thread to stop.
 * @param evt    a event to raise to awaken the thread, may be NULL.
 *
 * @return 0 on success; -ve otherwise.
 *
 * @ingroup thread
 */
void os_thread_stop(os_thread_t *thread, os_event_t *evt);

/**
 * Return true if the thread should stop (as signalled by a call to
 * os_thread_stop()).
 *
 * @param thread the thread to check.
 *
 * @return true iff the thread should stop.
 *
 * @ingroup thread
 */
int os_thread_should_stop(os_thread_t *thread);

/**
 * Try to suspend a thread.
 *
 * This specifies a point where it is safe for a thread to be
 * suspended.
 *
 * Callable from: thread context.
 *
 * @param thread pointer to OS-specific thread data.
 *
 * @ingroup thread
 */
void os_try_suspend_thread(os_thread_t *thread);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_thread.h>
#elif defined(ZSDE)
#  include <../zoran/thread.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/thread.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/thread.h>
#else
#  error <oska/thread.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_THREAD_H */
