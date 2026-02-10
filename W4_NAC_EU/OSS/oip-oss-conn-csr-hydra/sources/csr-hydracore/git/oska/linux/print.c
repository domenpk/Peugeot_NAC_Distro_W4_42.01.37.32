/*
 * Linux console printing functions.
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
#include <linux/module.h>

#include <oska/print.h>

void os_print(enum os_print_level level, const char *prefix, const char *name,
	      const char *format, ...)
{
	va_list va_args;

	va_start(va_args, format);
	os_vprint(level, prefix, name, format, va_args);
	va_end(va_args);
}
EXPORT_SYMBOL(os_print);

#define OSKA_PRINT printk

void os_vprint(enum os_print_level level, const char *prefix, const char *name,
	       const char *format, va_list args)
{
	const char *level_str[] = {
		[OS_PRINT_ERROR]   = KERN_ERR,
		[OS_PRINT_WARNING] = KERN_WARNING,
		[OS_PRINT_INFO]    = KERN_INFO,
		[OS_PRINT_DEBUG]   = KERN_DEBUG,
	};
	char       buf[80];
	int        w = 0;

	if (name)
		w += snprintf(buf + w, sizeof(buf) - w, "%s%s%s: ", level_str[level], prefix, name);
	else
		w += snprintf(buf + w, sizeof(buf) - w, "%s%s", level_str[level], prefix);
	w += vsnprintf(buf + w, sizeof(buf) - w, format, args);
	OSKA_PRINT("%s\n", buf);
}
EXPORT_SYMBOL(os_vprint);
