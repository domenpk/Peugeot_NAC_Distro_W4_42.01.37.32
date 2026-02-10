/*
 * Synergy compatible API -- basic types.
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#ifndef CSR_TYPES_H__
#define CSR_TYPES_H__

#include <oska/types.h>

#ifndef FALSE
#define FALSE false
#endif

#ifndef TRUE
#define TRUE true
#endif

#define SDIOEMB_TYPEDEF typedef

/* Data types */

SDIOEMB_TYPEDEF size_t CsrSize;

SDIOEMB_TYPEDEF uint8_t CsrUint8;
SDIOEMB_TYPEDEF uint16_t CsrUint16;
SDIOEMB_TYPEDEF uint32_t CsrUint32;

SDIOEMB_TYPEDEF int8_t CsrInt8;
SDIOEMB_TYPEDEF int16_t CsrInt16;
SDIOEMB_TYPEDEF int32_t CsrInt32;

SDIOEMB_TYPEDEF bool CsrBool;

SDIOEMB_TYPEDEF char CsrCharString;
SDIOEMB_TYPEDEF unsigned char CsrUtf8String;
SDIOEMB_TYPEDEF CsrUint16 CsrUtf16String;               /* 16-bit UTF16 strings */
SDIOEMB_TYPEDEF CsrUint32 CsrUint24;

/*
 * 64-bit integers
 *
 * Note: If a given compiler does not support 64-bit types, it is
 * OK to omit these definitions;  32-bit versions of the code using
 * these types may be available.  Consult the relevant documentation
 * or the customer support group for information on this.
 */
#define CSR_HAVE_64_BIT_INTEGERS
SDIOEMB_TYPEDEF uint64_t CsrUint64;
SDIOEMB_TYPEDEF int64_t CsrInt64;

#endif
