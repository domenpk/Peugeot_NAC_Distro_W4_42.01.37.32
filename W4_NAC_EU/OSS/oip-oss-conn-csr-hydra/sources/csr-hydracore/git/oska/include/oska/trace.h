/*
 * Operating system kernel abstraction -- tracing messages.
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
#ifndef __OSKA_TRACE_H
#define __OSKA_TRACE_H

#ifdef __OSKA_API_DOC
/**
 * @defgroup trace Trace messages
 *
 * Trace messages are printf-style messages used for run-time
 * diagnostics.  There are four levels of severity for the messages:
 * error, warning, informational, and debug.
 *
 * How these messages are read is platform specific.  Each module that
 * uses tracing may also have to provide additional platform specific
 * information.
 *
 * <h2>Linux</h2>
 *
 * Trace messages are sent to the standard kernel message log
 * (dmesg). If a module defines OS_TRACE_PREFIX then this string is
 * prefixed to all trace messages.
 *
 * For example,
 * \code
 * #define OS_TRACE_PREFIX "module: "
 * #include <oska/trace.h>
 * \endcode
 *
 * <h2>Windows KMDF</h2>
 *
 * WPP software tracing is used.  Each driver must:
 *
 * - Add <tt>RUN_WPP=\$(SOURCES) -km -scan:\$(OSKADIR)\\windows\\kmdf\\%trace.h</tt>
 *   to the Sources files.
 *
 * - Include the tracing message header in all files using tracing.
 * \code
 * #ifdef OS_TRACE_INCLUDE_TMH
 * #include "filename.tmh"
 * #endif
 * \endcode
 * - Call %WPP_INIT_TRACING() in the driver's %DriverEntry() routine
 *   and call %WPP_CLEANUP() as required.
 *
 * - (Optional) Provide a driver specific WPP_CONTROL_GUIDS
 *   definition.  For example,
 * \code
 * #define WPP_CONTROL_GUIDS                         \
 *     WPP_DEFINE_CONTROL_GUID(ModuleTraceGuid       \
 *         (210ba3cc,a3a9,42d9,add9,5cfc6d806bae),   \
 *         WPP_DEFINE_BIT(OS_TRACE_DFLT)             \
 *     )
 * #include <oska/trace.h>
 * \endcode
 *
 * <h2>X.org server log</h2>
 *
 * Trace messages from X.org drivers can be sent to the X.org server
 * log.  The driver must \#define OS_TRACE_USE_XORG before including
 * <oska/trace.h>
 */

/**
 * An error trace message.
 *
 * The printf-style format string must be a constant string literal.
 * The c, d, p, s, and x conversion specifiers and the field length
 * and pad character should be supported (e.g., \%08x).
 *
 * Callable from: any context.
 *
 * @param format printf-style format string.
 * @param ...    arguments for \a format.
 *
 * @ingroup trace
 */
void os_trace_err(const char *format, ...);

/**
 * A warning trace message.
 *
 * Callable from: any context.
 *
 * @param format printf-style format string.
 * @param ...    arguments for \a format.
 *
 * @see os_trace_err
 *
 * @ingroup trace
 */
void os_trace_warn(const char *format, ...);

/**
 * A informational trace message.
 *
 * Callable from: any context.
 *
 * @param format printf-style format string.
 * @param ...    arguments for \a format.
 *
 * @see os_trace_err
 *
 * @ingroup trace
 */
void os_trace_info(const char *format, ...);

/**
 * A debug trace message.
 *
 * Callable from: any context.
 *
 * @param format printf-style format string.
 * @param ...    arguments for \a format.
 *
 * @see os_trace_err
 *
 * @ingroup trace
 */
void os_trace_dbg(const char *format, ...);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_trace.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/trace.h>
#elif defined(WIN32)
#  include <../../windows/user/include/oska/trace.h>
#else
#  error <oska/trace.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_TRACE_H */
