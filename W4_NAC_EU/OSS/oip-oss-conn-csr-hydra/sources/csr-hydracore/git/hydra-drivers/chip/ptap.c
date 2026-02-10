/*
 * Hydra driver -- packet taps (core functionality).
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
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/queue_pair.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap.tmh"
#endif

#define ptap_node_to_q_pair(node) \
	((struct hydra_q_pair *)((uint8_t *)node - offsetof(struct hydra_q_pair, ptap_node)))

static void hydra_ptap_free(void *arg)
{
	struct hydra_ptap *ptap = arg;

	os_spinlock_destroy(&ptap->lock);
	os_refcount_destroy(&ptap->refs);
	os_free(ptap);
}

/**
 * Create a packet tap.
 *
 * The packet tap has an initial reference count of 1 and should be
 * dereferenced (by calling hydra_ptap_unref()) when no longer
 * required.
 *
 * @param size The size in byte of the memory to allocate.  This must
 *             be at least sizeof(struct hydra_ptap).
 *
 * @return A pointer to the new packet tap; or NULL if insufficient
 * memory was available.
 */
struct hydra_ptap *hydra_ptap_create(size_t size)
{
	struct hydra_ptap *ptap;

	OS_ASSERT(size >= sizeof(*ptap));

	ptap = os_alloc(size);
	if (ptap == NULL)
		return NULL;

	os_refcount_init(&ptap->refs, hydra_ptap_free, ptap);
	os_list_init(&ptap->q_pairs);
	os_list_init(&ptap->send_q);
	os_spinlock_init(&ptap->lock);

	return ptap;
}

static void func_detach_and_del(struct os_list_node *node, void *arg)
{
	struct hydra_ptap   *ptap = arg;
	struct hydra_q_pair *q_pair = ptap_node_to_q_pair(node);

	hydra_ptap_detach_and_del(ptap, q_pair);
}

static void func_discard_response(struct os_list_node *node, void *arg)
{
	struct hydra_mbuf *mbuf = (struct hydra_mbuf *)node;
	OS_UNUSED_PARAMETER(arg);

	OS_ASSERT(mbuf->q == NULL);

	mbuf->complete(mbuf);
}

/**
 * Destroy a packet tap.
 *
 * This destroys a packet tap previously created with
 * hydra_ptap_create().  Any attached queue pairs will be detached.
 *
 * The packet tap will still need to be unreferenced with
 * hydra_ptap_unref() to free the memory.
 *
 * The packet tap interface should call this as part of shutting down
 * a packet tap once no further packets can be received (i.e., do not
 * call hydra_ptap_receive() after calling hydra_ptap_destroy()).
 *
 * @param ptap The packet tap to destroy.
 */
void hydra_ptap_destroy(struct hydra_ptap *ptap)
{
	os_list_for_each(&ptap->q_pairs, func_detach_and_del, ptap);

	hydra_isp_force_unregister_client_from_ptap(ptap);
	hydra_force_unregister_service_driver_from_ptap(ptap);

	/* Even after detaching all queue pairs, there might still be PTAP
	 * control message responses in the send queue.  Discard these. */
	os_list_for_each(&ptap->send_q, func_discard_response, ptap);
}

/**
 * Increase a packet tap's reference count.
 *
 * @param ptap The packet tap.
 */
void hydra_ptap_ref(struct hydra_ptap *ptap)
{
	os_refcount_get(&ptap->refs);
}

/**
 * Decrease a packet tap's reference count.
 *
 * If the packet taps' reference count reaches zero the memory will be
 * freed.
 *
 * @param ptap The packet tap.
 */
void hydra_ptap_unref(struct hydra_ptap *ptap)
{
	if (ptap)
		os_refcount_put(&ptap->refs);
}

