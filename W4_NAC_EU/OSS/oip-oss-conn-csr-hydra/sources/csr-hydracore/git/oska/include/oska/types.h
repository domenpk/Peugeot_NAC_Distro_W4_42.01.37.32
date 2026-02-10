/*
 * Operating system kernel abstraction -- standard types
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
#ifndef __OSKA_TYPES_H
#define __OSKA_TYPES_H

#ifdef __OSKA_API_DOC
/**
 * @defgroup types Standard types
 *
 * <oska/types.h> makes available the standard (ISO C) integral
 * fixed-width types (\e uint8_t, \e uint16_t, \e uint32_t, \e int8_t,
 * \e int16_t, \e int32_t) and \e bool (plus the \e true and \e false
 * values).  \e int64_t and \e uint64_t are provided if supported by
 * the platform.
 *
 * @note On some implementation, \e bool is not the ISO C bool type
 * but is an integral type.  Therefore, care must be take to not
 * compare \e bool variables with \e true or \e false.
 */

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_types.h>
#ifndef __stdcall
#define __stdcall
#endif
#elif defined(ZSDE)
#ifndef __stdcall
#define __stdcall
#endif
#  include <../zoran/types.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/types.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/types.h>
#else
#  error <oska/types.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_TYPES_H */
