/*
 * OSKA Posix implementation -- timers.
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <oska/timer.h>

static void timer_func(union sigval sigval)
{
	os_timer_t *timer = sigval.sival_ptr;

	timer->func(timer->arg);
}

void os_timer_init(os_timer_t *timer, os_timer_func_t func, void *arg)
{
	struct sigevent se;

	timer->func = func;
	timer->arg = arg;

	se.sigev_notify = SIGEV_THREAD;
	se.sigev_value.sival_ptr = timer;
	se.sigev_notify_function = timer_func;
	se.sigev_notify_attributes = NULL;

	timer_create(CLOCK_MONOTONIC, &se, &timer->id);
}

void os_timer_destroy(os_timer_t *timer)
{
	timer_delete(timer->id);
}

void os_timer_set(os_timer_t *timer, unsigned long expires_ms)
{
	struct itimerspec t;

	t.it_value.tv_sec  = expires_ms / 1000;
	t.it_value.tv_nsec = (expires_ms % 1000) * 1000000;
	t.it_interval.tv_sec  = 0;
	t.it_interval.tv_nsec = 0;

	timer_settime(timer->id, 0, &t, NULL);
}

void os_timer_cancel(os_timer_t *timer)
{
	struct itimerspec t;

	t.it_value.tv_sec  = 0;
	t.it_value.tv_nsec = 0;
	t.it_interval.tv_sec  = 0;
	t.it_interval.tv_nsec = 0;

	timer_settime(timer->id, 0, &t, NULL);
}
