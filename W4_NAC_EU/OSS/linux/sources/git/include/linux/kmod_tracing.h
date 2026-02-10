/*
 *       Copyright (C) 2014 Continental Automotive Romania(Iasi)
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#ifndef _KMOD_TRACING_H_
#define _KMOD_TRACING_H_

#include <stdarg.h>

#if defined(KMOD_TRACING_ON)

int kmod_printk(const char *fmt, ...);
int kmod_vprintk(const char *fmt, const char *file, int line, va_list args);
void kmod_trace_internal_l(const char *fmt, const char *file, int line, ... );

#define kmod_traceL(fmt, args...) kmod_trace_internal_l(fmt, __FUNCTION__, __LINE__, ## args )
#define kmod_trace(fmt, args...) kmod_printk(fmt, ## args )
#define kmod_vtraceL(fmt, file, line, args) kmod_vprintk(fmt, file, line, args)

#else
#define kmod_traceL(fmt, args...)
#define kmod_trace(fmt, args...)
#define kmod_vtraceL(fmt, file, line, args)
#endif

#endif /* _KMOD_TRACING_H_ */