enum ptap_status_code hydra_ptap_err_to_status(int ret)
{
	switch (ret) {
	case 0:
		return PTAP_STATUS_SUCCESS;
	case -EINVAL:
		return PTAP_STATUS_INVALID_STATE;
	case -ENOMEM:
		return PTAP_STATUS_NO_MEMORY;
	case -ENOTSUP:
		return PTAP_STATUS_NOT_SUPPORTED;
	case -ENXIO:
		return PTAP_STATUS_UNKNOWN_INTERFACE;
	case -ETIMEDOUT:
		return PTAP_STATUS_TIMEOUT;
	case -EAGAIN:
		return PTAP_STATUS_DEVICE_BUSY;
	case -EIO:
		return PTAP_STATUS_DEVICE_ERROR;
	case -ENODEV:
		return PTAP_STATUS_NO_DEVICE;
	default:
		return PTAP_STATUS_UNKNOWN_ERROR;
	}
}

struct match_q_pair_data {
	uint16_t class;
	uint16_t sid;
	uint16_t conid;
};

static bool match_sid_conid(struct os_list_node *node, void *arg)
{
	struct match_q_pair_data *ids = arg;
	struct hydra_q_pair      *q_pair = ptap_node_to_q_pair(node);

	return q_pair->to_host->service->sid == ids->sid
	       && q_pair->to_host->conid == ids->conid;
}

static bool match_class_conid(struct os_list_node *node, void *arg)
{
	struct match_q_pair_data *ids = arg;
	struct hydra_q_pair      *q_pair = ptap_node_to_q_pair(node);

	return q_pair->to_host->service->class == ids->class
	       && q_pair->to_host->conid == ids->conid;
}

struct hydra_q_pair *hydra_ptap_find_q_pair_by_sid_conid(struct hydra_ptap *ptap,
							 uint16_t sid, uint16_t conid)
{
	struct match_q_pair_data ids;
	struct os_list_node      *node;

	ids.sid   = sid;
	ids.conid = conid;

	node = os_list_find(&ptap->q_pairs, match_sid_conid, &ids);
	if (node == NULL)
		return NULL;
	return ptap_node_to_q_pair(node);
}

struct hydra_q_pair *hydra_ptap_find_q_pair_by_class_conid(struct hydra_ptap *ptap,
							   uint16_t class, uint16_t conid)
{
	struct match_q_pair_data ids;
	struct os_list_node      *node;

	ids.class = class;
	ids.conid = conid;

	node = os_list_find(&ptap->q_pairs, match_class_conid, &ids);
	if (node == NULL)
		return NULL;
	return ptap_node_to_q_pair(node);
}


/**
 * Add a queue pair to a packet tap's list.
 *
 * @param ptap   The packet tap.
 * @param q_pair The queue pair.
 */
void hydra_ptap_add_q_pair(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair)
{
	os_list_add_tail(&ptap->q_pairs, &q_pair->ptap_node);

	/*
	 * Reference the HIF the queue is currently mapped to as we may
	 * call hydra_ptap_detach_and_del() after the HIF has been
	 * deleted.
	 */
	q_pair->ptap_hif = q_pair->service->hif;
	hydra_hif_ref(q_pair->ptap_hif);
}

/**
 * Detach a queue pair and delete it from a packet tap's list of
 * attached queue pairs.
 *
 * If the queue pair is not used by a service driver, this also
 * deletes the queue pair from the service.
 *
 * @param ptap   The packet tap.
 * @param q_pair The queue pair to be detached and deleted.
 */
void hydra_ptap_detach_and_del(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair)
{
	bool unused = false;

	os_mutex_lock(&q_pair->service->mutex);

	hydra_ptap_detach(ptap, q_pair);

	/*
	 * If the queue pair was unused, remove the queue pair and unmap
	 * it.  The to-host and from-host queues are flushed once we
	 * unlock service->mutex (see hydra_q_flush() for why).
	 */
	if (!q_pair->used) {
		hydra_hif_unmap_q_pair(q_pair->service->hif, q_pair);
		unused = true;
	}

	os_mutex_unlock(&q_pair->service->mutex);

	if (unused) {
		hydra_q_flush(q_pair->from_host);
		hydra_q_flush(q_pair->to_host);
	}

	os_list_del(&q_pair->ptap_node);
	hydra_hif_unref(q_pair->ptap_hif);
	hydra_q_pair_unref(q_pair);
}

