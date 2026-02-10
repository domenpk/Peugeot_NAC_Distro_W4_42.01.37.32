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
#ifndef HYDRA_MBUF_H
#define HYDRA_MBUF_H

#include <oska/all.h>
#include <oska/list.h>

/**
 * @defgroup mbuf Memory Buffers
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The number of octets to reserve at the head of a new mbuf.
 *
 * This must be enough for all the header combinations:
 *
 * - packet tap header (8 octets) + omnicli tcpclient header (8 octets)
 * - HIHIP header (2 octets).
 * - SDIO Bluetooth Type-A header (4 octets).
 * - Others?
 */
#define HYDRA_MBUF_RESERVED_HEAD_SPACE 16

/**
 * The number of extra bytes to reserve at the tail of a new mbuf.
 *
 * This must be enough for all the trailer combinations:
 *
 * - HIHIP checksum (1 octet)
 * - NBCSP CRC (2 octets)
 * - DMA alignment padding (4 octets)
 *
 * The DMA alignment padding is for the SDIO Bluetooth Type-A function
 * driver where some DMA controllers cannot efficiently DMA buffers
 * that aren't a whole number of words.
 */
#define HYDRA_MBUF_RESERVED_TAIL_SPACE 4

/**
 * The completion status of an mbuf.
 */
enum hydra_mbuf_status {
	HYDRA_MBUF_STATUS_OK = 0,   /**< Transfer succeeded. */
	HYDRA_MBUF_STATUS_FAILED,   /**< Transfer failed. */
	HYDRA_MBUF_STATUS_CANCELED, /**< Was cancelled. */
	HYDRA_MBUF_STATUS_REQUEUE   /**< @internal Should be requeued. */
};

/**
 * Memory buffer (mbuf).
 *
 * A memory buffer (mbuf) is a continguous, DMA-capable memory buffer,
 * a subset of which is considered valid data.  The valid data region
 * can grow/shrink (within limits) at the beginning (head) and end
 * (tail).
 *
 * @image html mbuf_buffer.png "Mbuf Buffer"
 *
 * Use hydra_mbuf_alloc() to allocate an mbuf with a data buffer.
 *
 * Various functions exist for adjusting the amount of valid data
 * within an mbuf:
 *
 *   - hydra_mbuf_put()
 *   - hydra_mbuf_pull()
 *   - hydra_mbuf_push()
 */
/*
 * Note: On Windows, this structure forms part of the ABI between the
 * chip driver and the service drivers.  If any fields are added,
 * removed or altered the service driver interface version
 * (HYDRA_WDF_SERVICE_INTERFACE_VERSION in
 * include/hydra/windows/driver.h) must be increased.
 */
struct hydra_mbuf {
	struct os_list_node node;

	/**
	 * The memory buffer for this MBUF.
	 */
	void                *buf;

	/**
	 * The size of buf.
	 */
	size_t              size;

	/**
	 * A pointer to the valid data within #buf.
	 */
	uint8_t             *data;

	/**
	 * The length of valid data starting at #data.
	 */
	size_t              length;

	/**
	 * Continutation flag.  If this is true, the application layer
	 * packet contained within this mbuf continues into the next mbuf
	 * in the queue.
	 *
	 * The application layer is responsible for combining such mbufs.
	 */
	bool                   continues;

	/**
	 * The completion status of the mbuf.
	 */
	enum hydra_mbuf_status status;

	/**
	 * @internal The queue this mbuf has been queued onto.
	 */
	struct hydra_q         *q;

	/**
	 * Private data to the creator of this message.
	 */
	void                   *priv;

	/**
	 * The complete callback.
	 *
	 * This is called by the transport when a queued message as been
	 * transmitted or received or the transfer failed or was aborted.
	 *
	 * If the service driver is using a pool of to-host mbufs the
	 * service driver should requeue the mbuf if the status is OK or
	 * FAILED.
	 *
	 * Mbufs with a status of CANCELED that were on queues being
	 * destroyed must not requeued.
	 *
	 * @param mbuf The completed mbuf.
	 */
	void (*complete)(struct hydra_mbuf *mbuf);


	/**
	 * Length of data before any headers are added.
	 *
	 * Service drivers may use this for calculating block-based flow
	 * control credits when a Tx mbuf is completed.
	 */
	size_t original_length;

	/* Other fields internal to the chip driver. */

	/**
	 * @internal The amount of data in this mbuf that has been
	 * transferred.
	 */
	size_t transferred;

	/**
	 * @internal Amount of space available for headers.
	 */
	size_t head_space;
};

struct hydra_mbuf *hydra_mbuf_alloc(size_t len);
struct hydra_mbuf *hydra_mbuf_alloc_atomic(size_t len);
void   hydra_mbuf_free(struct hydra_mbuf *mbuf);
int   hydra_mbuf_realloc(struct hydra_mbuf *mbuf, size_t len);

void  hydra_mbuf_put(struct hydra_mbuf *mbuf, size_t len);
void   hydra_mbuf_push(struct hydra_mbuf *mbuf, size_t head_len);
void  hydra_mbuf_pull(struct hydra_mbuf *mbuf, size_t head_len);

void   hydra_mbuf_reuse(struct hydra_mbuf *mbuf, size_t len);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_MBUF_H */
