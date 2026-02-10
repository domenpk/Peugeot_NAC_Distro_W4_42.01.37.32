/*
 * Hydra drivers -- SDIO HIF driver (I/O request queue).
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
#include <hydra/sdio.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "request.tmh"
#endif

static void hydra_sdio_request_cancel_mbuf(struct hydra_sdio_card       *card,
					   struct hydra_sdio_io_request *req,
					   enum hydra_mbuf_status       status);
/**
 * Enqueue a new I/O request.
 *
 * @note card->hif->lock must be held.
 *
 * @param card The SDIO card.
 * @param req  The I/O request to enqueue.
 */
void hydra_sdio_request_enqueue(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req)
{
	os_list_add_tail(&card->io_requests, &req->node);
	os_event32_raise(&card->event, 1);
}

/**
 * Dequeue the next highest priority I/O request.
 *
 * @param card The SDIO card.
 */
struct hydra_sdio_io_request *hydra_sdio_request_dequeue(struct hydra_sdio_card *card)
{
	struct hydra_hif             *hif = card->hif;
	struct os_list_node          *node;
	struct hydra_sdio_io_request *req = NULL;
	os_int_status_t              istate;

	os_spinlock_lock_intsave(&hif->lock, &istate);
	node = os_list_head(&card->io_requests);
	if (node != os_list_end(&card->io_requests)) {
		os_list_del(node);
		req = (struct hydra_sdio_io_request *)node;
		card->in_progress_request = req;
	}
	os_spinlock_unlock_intrestore(&hif->lock, &istate);

	return req;
}

/**
 * Complete an I/O request and its mbuf.
 *
 * @param card   The SDIO card.
 * @param req    The request to complete.
 * @param status Status to complete with mbuf with.
 */
void hydra_sdio_request_complete(struct hydra_sdio_card       *card,
				 struct hydra_sdio_io_request *req,
				 enum hydra_mbuf_status       status)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&card->hif->lock, &istate);

	card->in_progress_request = NULL;
	hydra_hif_complete(card->hif, req->mbuf, status);

	os_spinlock_unlock_intrestore(&card->hif->lock, &istate);

	os_free(req);
}

/**
 * Requeue an I/O request.
 *
 * This requeues the I/O request so it can be retried.  The ordering
 * of requests (for the same service) within the queue is preserved.
 *
 * If the maximum number of retries (#HYDRA_SDIO_MAX_REQUEST_RETRIES)
 * would be exceeded then the request is immediately completed with a
 * -EIO status.
 *
 * If the request's mbuf has been marked for cancellation, it will be
 * cancelled but the request will not be discarded and will be retried
 * with a different mbuf (if one becomes available).
 *
 * @param card The SDIO card.
 * @param req  The I/O request to be requeued.
 */
void hydra_sdio_request_requeue(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req)
{
	struct hydra_hif *hif = card->hif;
	os_int_status_t  istate;

	if (++req->retries > HYDRA_SDIO_MAX_REQUEST_RETRIES) {
		os_trace_err("sdio: F%d: %s request @ %d exceeded max retries",
			     req->func->function->sdioId.sdioFunction,
			     hydra_q_dir_string(req->mbuf->q), req->address);
		hydra_sdio_request_complete(card, req, -EIO);
		return;
	}

	os_spinlock_lock_intsave(&hif->lock, &istate);

	card->in_progress_request = NULL;
	os_list_add_head(&card->io_requests, &req->node);

	if (req->mbuf->status)
		hydra_sdio_request_cancel_mbuf(card, req, req->mbuf->status);

	os_spinlock_unlock_intrestore(&hif->lock, &istate);
}

/**
 * Are there any pending requests?
 *
 * @param card The SDIO card.
 *
 * @return true if there is a pending request; false otherwise.
 */
bool hydra_sdio_request_pending(struct hydra_sdio_card *card)
{
	struct hydra_hif *hif = card->hif;
	int              empty;
	os_int_status_t  istate;

	os_spinlock_lock_intsave(&hif->lock, &istate);
	empty = os_list_empty(&card->io_requests);
	os_spinlock_unlock_intrestore(&hif->lock, &istate);

	return !empty;
}


/**
 * A from-host request's mbuf is being cancelled.
 *
 * The request can be discarded.
 */
static void hydra_sdio_request_cancelling_from_host(struct hydra_sdio_card       *card,
						    struct hydra_sdio_io_request *req)
{
	OS_UNUSED_PARAMETER(card);

	os_list_del(&req->node);
	os_free(req);
}

