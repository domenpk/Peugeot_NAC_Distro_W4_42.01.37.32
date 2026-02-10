/*
 * OSKA Posix implementation -- timing.
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <oska/time.h>

#include <time.h>
#include <sys/time.h>
#include <errno.h>

unsigned long os_current_time_ms(void)
{
	struct timespec t;
	struct timeval  tv;
	int             ret;

	ret = clock_gettime(CLOCK_MONOTONIC, &t);
	if (ret < 0) {
		/* Fall back to gettimeofday() if clock_gettime() or
		 * CLOCK_MONOTONIC is unavailable. */
		gettimeofday(&tv, NULL);
		return tv.tv_sec * 1000 + tv.tv_usec / 1000;
	}
	return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

void os_sleep_ms(unsigned ms)
{
	struct timespec t;
	int             ret;

	t.tv_sec = ms / 1000;
	t.tv_nsec = (ms % 1000) * 1000000;

	do
		ret = nanosleep(&t, &t);
	while (ret < 0 && errno == EINTR);
}

void os_delay_us(unsigned us)
{
	struct timespec t;
	int             ret;

	t.tv_sec = us / 1000000;
	t.tv_nsec = (us % 1000000) * 1000;

	do
		ret = nanosleep(&t, &t);
	while (ret < 0 && errno == EINTR);
}