/**
 * Attach a queue pair to a packet tap.
 *
 * The queue pair is put in the SNIFFED state.
 *
 * The queue pair must be mapped.
 *
 * @note The service mutex for the q_pair's service must be held.
 *
 * @param ptap   The packet tap.
 * @param q_pair The queue pair to be attached.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_ptap_attach(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair)
{
	struct hydra_hif *hif;
	int              ret;
	os_int_status_t  istate;

	hif = q_pair->service->hif;

	os_spinlock_lock_intsave(&hif->lock, &istate);

	if (q_pair->ptap_state != HYDRA_PTAP_Q_UNATTACHED) {
		ret = -EINVAL;
		goto out;
	}

	q_pair->ptap_state = HYDRA_PTAP_Q_SNIFFED;
	q_pair->ptap       = ptap;

	ret = 0;

out:
	os_spinlock_unlock_intrestore(&hif->lock, &istate);
	return ret;
}

/**
 * Detach a queue pair from a packet tap.
 *
 * The queue pair must be mapped.
 *
 * @note The service mutex for the q_pair's service must be held.
 *
 * @param ptap   The packet tap.
 * @param q_pair The queue pair to be attached.
 *
 * @return 0 on success; -ve error code otherwise.
 */
void hydra_ptap_detach(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair)
{
	struct hydra_hif *hif;
	os_int_status_t  istate;

	/*
	 * If the queue pair is already detached it may have been detached
	 * when the service was being unmapped.  q_pair->service->hif will
	 * not be valid in this case.  So, check for the UNATTACHED state
	 * first.
	 */
	if (q_pair->ptap_state == HYDRA_PTAP_Q_UNATTACHED)
		return;

	hif = q_pair->service->hif;

	os_spinlock_lock_intsave(&hif->lock, &istate);

	switch (q_pair->ptap_state) {
	case HYDRA_PTAP_Q_UNATTACHED:
		break;
	case HYDRA_PTAP_Q_SNIFFED:
		q_pair->ptap_state = HYDRA_PTAP_Q_UNATTACHED;
		break;
	case HYDRA_PTAP_Q_CONTROLLED:
		break;
	}

	os_spinlock_unlock_intrestore(&hif->lock, &istate);

	if (q_pair->ptap_state == HYDRA_PTAP_Q_CONTROLLED)
		hydra_ptap_clear_controlled(ptap, q_pair);
}

static void hydra_ptap_to_host_complete(struct hydra_mbuf *mbuf);
static void hydra_ptap_to_host_send_complete(struct hydra_mbuf *mbuf);

static void hydra_ptap_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	hydra_mbuf_reuse(mbuf, mbuf->q->q_pair->ptap_mbuf_size);

	mbuf->complete = hydra_ptap_to_host_complete;

	hydra_q_enqueue(mbuf->q, mbuf);
}

static void hydra_ptap_to_host_complete(struct hydra_mbuf *mbuf)
{
	struct hydra_ptap *ptap = mbuf->priv;
	os_int_status_t   istate;

	/* Don't requeue cancelled mbufs */
	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		hydra_mbuf_free(mbuf);
		return;
	}

	/* If the mbuf failed, reuse it immediately. Otherwise, send it
	 * via the packet tap interface. */
	if (mbuf->status != HYDRA_MBUF_STATUS_OK)
		hydra_ptap_requeue_to_host_mbuf(mbuf);
	else {
		/*
		 * Increase the uncompleted count as this mbuf isn't
		 * considered complete until it's been sent by the packet tap
		 * interface.
		 */
		os_spinlock_lock_intsave(&mbuf->q->hif->lock, &istate);
		mbuf->q->uncompleted++;
		os_spinlock_unlock_intrestore(&mbuf->q->hif->lock, &istate);

		mbuf->complete = hydra_ptap_to_host_send_complete;
		hydra_ptap_send_data(ptap, mbuf->q, mbuf);
	}
}

