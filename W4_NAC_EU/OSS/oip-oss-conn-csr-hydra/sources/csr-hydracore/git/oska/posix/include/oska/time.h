/*
 * OSKA Posix implementation -- timing
 *
 * Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifndef __OSKA_POSIX_TIME_H
#define __OSKA_POSIX_TIME_H

unsigned long os_current_time_ms(void);
void os_sleep_ms(unsigned ms);
void os_delay_us(unsigned us);

#define os_time_after(a, b) ((long)(b) - (long)(a) < 0)

#endif /* __OSKA_POSIX_TIME_H */
