/*
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
 */
#include "uart_hif_common.h"
/**< Buffer Size */
#define BUFFER_SIZE    10
#define NUM_OF_ELEMS   (BUFFER_SIZE - 1)

#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*//*This is a generated file. For more info, MSDN WPP*/
#include "uart_hif_internals.tmh"
#endif
#include <oska/trace.h>

/**< Circular Buffer Types */
struct hydra_cbuffer {
	uint8_t   write_pointer; /**< write pointer */
	uint8_t   read_pointer;  /**< read pointer */
	uint8_t   size;          /**< size of circular buffer */
	uint8_t   keys[0];       /**< Element of circular buffer */
};
/**< Init Circular Buffer */
struct hydra_cbuffer *hydra_cbuffer_init(struct hydra_cbuffer **pQue, int size)
{
	int sz = size * sizeof(uint8_t) + sizeof(struct hydra_cbuffer);

	*pQue = (struct hydra_cbuffer *)os_alloc(sz);
	if (*pQue) {
		os_trace_dbg("Init struct hydra_cbuffer: keys[%d] (%d)\n", size, sz);
		(*pQue)->size = (uint8_t)size; /*remove typecast warnings in WDK */
		(*pQue)->write_pointer = 0;
		(*pQue)->read_pointer  = 0;
	}
	return *pQue;
}

_inline int hydra_cbuffer_isfull(struct hydra_cbuffer *que)
{
	return ((que->write_pointer + 1) % que->size) == que->read_pointer;
}

_inline int hydra_cbuffer_isempty(struct hydra_cbuffer *que)
{
	return que->read_pointer == que->write_pointer;
}

_inline int hydra_cbuffer_enque(struct hydra_cbuffer *que, uint8_t k)
{
	int isFull = hydra_cbuffer_isfull(que);

	if (!isFull) {
		que->keys[que->write_pointer] = k;
		que->write_pointer++;
		que->write_pointer %= que->size;
	}
	return isFull;
}

_inline int hydra_cbuffer_deque(struct hydra_cbuffer *que, uint8_t *pK)
{
	int isEmpty =  hydra_cbuffer_isempty(que);

	if (!isEmpty) {
		*pK = que->keys[que->read_pointer];
		que->read_pointer++;
		que->read_pointer %= que->size;
	}
	return isEmpty;
}

_inline int hydra_cbufferPrint(struct hydra_cbuffer *que)
{
	int i = 0;
	int isEmpty =  hydra_cbuffer_isempty(que);
	int isFull  =  hydra_cbuffer_isfull(que);

	os_trace_dbg("\n==Q: w:%d r:%d f:%d e:%d\n",
		     que->write_pointer, que->read_pointer,  isFull, isEmpty);
	for (i = 0; i < que->size; i++)
		os_trace_dbg("%d ", que->keys[i]);
	os_trace_dbg("\n");
	return isEmpty;
}
