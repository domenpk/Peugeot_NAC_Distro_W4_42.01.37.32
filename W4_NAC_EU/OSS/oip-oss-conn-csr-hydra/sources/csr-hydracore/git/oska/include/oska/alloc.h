/*
 * Operating system kernel abstraction -- memory allocation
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
#ifndef __OSKA_ALLOC_H
#define __OSKA_ALLOC_H

#ifdef __OSKA_API_DOC
/**
 * @defgroup alloc Memory allocation
 */

/**
 * Allocate a buffer of memory from the heap (or similar) and zero it.
 *
 * The allocated memory will be physically contiguous and therefore
 * suitable for DMA.
 *
 * This is intended for small size allocations less than a page;
 * larger, multi-page allocations are permitted but should be avoided.
 * See os_alloc_big() for an alternative for large allocations.
 *
 * The memory should be freed with os_free().
 *
 * Callable from: thread context.
 *
 * @param size memory size to allocate in octets.
 *
 * @return pointer to the allocated memory; or NULL if no memory could
 * be allocated.
 *
 * @ingroup alloc
 */
void *os_alloc(size_t size);

/**
 * Allocate a buffer of memory from the heap (or similar).
 *
 * Like os_alloc() but the buffer may not be zeroed.
 *
 * @param size memory size to allocate in octets.
 *
 * @return pointer to the allocated memory; or NULL if no memory could
 * be allocated.
 *
 * @ingroup alloc
 */
void *os_alloc_nonzeroed(size_t size);

/**
 * Free memory allocated with os_alloc().
 *
 * This function does nothing if \e ptr is NULL.
 *
 * Callable from: any context.
 *
 * @param ptr pointer to the buffer to free (or NULL).
 *
 * @ingroup alloc
 */
void os_free(void *ptr);

/**
 * Allocate memory for large (multi-page) buffers.
 *
 * The allocated memory is \e not zeroed.  It may not be physically
 * contiguous and is \e not suitable for DMA.
 *
 * The memory should be freed with os_free_big().
 *
 * @ingroup alloc
 */
void *os_alloc_big(size_t size);

/**
 * Free memory allocated with os_alloc_big().
 *
 * This function does nothing if \e ptr is NULL.
 *
 * Callable from: any context.
 *
 * @param ptr pointer to the buffer to free (or NULL).
 *
 * @ingroup alloc
 */
void os_free_big(void *ptr);

#endif /* __OSKA_API_DOC */

#ifdef linux
#  include <../linux/oska_alloc.h>
#elif defined(ZSDE)
#  include <../zoran/alloc.h>
#elif defined(KMDF_MAJOR_VERSION)
#  include <../windows/kmdf/alloc.h>
#elif defined(_WIN32)
#  include <../windows/user/include/oska/alloc.h>
#else
#  error <oska/alloc.h> not provided for this OS
#endif

#endif /* #ifndef __OSKA_ALLOC_H */
