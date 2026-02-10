/*
 * Operating system kernel abstraction -- memory mapped I/O.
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
#ifndef __OSKA_IO_H
#define __OSKA_IO_H

#ifdef __OSKA_API_DOC
#define TYPEDEF typedef
/**
 * @defgroup io Memory mapped I/O.
 *
 * A set of functions are provided for accessing memory mapped I/O
 * registered of various widths (8, 16, 32 and 64 bit wide registers).
 */

/**
 * The handle to the start of a memory mapped I/O region.
 *
 * @ingroup io
 */
TYPEDEF implementation_defined os_io_mem_t;
#undef TYPEDEF

uint8_t os_io_read8(os_io_mem_t base, unsigned offset);
uint16_t os_io_read16(os_io_mem_t base, unsigned offset);
uint32_t os_io_read32(os_io_mem_t base, unsigned offset);
uint64_t os_io_read64(os_io_mem_t base, unsigned offset);

void os_io_write8(os_io_mem_t base, unsigned offset, uint8_t val);
void os_io_write16(os_io_mem_t base, unsigned offset, uint16_t val);
void os_io_write32(os_io_mem_t base, unsigned offset, uint32_t val);
void os_io_write64(os_io_mem_t base, unsigned offset, uint64_t val);

/**
 * A memory barrier.
 *
 * This prevents the compilier and CPU from reordering memory accesses
 * across the barrier.  i.e., all loads and stores before the barrier
 * are completed before any loads and stores after the barrier.
 *
 * @ingroup io
 */
void os_io_memory_barrier(void);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_io.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/io.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/io.h>
#else
#  error <oska/io.h> not provided for this OS
#endif

#endif /* __OSKA_IO_H */
