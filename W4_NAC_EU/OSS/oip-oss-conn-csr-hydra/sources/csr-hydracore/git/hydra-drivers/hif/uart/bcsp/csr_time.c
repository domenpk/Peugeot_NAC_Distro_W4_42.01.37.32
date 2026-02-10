/*****************************************************************************
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 *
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
 *****************************************************************************/
#if !defined(WIN32)
#include <linux/kernel.h>
#include <linux/version.h>

#if LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 33)
#elif LINUX_VERSION_CODE < KERNEL_VERSION(2, 6, 16)
#include <linux/autoconf.h>
#include <linux/config.h>
#endif

#include <linux/time.h>

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,18,0))
#include <linux/ktime.h>
#include <linux/timekeeping.h>
#endif

#include "csr_types.h"
#include "csr_time.h"

CsrTime CsrTimeGet(CsrTime *high)
{
	struct timespec ts;
	CsrUint64       time;
	CsrTime         low;

	ts = current_kernel_time();
	time = (CsrUint64)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;

	if (high != NULL)
		*high = (CsrTime)((time >> 32) & 0xFFFFFFFF);

	low = (CsrTime)(time & 0xFFFFFFFF);

	return low;
}

void CsrTimeUtcGet(CsrTimeUtc *tod, CsrTime *low, CsrTime *high)
{
	struct timespec ts;
	CsrUint64       time;

	ts = current_kernel_time();
	time = (CsrUint64)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;

	if (high != NULL)
		*high = (CsrTime)((time >> 32) & 0xFFFFFFFF);

	if (low != NULL)
		*low = (CsrTime)(time & 0xFFFFFFFF);

	if (tod != NULL) {
		struct timeval tv;
		do_gettimeofday(&tv);
		tod->sec = tv.tv_sec;
		tod->msec = tv.tv_usec / 1000;
	}
}
#else
#include "csr_time.h"

#define TYPEDEF typedef

/*Locally defined the FILETIME struct and GetSystemTimeAsFileTime function as including the winddk standard
 * headers cause a lot of redefinition errors. Need to find a way to remove this local definition*/
TYPEDEF unsigned int DWORD;
#ifndef _FILETIME_
#define _FILETIME_
TYPEDEF struct _FILETIME {
	DWORD dwLowDateTime;
	DWORD dwHighDateTime;
} FILETIME, *PFILETIME, *LPFILETIME;
#endif

#undef TYPEDEF

static CsrUint64 getTime(void)
{
	FILETIME      fileTime;
	LARGE_INTEGER li_time;
	CsrUint64     u64_time = 0;

	KeQuerySystemTime(&li_time);
	u64_time = li_time.QuadPart;


	u64_time -= 0x19DB1DED53E8000;	/* Convert to 1970-1-1 00:00 UTC */
	u64_time /= 10;			/* to micro sec */

	return u64_time;
}

void CsrTimeUtcGet(CsrTimeUtc *tod, CsrTime *low, CsrTime *high)
{
	CsrUint64 time = getTime();

	if (high != NULL)
		*high = (CsrTime)((time >> 32) & 0xFFFFFFFF);
	if (low != NULL)
		*low = (CsrTime)(time & 0xFFFFFFFF);
	if (tod != NULL) {
		tod->sec = (CsrUint32)(time / ((CsrUint64)1000000));
		tod->msec = (CsrUint16)((time / ((CsrUint64)1000)) % ((CsrUint64)1000));
	}
}
#endif
