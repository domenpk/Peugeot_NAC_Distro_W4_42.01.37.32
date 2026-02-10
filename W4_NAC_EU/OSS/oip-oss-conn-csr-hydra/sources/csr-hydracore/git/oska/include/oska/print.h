/*
 * Operating system kernel abstraction -- console printing
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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
#ifndef __OSKA_PRINT_H
#define __OSKA_PRINT_H

#ifdef __OSKA_API_DOC
/**
 * @defgroup print Console or log output
 */

/**
 * Write a text message to a log or the console.
 *
 * The c, d, p, s, and x conversion specifiers and the field length
 * and pad character should be supported (e.g., \%08x).
 *
 * The message may be truncated if it's longer than 80 characters.
 *
 * Callable from: any context.
 *
 * @param level  severity of the message.
 * @param prefix string to be prefixed to the message.
 * @param name   the name of the device or subsystem producing the
 *               message (may be NULL).
 * @param format printf-style format string.
 * @param ...    arguments for \a format.
 *
 * @deprecated Use os_trace_err(), os_trace_warn(), os_trace_info(),
 * or os_trace_dbg().
 *
 * @ingroup print
 */
void os_print(enum os_print_level level, const char *prefix, const char *name,
	      const char *format, ...);

/**
 * Write a text message to a log or the console.
 *
 * A variant of os_print() accepting a va_list for the \a format
 * arguments.
 *
 * Callable from: any context.
 *
 * @param level  severity of the message.
 * @param prefix string to be prefixed to the message.
 * @param name   the name of the device or subsystem producing the
 *               message (may be NULL).
 * @param format printf-style format string.
 * @param args   arguments for \a format.
 *
 * @deprecated Use os_trace_err(), os_trace_warn(), os_trace_info(),
 * or os_trace_dbg().
 *
 * @ingroup print
 */
void os_vprint(enum os_print_level level, const char *prefix, const char *name,
	       const char *format, va_list args);

#endif /* __OSKA_API_DOC */

/**
 * Severity of a console or log message.
 *
 * @ingroup print
 */
enum os_print_level {
	OS_PRINT_ERROR,
	OS_PRINT_WARNING,
	OS_PRINT_INFO,
	OS_PRINT_DEBUG,
};

#ifdef linux
#  include <../linux/oska_print.h>
#elif defined(ZSDE)
#  include <../zoran/print.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/print.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/print.h>
#else
#  error <oska/print.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_PRINT_H */
