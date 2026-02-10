/*
 * Hydra driver -- memory buffers (mbufs).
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
#include <hydra/mbuf.h>

/**
 * Return the buffer size for an mbuf with 'size' octets of valid data.
 *
 * For improved performance of packet Tx and Rx on SDIO, round up the
 * size so that packet reads can be padded to a multiple of the
 * largest block size (512 octets).
 */
static size_t hydra_mbuf_buf_size(size_t len)
{
	size_t tail_space;

	if (len + HYDRA_MBUF_RESERVED_TAIL_SPACE > 512)
		/* Include space for an extra SDIO block in case the start of
		 * the packet is read with a short read (e.g., in the SDIO
		 * Bluetooth Type-A driver. */
		tail_space = 512;
	else
		tail_space = HYDRA_MBUF_RESERVED_TAIL_SPACE;

	return HYDRA_MBUF_RESERVED_HEAD_SPACE + len + tail_space;
}

/**
 * Allocate an mbuf with an new buffer.
 *
 * The length of the valid data is initially set to 'len'.  Room to
 * grow the head for any transport specific headers is reserved.
 *
 * @note Only callable from thread context.
 *
 * @param len The length of the valid data in the new mbuf.
 *
 * @return the allocated mbuf.
 * @return NULL if there was insufficient memory to allocate either
 *         the mbuf or its buffer.
 */
struct hydra_mbuf *hydra_mbuf_alloc(size_t len)
{
	struct hydra_mbuf *mbuf;

	mbuf = os_alloc(sizeof(struct hydra_mbuf));
	if (mbuf == NULL)
		return NULL;

	mbuf->size = hydra_mbuf_buf_size(len);
	mbuf->length = len;

	mbuf->buf = os_alloc_nonzeroed(mbuf->size);
	if (mbuf->buf == NULL) {
		os_free(mbuf);
		return NULL;
	}

	/* Set mbuf to initial state: no data, default head space. */
	mbuf->data = (uint8_t *)mbuf->buf + HYDRA_MBUF_RESERVED_HEAD_SPACE;
	mbuf->head_space = HYDRA_MBUF_RESERVED_HEAD_SPACE;

	return mbuf;
}

/**
 * Allocate (atomically) an mbuf with an new buffer.
 *
 * This is the same as hydra_mbuf_alloc() expect it may be called from
 * an atomic context.
 *
 * @param len The length of the valid data in the new mbuf.
 *
 * @return the allocated mbuf.
 * @return NULL if there was insufficient memory to allocate either
 *         the mbuf or its buffer.
 */
struct hydra_mbuf *hydra_mbuf_alloc_atomic(size_t len)
{
	struct hydra_mbuf *mbuf;

	mbuf = os_alloc(sizeof(struct hydra_mbuf));
	if (mbuf == NULL)
		return NULL;

	mbuf->size = hydra_mbuf_buf_size(len);
	mbuf->length = len;

	mbuf->buf = os_alloc(mbuf->size);
	if (mbuf->buf == NULL) {
		os_free(mbuf);
		return NULL;
	}

	/* Set mbuf to initial state: no data, default head space. */
	mbuf->data = (uint8_t *)mbuf->buf + HYDRA_MBUF_RESERVED_HEAD_SPACE;
	mbuf->head_space = HYDRA_MBUF_RESERVED_HEAD_SPACE;

	return mbuf;
}

/**
 * Free an mbuf and its buffer.
 *
 * @param mbuf the mbuf to free.
 */
void   hydra_mbuf_free(struct hydra_mbuf *mbuf)
{
	if (mbuf) {
		os_free(mbuf->buf);
		os_free(mbuf);
	}
}

/**
 * Reallocate an mbuf's data buffer.
 *
 * The mbuf's data buffer is reallocated if the new size if larger
 * than the existing size and the valid data is copied into the new
 * buffer.  If there is insufficient memory for a larger buffer the
 * original mbuf is not altered and -ENOMEM is returned.
 *
 * If a new buffer is allocated the head space is set to
 * HYDRA_MBUF_RESERVED_HEAD_SPACE.
 *
 * @param mbuf The mbuf whose data buffer needs reallocating.
 * @param len  The new length for the valid data.
 *
 * @return 0 on success; -ENOMEM if there was no memory for a larger buffer.
 */
int  hydra_mbuf_realloc(struct hydra_mbuf *mbuf, size_t len)
{
	size_t  new_size;
	uint8_t *buf, *data;

	new_size = hydra_mbuf_buf_size(len);

	if (new_size <= mbuf->size)
		return 0;

	buf = os_alloc_nonzeroed(new_size);
	if (buf == NULL)
		return -ENOMEM;

	data = buf + HYDRA_MBUF_RESERVED_HEAD_SPACE;

	memcpy(data, mbuf->data, mbuf->length);

	os_free(mbuf->buf);
	mbuf->size = new_size;
	mbuf->length = len;
	mbuf->buf  = buf;
	mbuf->data = data;
	mbuf->head_space = HYDRA_MBUF_RESERVED_HEAD_SPACE;

	return 0;
}

/**
 * Set the length of the valid data in an mbuf.
 *
 * @param mbuf the mbuf.
 * @param len  the amount of valid data.
 */
void  hydra_mbuf_put(struct hydra_mbuf *mbuf, size_t len)
{
	OS_ASSERT(len <= (mbuf->size - mbuf->head_space));

	mbuf->length = len;
}

/**
 * Expand the head of the valid data within an mbuf.
 *
 * @param mbuf     the mbuf.
 * @param head_len the amount to increase the valid data by.
 */
void  hydra_mbuf_push(struct hydra_mbuf *mbuf, size_t head_len)
{
	OS_ASSERT(head_len <= mbuf->head_space);

	mbuf->length += head_len;
	mbuf->data   -= head_len;
	mbuf->head_space -= head_len;
}

/**
 * Shrink the head of the valid data within an mbuf.
 *
 * @param mbuf     the mbuf.
 * @param head_len the amount to decrease the valid data by.
 */
void  hydra_mbuf_pull(struct hydra_mbuf *mbuf, size_t head_len)
{
	OS_ASSERT(head_len <= mbuf->length);

	mbuf->length -= head_len;
	mbuf->data   += head_len;
	mbuf->head_space += head_len;
}

/**
 * Prepare an mbuf for reuse.
 *
 * This resets the data and length fields to the same as a newly
 * allocated mbuf (see hydra_mbuf_alloc()).
 *
 * @param mbuf the mbuf.
 * @param len  the valid data length.
 */
void  hydra_mbuf_reuse(struct hydra_mbuf *mbuf, size_t len)
{
	/* Reset mbuf to initial state with the default head space. */
	mbuf->data = (uint8_t *)mbuf->buf + HYDRA_MBUF_RESERVED_HEAD_SPACE;
	mbuf->length = len;
	mbuf->head_space = HYDRA_MBUF_RESERVED_HEAD_SPACE;
	mbuf->continues = 0;
	mbuf->status = HYDRA_MBUF_STATUS_OK;
	mbuf->node.prev = NULL;
	mbuf->node.next = NULL;
}
