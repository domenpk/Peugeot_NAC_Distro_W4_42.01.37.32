/*
 * Operating system kernel abstraction -- misc. utility functions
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
#ifndef __OSKA_UTIL_H
#define __OSKA_UTIL_H

#include <oska/types.h>

#ifdef __OSKA_API_DOC
/**
 * @defgroup util Miscellaneous utilties
 */

/**
 * Take some debug-related action if the expression is false.
 *
 * The action taken when the expression is false is platform
 * dependent.  For example, the platform could do nothing (e.g., for
 * non debug builds), terminatate the current thread, break into a
 * debugger, or halt the entire system.
 */
void OS_ASSERT(expression);

/**
 * Return a CPU (native) byte ordered 16-bit word in little endian
 * byte order.
 *
 * @param x CPU ordered word.
 *
 * @return the word in little-endian byte order.
 *
 * @ingroup util
 */
uint16_t os_cpu_to_le16(uint16_t x);

/**
 * Return a little endian byte ordered 16-bit word in CPU (native)
 * byte order.
 *
 * @param x little endian word.
 *
 * @return the word in native byte order.
 *
 * @ingroup util
 */
uint16_t os_le16_to_cpu(uint16_t x);

/**
 * Return a CPU (native) byte ordered 32-bit word in little endian
 * byte order.
 *
 * @param x CPU ordered word.
 *
 * @return the word in little-endian byte order.
 *
 * @ingroup util
 */
uint32_t os_cpu_to_le32(uint32_t x);

/**
 * Return a little endian byte ordered 32-bit word in CPU (native)
 * byte order.
 *
 * @param x little endian word.
 *
 * @return the word in native byte order.
 *
 * @ingroup util
 */
uint32_t os_le32_to_cpu(uint32_t x);

/**
 * Return a CPU (native) byte ordered 64-bit word in little endian
 * byte order.
 *
 * @param x CPU ordered word.
 *
 * @return the word in little-endian byte order.
 *
 * @ingroup util
 */
uint64_t os_cpu_to_le64(uint64_t x);

/**
 * Return a little endian byte ordered 64-bit word in CPU (native)
 * byte order.
 *
 * @param x little endian word.
 *
 * @return the word in native byte order.
 *
 * @ingroup util
 */
uint64_t os_le64_to_cpu(uint64_t x);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_util.h>
#elif defined(ZSDE)
#  include <../zoran/util.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/util.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/util.h>
#else
#  error <oska/util.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_UTIL_H */
