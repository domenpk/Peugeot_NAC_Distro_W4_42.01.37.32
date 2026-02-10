/*
 * OSKA Posix abstraction -- all functions
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_H
#define __OSKA_POSIX_H

/**
 * @mainpage Operating System Kernel Abstraction
 *
 * @section intro Introduction
 *
 * The Operating System Kernel Abstraction (oska) is a software
 * package providing an abstraction for various operating system
 * kernel facilities for use by device drivers and other OS kernel
 * software (e.g., SDIO stacks).  Oska is modularized and intended to
 * be a lightweight wrapper around an OSes interfaces.
 *
 * @section modules Modules
 *
 * Oska is organized into the modules, each of which has it's own
 * header file providing the interface.
 *
 *   - \ref alloc "Memory allocation" <oska/alloc.h>
 *   - \ref event "Events" <oska/event.h>
 *   - \ref mutex "Mutexes" <oska/mutex.h>
 *   - \ref print "Console output" <oska/print.h>
 *   - \ref spinlock "Spinlocks" <oska/spinlock.h>
 *   - \ref thread "Threading" <oska/thread.h>
 *   - \ref time "Timing and delays" <oska/time.h>
 *   - \ref timer "Timers" <oska/timer.h>
 *   - \ref types "Standard Types" <oska/types.h>
 *   - \ref util "Miscellaneous utilities" <oska/util.h>
 *
 * An <oska/all.h> header is provided which includes all the above
 * modules.
 *
 * There are additional modules that are not included in <oska/all.h>.
 *
 *   - \ref io "Memory mapped I/O" <oska/io.h>
 *   - \ref refcount "Reference Counting" <oska/refcount.h>
 *   - \ref trace "Tracing messages" <oska/trace.h>
 */

#include <oska/alloc.h>
#include <oska/event.h>
#include <oska/mutex.h>
#include <oska/spinlock.h>
#include <oska/trace.h>
#include <oska/thread.h>
#include <oska/time.h>
#include <oska/types.h>
#include <oska/util.h>

#endif /* __OSKA_POSIX_H */