static void hydra_ptap_to_host_send_complete(struct hydra_mbuf *mbuf)
{
	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		hydra_mbuf_free(mbuf);
		return;
	}

	hydra_ptap_requeue_to_host_mbuf(mbuf);
}

/*
 * Enqueue and cancel callbacks for the to-ptap and from-ptap queues
 * which are used when a queue pair is CONTROLLED.  See
 * hydra_ptap_set_controlled().
 */
static bool hydra_ptap_to_ptap_enqueue(struct hydra_hif *hif, struct hydra_q *q,
				       struct hydra_mbuf *mbuf)
{
	OS_UNUSED_PARAMETER(hif);
	hydra_ptap_send_data(q->q_pair->ptap, q, mbuf);
	return true;
}

static bool hydra_ptap_to_ptap_cancel(struct hydra_hif *hif, struct hydra_q *q,
				      struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	OS_UNUSED_PARAMETER(hif);
	OS_UNUSED_PARAMETER(q);
	OS_UNUSED_PARAMETER(mbuf);
	OS_UNUSED_PARAMETER(status);
	/*
	 * This is a nop as hydra_q_cancel() already cancels mbufs
	 * from the ptap send queue. Can the send queue be checked here
	 * instead?
	 */
	return false;
}

static bool hydra_ptap_from_ptap_enqueue(struct hydra_hif *hif, struct hydra_q *q,
					 struct hydra_mbuf *mbuf)
{
	OS_UNUSED_PARAMETER(hif);
	OS_UNUSED_PARAMETER(q);
	OS_UNUSED_PARAMETER(mbuf);
	/* Leave the mbuf on the soft queue. */
	return false;
}

static bool hydra_ptap_from_ptap_cancel(struct hydra_hif *hif, struct hydra_q *q,
					struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	OS_UNUSED_PARAMETER(hif);
	OS_UNUSED_PARAMETER(q);
	OS_UNUSED_PARAMETER(mbuf);
	OS_UNUSED_PARAMETER(status);
	/* nop as mbufs on the from-ptap queue queue can only be on the
	 * soft queue. */
	return false;
}

/**
 * Set a queue pair attached to a packet tap as controlled.
 *
 * @note The service mutex for the queue pair's service must be held.
 *
 * @param ptap          The packet tap.
 * @param q_pair        The queue pair to be controlled.
 * @param to_host_count Number of to-host mbufs to allocated.
 * @param to_host_size  Size of the to-host mbufs.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_ptap_set_controlled(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair,
			      uint16_t to_host_count, size_t to_host_size)
{
	struct hydra_hif  *hif;
	struct os_list    to_host;
	struct hydra_mbuf *mbuf;
	int               i;
	int               ret;
	os_int_status_t   istate;

	hif = q_pair->service->hif;

	os_list_init(&to_host);

	/* Allocate all the requested to-host mbufs and store then in a
	 * temporary list. */
	for (i = 0; i < to_host_count; i++) {
		mbuf = hydra_mbuf_alloc(to_host_size);
		if (mbuf == NULL) {
			ret = -ENOMEM;
			goto err;
		}
		os_list_add_tail(&to_host, &mbuf->node);
	}

	os_spinlock_lock_intsave(&hif->lock, &istate);

	if (q_pair->ptap_state != HYDRA_PTAP_Q_SNIFFED) {
		ret = -EINVAL;
		os_spinlock_unlock_intrestore(&hif->lock, &istate);
		goto err;
	}
	q_pair->ptap_state = HYDRA_PTAP_Q_CONTROLLED;

	q_pair->from_ptap->enqueue = hydra_ptap_from_ptap_enqueue;
	q_pair->from_ptap->cancel  = hydra_ptap_from_ptap_cancel;
	q_pair->to_ptap->enqueue = hydra_ptap_to_ptap_enqueue;
	q_pair->to_ptap->cancel  = hydra_ptap_to_ptap_cancel;

	os_spinlock_unlock_intrestore(&hif->lock, &istate);

	q_pair->ptap_mbuf_size = to_host_size;

	/*
	 * Cancel any mbufs that the service driver enqueued on the
	 * to-host queue.  The service driver will requeue them onto the
	 * upper soft q.
	 *
	 * No need for a flush here as the packet tap will only see
	 * to-host packets received into the mbufs queued by this
	 * function..
	 */
	hydra_q_cancel_all(q_pair->to_host, HYDRA_MBUF_STATUS_REQUEUE);

	/* Now enqueue the to-host mbufs. */
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		mbuf->complete = hydra_ptap_to_host_complete;
		mbuf->priv     = ptap;
		hydra_q_enqueue(q_pair->to_host, mbuf);
	}

	return 0;

