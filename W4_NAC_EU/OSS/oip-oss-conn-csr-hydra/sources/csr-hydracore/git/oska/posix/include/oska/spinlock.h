/*
 * OSKA Posix implementation -- spinlocks
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_SPINLOCK_H
#define __OSKA_POSIX_SPINLOCK_H

#include <pthread.h>

typedef pthread_mutex_t os_spinlock_t;
typedef int os_int_status_t;

static inline void os_spinlock_init(os_spinlock_t *lock)
{
	pthread_mutex_init(lock, NULL);
}

static inline void os_spinlock_destroy(os_spinlock_t *lock)
{
	pthread_mutex_destroy(lock);
}

static inline void os_spinlock_lock_intsave(os_spinlock_t   *lock,
					    os_int_status_t *int_state)
{
	pthread_mutex_lock(lock);
}

static inline void os_spinlock_unlock_intrestore(os_spinlock_t   *lock,
						 os_int_status_t *int_state)
{
	pthread_mutex_unlock(lock);
}

#endif /* #ifndef __OSKA_POSIX_SPINLOCK_H */
