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
#include <stdarg.h>

#include "csr_types.h"
#include "csr_pmem.h"
#include "csr_util.h"


/*------------------------------------------------------------------*/
/*  String */
/*------------------------------------------------------------------*/
void *CsrMemCpy(void *dest, const void *src, CsrSize count)
{
	return memcpy(dest, src, count);
}

void *CsrMemSet(void *dest, CsrUint8 c, CsrSize count)
{
	return memset(dest, c, count);
}

void *CsrMemMove(void *dest, const void *src, CsrSize count)
{
	return memmove(dest, src, count);
}

CsrInt32 CsrMemCmp(const void *buf1, const void *buf2, CsrSize count)
{
	return memcmp(buf1, buf2, count);
}
#else
#include <wdm.h>
#include "csr_types.h"
#include "csr_pmem.h"
#include "csr_util.h"
void *CsrMemCpy(void *dest, const void *src, CsrSize count)
{
	RtlCopyMemory(dest, src, count);
	return NULL;
}

void *CsrMemSet(void *dest, CsrUint8 c, CsrSize count)
{
	RtlFillMemory(dest, count, c);
	return NULL;
}

void *CsrMemMove(void *dest, const void *src, CsrSize count)
{
	RtlMoveMemory(dest, src, count);
	return NULL;
}

CsrInt32 CsrMemCmp(const void *buf1, const void *buf2, CsrSize count)
{
	CsrSize noofequalbytes = 0;

	noofequalbytes = RtlCompareMemory(buf1, buf2, count);
	if (noofequalbytes == count)
		return 0;
	else
		return 1;  /* The aim is to make it equvalent to memcpy as the bcsp lib and the others who call this assume CsrMemCmp similar to Memcmp.
			    * memcpy returns negative or positive value to represent inequality. need to deal with it later.
			    */
}
#endif
