/*
 * Hydra driver -- queues (logical pipes).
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
#ifndef HYDRA_QUEUE_H
#define HYDRA_QUEUE_H

#include <oska/all.h>
#include <oska/list.h>
#include <oska/refcount.h>

#include <hydra/types.h>
#include <hydra/ptap.h>

/**
 * @addtogroup q_pair
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_q_pair;
struct hydra_hif;
struct hydra_service;

/**
 * An mbuf queue.
 *
 * Queues are unidirectional (to-host or from-host) queues for mbufs
 * going between service drivers and host interface drivers.
 *
 * mbufs can be enqueued onto a queue with hydra_q_enqueue().
 *
 * Queues are reference counted.
 */
struct hydra_q {
	struct os_list_node  node;
	os_refcount_t        refs;

	struct hydra_q_pair  *q_pair;

	/**
	 * The service using this queue.
	 */
	struct hydra_service *service;
	uint16_t             conid;
	enum hydra_q_dir     direction;

	/**
	 * The host interface this queue has been mapped onto.
	 */
	struct hydra_hif     *hif;

	/**
	 * The mbufs placed onto this queue.
	 */
	struct os_list       soft_q;

	/**
	 * Enqueue callback.
	 *
	 * The enqueue callback is filled in by the HIF driver when a
	 * queue is mapped to a HIF.  It is called when an mbuf is
	 * enqueued onto an empty queue.
	 *
	 * @note Called with q->hif->lock held.
	 *
	 * @param hif  The host interface.
	 * @param q    The queue to remove the mbufs from.
	 * @param mbuf The mbuf being enqueued.
	 *
	 * @return true if the mbuf was enqueued on a hardware queue
	 * internal to the HIF.
	 *
	 * @return false if the mbuf must be queued on this queue.
	 */
	bool (*enqueue)(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf);

	/**
	 * Cancel callback.
	 *
	 * The cancel callback is filled in by the HIF driver when a queue
	 * is mapped to a HIF.  It is called when a previously queued mbuf
	 * is to be cancelled.
	 *
	 * This should do nothing if the specified mbuf is not on any
	 * hardware queues (e.g., if it was already completed, or it is
	 * still on the soft q).
	 *
	 * To cancel an mbuf, the HIF driver must remove the mbuf from any
	 * hardware queues and call hydra_hif_complete() with this status
	 * supplied in the cancel callback.
	 *
	 * @note Called with q->hif->lock held.
	 *
	 * @param hif    The host interface.
	 * @param q      The queue to remove the mbufs from.
	 * @param mbuf   The mbuf to cancel; or NULL if all mbufs are to be
	 *               cancelled.
	 * @param status The status to set the cancelled mbuf to.
	 *
	 * @return true if the at least one specified mbuf was cancelled.
	 * @return false if no mbufs were cancelled.
	 */
	bool (*cancel)(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf,
		       enum hydra_mbuf_status status);

	/**
	 * HIF driver private data.
	 */
	void *hif_data;

	/**
	 * Count of enqueued mbufs that have yet to be completed.
	 *
	 * @internal
	 */
	unsigned uncompleted;

	/**
	 * An event for when a queue has been flushed.
	 *
	 * @internal
	 */
	os_event_t *flushed_event;

	/**
	 * Should all mbufs enqueued onto this queue be automatically
	 * cancelled with a status of #HYDRA_MBUF_STATUS_CANCELED?
	 *
	 * @see hydra_q_cancel_all().
	 *
	 * @internal
	 */
	bool auto_cancel;
};

struct hydra_q *hydra_q_create(struct hydra_q_pair *q_pair, uint16_t conid,
			       enum hydra_q_dir direction);
struct hydra_q *hydra_q_create_completer(struct hydra_service *service);

void hydra_q_ref(struct hydra_q *q);
void hydra_q_unref(struct hydra_q *q);

void __hydra_q_enqueue(struct hydra_q *q, struct hydra_mbuf *mbuf);
void hydra_q_enqueue(struct hydra_q *q, struct hydra_mbuf *mbuf);
struct hydra_mbuf *hydra_q_dequeue(struct hydra_q *q);
void hydra_q_cancel(struct hydra_q *q, struct hydra_mbuf *mbuf, enum hydra_mbuf_status status);
void hydra_q_cancel_all(struct hydra_q *q, enum hydra_mbuf_status status);
void hydra_q_flush(struct hydra_q *q);
void hydra_q_completed_one_mbuf(struct hydra_q *q);

const char *hydra_q_dir_string(struct hydra_q *q);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_QUEUE_H */