/**
 * A to-host request's mbuf is being cancelled.
 *
 * To-host requests cannot be discarded as the firmware will get
 * confused.  Requests and mbufs also need to keep the same order.
 *
 * Cancelling a to-host request's mbuf leaves the request without an
 * mbuf.  Move the mbuf from a later request (for the same queue) into
 * this mbuf, and so on.
 *
 * For the last request get a new mbuf from the soft q (if available),
 * or move the request to the head of the pending requests list.
 *
 * In the following examples, Aa means request A has mbuf a. Requests
 * for other queues are omitted for clarity.
 *
 * Example 1: cancel 'b', no pending requests, mbuf 'e' and 'f' in
 * soft q.
 *
 *        | I/O request   | pending | soft q
 * ------------------------------------------
 * Before | (Aa Bb Cc Dd) | ()      | (e f)
 * After  | (Aa Bc Cd De) | ()      | (f)
 *
 * Example 2: cancel 'b', pending requests, empty soft q.
 *
 *        | I/O request   | pending | soft q
 * ------------------------------------------
 * Before | (Aa Bb Cc Dd) | (E F)   | ()
 * After  | (Aa Bc Cd)    | (D E F) | ()
 */
static void hydra_sdio_request_cancelling_to_host(struct hydra_sdio_card       *card,
						  struct hydra_sdio_io_request *req)
{
	struct hydra_sdio_q *hard_q = req->mbuf->q->hif_data;
	struct os_list_node *node;

	for (node = &req->node; node != os_list_end(&card->io_requests); node = node->next) {
		struct hydra_sdio_io_request *next_req = (struct hydra_sdio_io_request *)node;

		if (next_req->direction == HYDRA_Q_TO_HOST && next_req->mbuf->q == req->mbuf->q) {
			req->mbuf = next_req->mbuf;
			req = next_req;
		}
	}

	req->mbuf = hydra_q_dequeue(req->mbuf->q);
	if (req->mbuf == NULL) {
		os_list_del(&req->node);
		os_list_add_head(&hard_q->pending_reqs, &req->node);
	}
}

/**
 * Cancel a single request's mbuf.
 *
 * Cancelling a requests mbuf is different for from-host and to-host
 * requests.
 */
static void hydra_sdio_request_cancel_mbuf(struct hydra_sdio_card       *card,
					   struct hydra_sdio_io_request *req,
					   enum hydra_mbuf_status       status)
{
	struct hydra_mbuf *mbuf = req->mbuf;

	if (req->direction == HYDRA_Q_FROM_HOST)
		hydra_sdio_request_cancelling_from_host(card, req);
	else
		hydra_sdio_request_cancelling_to_host(card, req);

	hydra_hif_complete(card->hif, mbuf, status);
}

/**
 * Cancel all the mbufs on a queue.
 *
 * @note Must be called with hif->lock held.
 *
 * @param card   The SDIO card.
 * @param q      The queue whose mbufs are to be cancelled.
 * @param mbuf   The specific mbuf to cancel; or NULL to cancel all mbufs.
 * @param status Status to complete the cancelled mbufs with.
 *
 * @return true if at least one mbuf was cancelled; false otherwise.
 */
bool hydra_sdio_request_cancel(struct hydra_sdio_card *card, struct hydra_q *q,
			       struct hydra_mbuf *mbuf,
			       enum hydra_mbuf_status status)
{
	struct hydra_sdio_io_request *req;
	struct hydra_sdio_q          *hard_q;
	struct os_list_node          *node, *prev;
	bool                         cancelled = true;

	/*
	 * Is the in progress request to be cancelled?  If so, mark it as
	 * such and it will either be completed successfully or it will be
	 * retried and cancelled at that point.
	 */
	req = card->in_progress_request;
	if (req)
		if ((mbuf && req->mbuf == mbuf) || (!mbuf || req->mbuf->q == q)) {
			req->mbuf->status = status;
			cancelled = true;
			if (mbuf)
				return cancelled;
		}

	/*
	 * Go through the I/O requests, cancelling the mbufs if required
	 * and moving the requests to the pending requests list.
	 *
	 * The requests queue is scanned from tail to head to preserve the
	 * ordering when the requests are added to the pending requests
	 * list.
	 */
	for (node = os_list_tail(&card->io_requests), prev = node->prev;
	     node != os_list_end(&card->io_requests);
	     node = prev, prev = node->prev) {
		req = (struct hydra_sdio_io_request *)node;
		hard_q = req->mbuf->q->hif_data;

		/* Cancelling just this mbuf? */
		if (mbuf && req->mbuf == mbuf) {
			hydra_sdio_request_cancel_mbuf(card, req, status);
			return true;
		}

		/*
		 * Cancelling all mbufs on this queue?
		 *
		 * Complete the mbuf and move the request to the pending
		 * requests list.
		 */
		if (!mbuf && req->mbuf->q == q) {
			hydra_hif_complete(card->hif, req->mbuf, status);
			req->mbuf = NULL;
			os_list_del(&req->node);
			os_list_add_head(&hard_q->pending_reqs, &req->node);
			cancelled = true;
		}
	}

	return cancelled;
}