err:
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		hydra_mbuf_free(mbuf);
	}
	return ret;
}


/**
 * Clear the controlled state of a queue pair attached to a packet
 * tap.
 *
 * @note The service mutex for the queue pair's service must be held.
 *
 * @param ptap   The packet tap.
 * @param q_pair The CONTROLLED queue pair to be set to UNATTACHED.
 *
 * @return 0 on success; -ve error code otherwise.
 */
void hydra_ptap_clear_controlled(struct hydra_ptap *ptap, struct hydra_q_pair *q_pair)
{
	struct hydra_hif *hif;
	os_int_status_t  istate;
	OS_UNUSED_PARAMETER(ptap);

	hif = q_pair->service->hif;

	hydra_q_cancel_all(q_pair->to_host, HYDRA_MBUF_STATUS_CANCELED);
	hydra_q_cancel_all(q_pair->from_host, HYDRA_MBUF_STATUS_CANCELED);

	os_spinlock_lock_intsave(&hif->lock, &istate);
	q_pair->ptap_state = HYDRA_PTAP_Q_UNATTACHED;
	os_spinlock_unlock_intrestore(&hif->lock, &istate);

	/*
	 * Requeue the mbufs on to from-ptap onto the to-host queue by
	 * cancelling them all and having the complete thread requeue
	 * them.
	 */
	hydra_q_cancel_all(q_pair->from_ptap, HYDRA_MBUF_STATUS_REQUEUE);
}

/**
 * Send a data packet from a packet tap interface.
 *
 * This appends the PTAP_DATA_UP or PTAP_DATA_DOWN headers before
 * sending the mbuf.
 *
 * @param ptap The packet tap.
 * @param q    The queue the mbuf is from.
 * @param mbuf The mbuf to send.
 */
void hydra_ptap_send_data(struct hydra_ptap *ptap, struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	uint8_t *hdr;

	hydra_mbuf_push(mbuf, 8);
	hdr = mbuf->data;

	hdr[0] = q->direction == HYDRA_Q_FROM_HOST ? PTAP_DATA_DOWN : PTAP_DATA_UP;
	hdr[1] = 0;
	hdr[2] = (q->service->class >> 0) & 0xff;
	hdr[3] = (q->service->class >> 8) & 0xff;
	hdr[4] = (q->service->sid >> 0) & 0xff;
	hdr[5] = (q->service->sid >> 8) & 0xff;
	hdr[6] = (q->conid >> 0) & 0xff;
	hdr[7] = (q->conid >> 8) & 0xff;

	ptap->send(ptap, mbuf);
}

/**
 * Copy and send an mbuf.
 *
 * @param ptap The packet tap to send the packet out on.
 * @param q    The queue the packet is from.
 * @param mbuf The packet to send.
 */
void hydra_ptap_copy_and_send(struct hydra_ptap *ptap, struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	struct hydra_mbuf *copy;

	if (mbuf->status != HYDRA_MBUF_STATUS_OK)
		return;

	copy = hydra_mbuf_alloc_atomic(mbuf->length);
	if (copy == NULL) {
		os_trace_err("hydra: no memory to sniff mbuf on queue %d/%04x %s",
			     q->service->sid, q->conid, hydra_q_dir_string(q));
		return;
	}

	copy->complete = hydra_mbuf_free;
	memcpy(copy->data, mbuf->data, mbuf->length);
	hydra_ptap_send_data(ptap, q, copy);
}
