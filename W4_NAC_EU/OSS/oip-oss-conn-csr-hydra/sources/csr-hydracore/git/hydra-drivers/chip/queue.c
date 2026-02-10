/*
 * Hydra driver -- queues (unidirectional logical pipes)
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
#include <hydra/queue.h>
#include <hydra/service.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "queue.tmh"
#endif

static void hydra_q_free(void *arg)
{
	struct hydra_q *q = arg;

	os_refcount_destroy(&q->refs);
	os_free(q);
}

static void hydra_q_init(struct hydra_q *q)
{
	os_refcount_init(&q->refs, hydra_q_free, q);
	os_list_init(&q->soft_q);
}

/**
 * Create a queue.
 *
 * This allocates and iniatializes a new (empty) queue for a given
 * service, direction, and CONID.
 *
 * The queue has an initial reference count of 1 and should be
 * dereferenced (by calling hydra_q_unref()) when no longer required.
 *
 * @param q_pair The queue pair this queue is part of.
 * @param conid  The CONID for the new queue.
 * @param dir    The direction for the new queue.
 *
 * @return A pointer to the new queue; or NULL if insufficient memory
 * was available.
 */
struct hydra_q *hydra_q_create(struct hydra_q_pair *q_pair, uint16_t conid,
			       enum hydra_q_dir dir)
{
	struct hydra_q *q;

	q = os_alloc(sizeof(*q));
	if (q == NULL)
		return NULL;

	hydra_q_init(q);

	q->q_pair    = q_pair;
	q->hif       = q_pair->service->hif;
	q->service   = q_pair->service;
	q->conid     = conid;
	q->direction = dir;

	return q;
}

static bool complete_immediately(struct hydra_hif *hif, struct hydra_q *q,
				 struct hydra_mbuf *mbuf)
{
	OS_UNUSED_PARAMETER(q);
	hydra_hif_complete(hif, mbuf, HYDRA_MBUF_STATUS_OK);
	return true;
}

/**
 * Create a queue which immediately completes anything enqueued on it.
 *
 * Any mbuf enqueued (with hydra_q_enqueue()) onto a queue created by
 * this function will be immediately completed with a status of
 * #HYDRA_MBUF_STATUS_OK.
 *
 * Such a queue is useful for calling mbuf complete callbacks from a
 * another thread.  The queue must be destroyed when no longer
 * required by calling hydra_q_flush() and then hydra_q_unref().
 *
 * @param service The service this queue is for.
 *
 * @return A pointer to the new queue; or NULL if insufficient memory
 * was available.
 */
struct hydra_q *hydra_q_create_completer(struct hydra_service *service)
{
	struct hydra_q *q;

	q = os_alloc(sizeof(*q));
	if (q == NULL)
		return NULL;

	hydra_q_init(q);

	q->q_pair    = NULL;
	q->hif       = service->hif;
	q->service   = service;
	q->conid     = 0;
	q->direction = HYDRA_Q_FROM_HOST;

	q->enqueue = complete_immediately;

	return q;
}

/**
 * Increase a queue's reference count.
 *
 * @param q The queue.
 */
void hydra_q_ref(struct hydra_q *q)
{
	os_refcount_get(&q->refs);
}

/**
 * Decrease a queue's reference count.
 *
 * If the queue's reference count reaches zero the memory will be
 * freed.
 *
 * This function does nothing if \e q is NULL.
 *
 * @param q The queue.
 */
void hydra_q_unref(struct hydra_q *q)
{
	if (q)
		os_refcount_put(&q->refs);
}

void __hydra_q_enqueue(struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	bool queued = false;

	mbuf->q = q;

	q->uncompleted++;

	if (q->auto_cancel) {
		mbuf->status = HYDRA_MBUF_STATUS_CANCELED;
		hydra_complete_enqueue(&q->hif->complete, mbuf);
		return;
	}

	if (q->enqueue && os_list_empty(&q->soft_q))
		queued = q->enqueue(q->hif, q, mbuf);
	if (!queued)
		os_list_add_tail(&q->soft_q, &mbuf->node);
}

/**
 * Put an mbuf onto a queue.
 *
 * @param q The queue.
 * @param mbuf The mbuf to add to the tail of the queue.
 */
void hydra_q_enqueue(struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&q->hif->lock, &istate);
	__hydra_q_enqueue(q, mbuf);
	os_spinlock_unlock_intrestore(&q->hif->lock, &istate);
}

/**
 * Remove the mbuf from the head of a queue.
 *
 * @note q->hif->lock must be held.
 *
 * @param q The queue.
 *
 * @return A pointer to the mbuf that was at the head of the queue; or
 * NULL if the queue was empty.
 */
struct hydra_mbuf *hydra_q_dequeue(struct hydra_q *q)
{
	struct hydra_mbuf *mbuf;

	if (os_list_empty(&q->soft_q))
		mbuf = NULL;
	else {
		mbuf = (struct hydra_mbuf *)os_list_head(&q->soft_q);
		os_list_del(&mbuf->node);
	}
	return mbuf;
}

