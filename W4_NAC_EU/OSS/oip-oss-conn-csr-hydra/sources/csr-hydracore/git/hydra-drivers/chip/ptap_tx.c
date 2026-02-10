/*
 * Hydra driver -- packet taps (message transmission).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#include <hydra/ptap.h>
#include <hydra/queue_pair.h>
#include <hydra/service.h>

/**
 * Put an mbuf onto a packet tap's send queue.
 *
 * Use hydra_ptap_send_fragment_prepare() to get mbufs from this send
 * queue.  Then call hydra_ptap_send_fragment_done() to complete each
 * fully or partially sent mbuf.
 *
 * @param ptap The packet tap.
 * @param mbuf The mbuf to enqueue.
 *
 * @see hydra_ptap_send_ready()
 */
void hydra_ptap_send_enqueue(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&ptap->lock, &istate);
	os_list_add_tail(&ptap->send_q, &mbuf->node);
	os_spinlock_unlock_intrestore(&ptap->lock, &istate);
}

/**
 * Are there mbufs in the packet tap's send queue?
 *
 * @param ptap The packet tap.
 *
 * @return true if there are mbufs ready to be sent; false otherwise.
 */
bool hydra_ptap_send_ready(struct hydra_ptap *ptap)
{
	bool            ready;
	os_int_status_t istate;

	os_spinlock_lock_intsave(&ptap->lock, &istate);
	ready = !os_list_empty(&ptap->send_q);
	os_spinlock_unlock_intrestore(&ptap->lock, &istate);

	return ready;
}

static void __hydra_ptap_send_complete(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf,
				       enum hydra_mbuf_status status)
{
	struct hydra_hif *hif = mbuf->q->hif;
	OS_UNUSED_PARAMETER(ptap);

	mbuf->status = status;

	hydra_complete_enqueue(&hif->complete, mbuf);
}

/**
 * Complete a sent mbuf.
 *
 * Packet tap interfaces should call this when an mbuf has been sent.
 * The mbuf will be placed onto the complete queue which will then
 * call the mbuf's complete callback.
 *
 * @note Do not call this from the packet tap's cancel() callback as
 * it will deadlock.  Use hydra_ptap_send_cancelled() instead.
 *
 * @param ptap   The packet tap.
 * @param mbuf   The completed mbuf.
 * @param status The completion status of the mbuf.
 *
 * @see hydra_complete_enqueue()
 */
void hydra_ptap_send_complete(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf,
			      enum hydra_mbuf_status status)
{
	os_int_status_t istate;

	/* PTAP control messages don't have an associated queue, so call
	 * the complete callback directly. */
	if (mbuf->q == NULL) {
		mbuf->complete(mbuf);
		return;
	}

	os_spinlock_lock_intsave(&mbuf->q->hif->lock, &istate);
	__hydra_ptap_send_complete(ptap, mbuf, status);
	os_spinlock_unlock_intrestore(&mbuf->q->hif->lock, &istate);
}

/**
 * Complete a cancelled mbuf.
 *
 * If the packet tap interface cancels an mbuf, it must be completed
 * by calling this function.
 *
 * @param ptap   The packet tap.
 * @param mbuf   The cancelled mbuf.
 * @param status The completion status of the mbuf.
 */
void hydra_ptap_send_cancelled(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf,
			       enum hydra_mbuf_status status)
{
	if (mbuf == ptap->sending)
		/* If the mbuf is currently being sent, set its status so
		 * hydra_ptap_send_fragment_done() will complete it. */
		mbuf->status = status;
	else {
		os_list_del(&mbuf->node);
		__hydra_ptap_send_complete(ptap, mbuf, status);
	}
}

/**
 * Prepare to next mbuf to send.
 *
 * The packet tap interface should send up to mbuf->length bytes
 * starting from mbuf->data.
 *
 * The packet tap interface must call hydra_ptap_send_fragment_done()
 * before calling hydra_ptap_send_fragment_prepare() again.
 *
 * @param ptap The packet tap.
 *
 * @return The mbuf to send; or NULL if there are no further mbufs to
 * send.
 */
struct hydra_mbuf *hydra_ptap_send_fragment_prepare(struct hydra_ptap *ptap)
{
	struct hydra_mbuf *mbuf = NULL;
	os_int_status_t   istate;

	os_spinlock_lock_intsave(&ptap->lock, &istate);

	if (!os_list_empty(&ptap->send_q)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&ptap->send_q);
		ptap->sending = mbuf;
	}

	os_spinlock_unlock_intrestore(&ptap->lock, &istate);

	return mbuf;
}

/**
 * Indicate that all or part of an mbuf has been sent.
 *
 * @param ptap The packet tap.
 * @param mbuf The mbuf whose data was sent.
 * @param sent Number of bytes that were sent, or 0 if no bytes were
 *             sent (e.g., if an error occurred).
 */
void hydra_ptap_send_fragment_done(struct hydra_ptap *ptap, struct hydra_mbuf *mbuf, size_t sent)
{
	bool            complete = false;
	os_int_status_t istate;

	os_spinlock_lock_intsave(&ptap->lock, &istate);

	hydra_mbuf_pull(mbuf, sent);
	if (mbuf->length == 0 || mbuf->status) {
		os_list_del(&mbuf->node);
		complete = true;
	}
	ptap->sending = NULL;

	os_spinlock_unlock_intrestore(&ptap->lock, &istate);

	if (complete)
		hydra_ptap_send_complete(ptap, mbuf, mbuf->status);
}

/**
 * Cancel mbufs on a packet tap's internal send queue.
 *
 * This cancels one mbuf or all the mbufs for a specific queue.
 *
 * @param ptap           The packet tap.
 * @param q              The queue whose mbufs are to be cancelled.
 * @param mbuf_to_cancel The specific mbuf to cancel; or NULL to
 *                       cancel all mbufs.
 * @param status         Status to complete the cancelled mbufs with.
 *
 * @return true if at least one mbuf was cancelled; false otherwise.
 */
bool hydra_ptap_send_cancel(struct hydra_ptap *ptap, struct hydra_q *q,
			    struct hydra_mbuf *mbuf_to_cancel,
			    enum hydra_mbuf_status status)
{
	struct os_list_node *node, *next;
	bool                cancelled = false;
	os_int_status_t     istate;

	os_spinlock_lock_intsave(&ptap->lock, &istate);

	/*
	 * Go through the send queue, cancelling the mbufs if required.
	 */
	for (node = os_list_head(&ptap->send_q), next = node->prev;
	     node != os_list_end(&ptap->send_q);
	     node = next, next = node->next) {
		struct hydra_mbuf *mbuf = (struct hydra_mbuf *)node;

		/* Cancelling just this mbuf? */
		if (mbuf_to_cancel && mbuf_to_cancel == mbuf) {
			hydra_ptap_send_cancelled(ptap, mbuf, status);
			cancelled = true;
			break;
		}

		/* Cancelling all mbufs on a queue? */
		if (!mbuf_to_cancel && q == mbuf->q) {
			hydra_ptap_send_cancelled(ptap, mbuf, status);
			cancelled = true;
		}
	}

	os_spinlock_unlock_intrestore(&ptap->lock, &istate);

	return cancelled;
}
