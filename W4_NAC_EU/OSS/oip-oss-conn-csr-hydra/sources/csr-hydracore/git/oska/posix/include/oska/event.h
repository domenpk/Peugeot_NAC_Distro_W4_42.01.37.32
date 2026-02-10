/*
 * OSKA Posix implementation -- events
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_EVENT_H
#define __OSKA_POSIX_EVENT_H

#include <pthread.h>

#include <oska/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	uint16_t        events;
	pthread_mutex_t mutex;
	pthread_cond_t  cond;
} os_event_t;

typedef struct {
	uint32_t        events;
	pthread_mutex_t mutex;
	pthread_cond_t  cond;
} os_event32_t;

void os_event_init(os_event_t *evt);
void os_event_destroy(os_event_t *evt);
uint16_t os_event_wait(os_event_t *evt);
uint16_t os_event_wait_timed(os_event_t *evt, unsigned timeout_ms);
void os_event_raise(os_event_t *evt, uint16_t events);

#define os_event_wait_interruptible(evt) os_event_wait((evt))

void os_event32_init(os_event32_t *evt);
void os_event32_destroy(os_event32_t *evt);
uint32_t os_event32_wait(os_event32_t *evt);
uint32_t os_event32_wait_timed(os_event32_t *evt, unsigned timeout_ms);
void os_event32_raise(os_event32_t *evt, uint32_t events);

#define os_event32_wait_interruptible(evt) os_event32_wait((evt))

#ifdef __cplusplus
} // extern "C"
#endif


#endif /* #ifndef __OSKA_POSIX_EVENT_H */