static void __hydra_q_cancel(struct hydra_q *q, struct hydra_mbuf *mbuf,
			     enum hydra_mbuf_status status)
{
	struct os_list_node *node, *next;
	bool                cancelled = false;

	/*
	 * The mbuf or mbufs might be one of three different queues: a)
	 * the packet tap interface's send queue; b) the HIF's hardware
	 * queue; or c) the soft queue.
	 */

	/* Ptap send queue. */
	if (q->q_pair->ptap_state == HYDRA_PTAP_Q_CONTROLLED) {
		cancelled = q->q_pair->ptap->cancel(q->q_pair->ptap, mbuf ? NULL : q, mbuf, status);
		if (mbuf && cancelled)
			return;
	}

	/* Hardware queue. */
	cancelled = q->cancel(q->hif, q, mbuf, status);
	if (mbuf && cancelled)
		return;

	/* Soft queue. */
	for (node = os_list_head(&q->soft_q), next = node->next;
	     node != os_list_end(&q->soft_q);
	     node = next, next = node->next) {
		struct hydra_mbuf *m = (struct hydra_mbuf *)node;

		if (mbuf == NULL || m == mbuf) {
			os_list_del(&m->node);
			hydra_hif_complete(q->hif, m, status);
			if (mbuf)
				break;
		}
	}
}

/**
 * Cancel a queued mbuf.
 *
 * This causes queued mbufs to be completed early.  Cancelled
 * from-host mbufs may not have been been sent and cancelled to-from
 * mbufs may not have any received data in them.
 *
 * Cancellation is asynchronous and cancelled mbufs may be completed
 * out-of-order.
 *
 * @param q      The queue.
 * @param mbuf   The mbuf to cancel.
 * @param status The status to set the cancelled mbufs to.
 */
void hydra_q_cancel(struct hydra_q *q, struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&q->hif->lock, &istate);
	__hydra_q_cancel(q, mbuf, status);
	os_spinlock_unlock_intrestore(&q->hif->lock, &istate);
}

/**
 * Cancel all enqueued mbufs.
 *
 * This causes all the queued mbufs to be completed early.  Cancelled
 * from-host mbufs may not have been been sent and cancelled to-from
 * mbufs may not have any received data in them.
 *
 * Cancellation is asynchronous and cancelled mbufs may be completed
 * out-of-order.
 *
 * If \e status is CANCELED (and there are uncompleted mbufs) this
 * will also set the queue to auto-cancel any mbufs that are enqueued.
 * This allows hydra_q_flush() to be used safely even if a
 * non-cancelled mbuf in the complete queue is requeued.
 * Auto-cancellation is cleared once there are no uncompleted mbufs.
 *
 * @param q      The queue.
 * @param status The status to set the cancelled mbufs to.
 */
void hydra_q_cancel_all(struct hydra_q *q, enum hydra_mbuf_status status)
{
	os_int_status_t istate;

	os_spinlock_lock_intsave(&q->hif->lock, &istate);
	if (q->uncompleted > 0 && status == HYDRA_MBUF_STATUS_CANCELED)
		q->auto_cancel = true;
	__hydra_q_cancel(q, NULL, status);
	os_spinlock_unlock_intrestore(&q->hif->lock, &istate);
}

/**
 * Flush a queue and wait for the mbufs to be completed
 *
 * This waits for all mbufs previously enqueued onto this queue to be
 * completed.
 *
 * Queues must be flushed before they can be unmapped from a host
 * interface.
 *
 * @note Do not call this from a mbuf complete callback or while
 * holding a lock that is also locked in an mbuf completion as it may
 * deadlock.
 *
 * @param q The queue to flush.
 */
void hydra_q_flush(struct hydra_q *q)
{
	os_event_t      flushed_event;
	bool            need_to_wait = false;
	os_int_status_t istate;

	os_event_init(&flushed_event);

	os_spinlock_lock_intsave(&q->hif->lock, &istate);
	if (q->uncompleted > 0) {
		need_to_wait = true;
		q->flushed_event = &flushed_event;
	}
	os_spinlock_unlock_intrestore(&q->hif->lock, &istate);

	if (need_to_wait)
		os_event_wait(&flushed_event);

	os_event_destroy(&flushed_event);
}

/**
 * An mbuf from this queue has been completed.
 *
 * This decreases the count of uncompleted mbufs. If there are no
 * uncompleted mbufs q->flushed is called (if it's set).
 *
 * @note q->hif->lock must be held.
 *
 * @param q The queue.
 */
void hydra_q_completed_one_mbuf(struct hydra_q *q)
{
	os_event_t *event;

	if (--q->uncompleted == 0) {
		q->auto_cancel = false;
		if (q->flushed_event) {
			event = q->flushed_event;
			q->flushed_event = NULL;
			os_event_raise(event, 1);
		}
	}
}

/**
 * Return a string describing the direction of a queue.
 *
 * @param q The queue.
 *
 * @return String describing the direction of the queue.
 */
const char *hydra_q_dir_string(struct hydra_q *q)
{
	switch (q->direction) {
	case HYDRA_Q_FROM_HOST:
		return "from-host";
	case HYDRA_Q_TO_HOST:
		return "to-host";
	}
	return "(invalid direction)";
}
