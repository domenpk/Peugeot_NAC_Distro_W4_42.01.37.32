/*
 * Operating system kernel abstraction -- events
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
#ifndef __OSKA_EVENT_H
#define __OSKA_EVENT_H

#include <oska/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __OSKA_API_DOC
/**
 * @defgroup event Events
 */
#define TYPEDEF typedef
/**
 * Implementation defined event object.
 */
TYPEDEF implementation_defined os_event_t;
TYPEDEF implementation_defined os_event32_t;
#undef TYPEDEF

/**
 * Initialize an event.
 *
 * Callable from: thread context.
 *
 * @param evt event to initialize.
 *
 * @ingroup event
 */
void os_event_init(os_event_t *evt);

/**
 * Destroy an event.
 *
 * Destroy an event previously initialized with os_event_init(),
 * freeing any associated resources.
 *
 * Callable from: thread context.
 *
 * @param evt event to destroy
 *
 * @ingroup event
 */
void os_event_destroy(os_event_t *evt);

/**
 * Wait for an event to be raised.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 *
 * @return the set of events raised since the last call to
 * os_event_wait().
 *
 * @ingroup event
 */
uint16_t os_event_wait(os_event_t *evt);

/**
 * Wait for an event to be raised.
 *
 * The wait may be interrupted by a signal or other OS-specific
 * asynchronous event.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 *
 * @return the set of events raised since the last call to
 * os_event_wait().
 *
 * @ingroup event
 */
uint16_t os_event_wait_interruptible(os_event_t *evt);

/**
 * Wait (with a timeout) for an event to be raised.
 *
 * Only one thread should wait on a particular event.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 * @param timeout_ms time to wait for an event (in milliseconds).
 *
 * @return the set of events raised since the last call to
 * os_event_wait().
 * @return 0 if no event was raised before the timeout expired.
 *
 * @ingroup event
 */
uint16_t os_event_wait_timed(os_event_t *evt, unsigned timeout_ms);

/**
 * Raise an event, waking the thread waiting in os_event_wait().
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 * @param events the set of events to raise.
 *
 * @ingroup event
 */
void os_event_raise(os_event_t *evt, uint16_t events);


/**
 * Initialize an event.
 *
 * Callable from: thread context.
 *
 * @param evt event to initialize.
 *
 * @ingroup event
 */
void os_event32_init(os_event32_t *evt);

/**
 * Destroy an event.
 *
 * Destroy an event previously initialized with os_event32_init(),
 * freeing any associated resources.
 *
 * Callable from: thread context.
 *
 * @param evt event to destroy
 *
 * @ingroup event
 */
void os_event32_destroy(os_event32_t *evt);

/**
 * Wait for an event to be raised.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 *
 * @return the set of events raised since the last call to
 * os_event32_wait().
 *
 * @ingroup event
 */
uint32_t os_event32_wait(os_event32_t *evt);

/**
 * Wait for an event to be raised.
 *
 * The wait may be interrupted by a signal or other OS-specific
 * asynchronous event.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 *
 * @return the set of events raised since the last call to
 * os_event32_wait().
 *
 * @ingroup event
 */
uint32_t os_event32_wait_interruptible(os_event32_t *evt);

/**
 * Wait (with a timeout) for an event to be raised.
 *
 * Only one thread should wait on a particular event.
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 * @param timeout_ms time to wait for an event (in milliseconds).
 *
 * @return the set of events raised since the last call to
 * os_event32_wait().
 * @return 0 if no event was raised before the timeout expired.
 *
 * @ingroup event
 */
uint32_t os_event32_wait_timed(os_event32_t *evt, unsigned timeout_ms);

/**
 * Raise an event, waking the thread waiting in os_event32_wait().
 *
 * Callable from: thread context.
 *
 * @param evt event to wait for.
 * @param events the set of events to raise.
 *
 * @ingroup event
 */
void os_event32_raise(os_event32_t *evt, uint32_t events);
#endif /* __OSKA_API_DOC */

#ifdef __cplusplus
} // extern "C"
#endif

#ifdef linux
#  include <../linux/oska_event.h>
#elif defined(ZSDE)
#  include <../zoran/event.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/event.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/event.h>
#else
#  error <oska/event.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_EVENT_H */
