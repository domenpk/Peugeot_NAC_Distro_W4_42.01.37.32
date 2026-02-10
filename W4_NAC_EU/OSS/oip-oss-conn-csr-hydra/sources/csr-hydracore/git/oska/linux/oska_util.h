/*
 * OSKA Linux implementation -- misc. utility functions
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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
#ifndef __OSKA_LINUX_UTILS_H
#define __OSKA_LINUX_UTILS_H

#include <linux/kernel.h>
#include <linux/module.h>
#include <asm/byteorder.h>

#define OS_ASSERT(expr) BUG_ON(!(expr))

#define OS_UNUSED_PARAMETER(x) ((void) (x))

static inline uint16_t os_le16_to_cpu(uint16_t x)
{
	return le16_to_cpu(x);
}

static inline uint16_t os_cpu_to_le16(uint16_t x)
{
	return cpu_to_le16(x);
}

static inline uint32_t os_le32_to_cpu(uint32_t x)
{
	return le32_to_cpu(x);
}

static inline uint32_t os_cpu_to_le32(uint32_t x)
{
	return cpu_to_le32(x);
}

static inline uint64_t os_le64_to_cpu(uint64_t x)
{
	return le64_to_cpu(x);
}

static inline uint64_t os_cpu_to_le64(uint64_t x)
{
	return cpu_to_le64(x);
}

#endif /* __OSKA_LINUX_UTILS_H */
