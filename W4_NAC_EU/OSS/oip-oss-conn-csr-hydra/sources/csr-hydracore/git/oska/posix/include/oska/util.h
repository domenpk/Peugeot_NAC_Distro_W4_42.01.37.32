/*
 * OSKA Posix implementation -- misc. utility functions.
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_UTIL_H
#define __OSKA_POSIX_UTIL_H

#include <assert.h>

#define OS_ASSERT(e) assert(e)

#define OS_UNUSED_PARAMETER(x) ((void) (x))

#define min(a, b) ({                            \
			   typeof(a)_a = (a);                \
			   typeof(b)_b = (b);                \
			   _a < _b ? _a : _b; })

#define max(a, b) ({                           \
			   typeof(a)_a = (a);                \
			   typeof(b)_b = (b);                \
			   _a > _b ? _a : _b; })

#endif /* #ifndef __OSKA_POSIX_UTIL_H */
