/*
 * OSKA Posix implementation -- tracing messages.
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_TRACE_H
#define __OSKA_POSIX_TRACE_H

#ifndef OS_TRACE_PREFIX
#  define OS_TRACE_PREFIX ""
#endif

#ifdef OS_TRACE_USE_XORG

void os_trace_xorg_err(const char *format, ...);
void os_trace_xorg_warn(const char *format, ...);
void os_trace_xorg_info(const char *format, ...);
void os_trace_xorg_dbg(const char *format, ...);

#define os_trace_err(format, ...)  os_trace_xorg_err(format "\n", ## __VA_ARGS__)
#define os_trace_warn(format, ...) os_trace_xorg_warn(format "\n", ## __VA_ARGS__)
#define os_trace_info(format, ...) os_trace_xorg_info(format "\n", ## __VA_ARGS__)
#define os_trace_dbg(format, ...)  os_trace_xorg_dbg(format "\n", ## __VA_ARGS__)

#else

/* void os_trace_stdio(const char *format, ...); */
void os_trace_err(char *format, ...);
void os_trace_warn(char *format, ...);
void os_trace_info(char *format, ...);
void os_trace_dbg(char *format, ...);

#endif

#endif /* #ifndef __OSKA_POSIX_TRACE_H */
