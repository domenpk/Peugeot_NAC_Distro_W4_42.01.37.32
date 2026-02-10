/*
 * OSKA Posix thread functions.
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <oska/thread.h>

int os_thread_create(os_thread_t *thread, const char *name, void (*func)(void *), void *arg)
{
	pthread_mutex_init(&thread->mutex, NULL);
	return pthread_create(&thread->id, NULL, (void *)func, arg);
}

void os_thread_stop(os_thread_t *thread, os_event_t *evt)
{
	pthread_mutex_lock(&thread->mutex);
	thread->stop = 1;
	pthread_mutex_unlock(&thread->mutex);

	if (evt)
		os_event_raise(evt, ~0);

	pthread_join(thread->id, NULL);
	pthread_mutex_destroy(&thread->mutex);
}

int os_thread_should_stop(os_thread_t *thread)
{
	int stop;

	pthread_mutex_lock(&thread->mutex);
	stop = thread->stop;
	pthread_mutex_unlock(&thread->mutex);

	return stop;
}
