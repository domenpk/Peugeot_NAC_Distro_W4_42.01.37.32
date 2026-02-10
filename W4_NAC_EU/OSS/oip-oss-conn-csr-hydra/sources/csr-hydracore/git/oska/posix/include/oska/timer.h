/*
 * OSKA Posix implementation -- timers
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_TIMER_H
#define __OSKA_POSIX_TIMER_H

#include <stdlib.h>
#include <signal.h>
#include <time.h>

typedef void (*os_timer_func_t)(void *arg);

typedef struct {
	os_timer_func_t func;
	void            *arg;
	timer_t         id;
} os_timer_t;

void os_timer_init(os_timer_t *timer, os_timer_func_t func, void *arg);
void os_timer_destroy(os_timer_t *timer);

void os_timer_set(os_timer_t *timer, unsigned long expires_ms);
void os_timer_cancel(os_timer_t *timer);

#endif /* #ifndef __OSKA_POSIX_TIMER_H */
