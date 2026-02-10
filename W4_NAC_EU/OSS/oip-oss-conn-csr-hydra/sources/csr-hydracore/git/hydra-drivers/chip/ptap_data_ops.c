/*
 * Hydra driver -- packet taps (data ops).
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
#include <hydra/queue_pair.h>
#include <hydra/service.h>
#include <hydra/ptap.h>
#include <hydra/chip_driver.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_data_ops.tmh"
#endif

static enum ptap_status_code handle_data_up(struct hydra_ptap   *ptap,
					    struct hydra_q_pair *q_pair,
					    struct hydra_mbuf   *mbuf)
{
	struct hydra_mbuf     *dst;
	enum ptap_status_code status;
	size_t                len;
	os_int_status_t       istate;
	OS_UNUSED_PARAMETER(ptap);

	os_spinlock_lock_intsave(&q_pair->service->hif->lock, &istate);

	dst = hydra_q_dequeue(q_pair->from_ptap);
	if (dst == NULL) {
		status = PTAP_STATUS_NOT_READY;
		goto out;
	}

	len = min(dst->length, mbuf->length);
	memcpy(dst->data, mbuf->data, len);
	hydra_mbuf_put(dst, len);
	hydra_mbuf_free(mbuf);

	hydra_hif_complete(q_pair->service->hif, dst, HYDRA_MBUF_STATUS_OK);

	status = PTAP_STATUS_SUCCESS;

out:
	os_spinlock_unlock_intrestore(&q_pair->service->hif->lock, &istate);
	return status;
}

static enum ptap_status_code handle_data_down(struct hydra_ptap   *ptap,
					      struct hydra_q_pair *q_pair,
					      struct hydra_mbuf   *mbuf)
{
	OS_UNUSED_PARAMETER(ptap);
	mbuf->complete = hydra_mbuf_free;
	hydra_q_enqueue(q_pair->from_host, mbuf);

	return PTAP_STATUS_SUCCESS;
}

/**
 * Handle a PTAP_DATA_DOWN or PTAP_DATA_UP request.
 *
 * If data packet is enqueued onto the specified queue pair (if it is
 * attached and controlled).
 *
 * @param ptap  The packet tap.
 * @param type  PTAP_DATA_UP or PTAP_DATA_DOWN.
 * @param class The service class the packet is for.
 * @param sid   The SID for the queue to attach.
 * @param conid The CONID of the queue.
 * @param mbuf  The mbuf to enqueue.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_data_down_or_up(struct hydra_ptap *ptap, uint16_t type,
						 uint16_t class, uint16_t sid, uint16_t conid,
						 struct hydra_mbuf *mbuf)
{
	struct hydra_q_pair   *q_pair;
	enum ptap_status_code status;
	int no_sniff = HYDRA_CONFIG_KEY_GET(hydra_chip_read_configkey(HYDRA_DISABLE_SNIFF));

	if (sid == PTAP_SID_DEFAULT)
		q_pair = hydra_ptap_find_q_pair_by_class_conid(ptap, class, conid);
	else
		q_pair = hydra_ptap_find_q_pair_by_sid_conid(ptap, sid, conid);
	if (q_pair == NULL)
		return PTAP_STATUS_NOT_FOUND;

	os_mutex_lock(&q_pair->service->mutex);

	/* Data packets can only be sent to CONTROLLED queue pairs. */
	if (!no_sniff && q_pair->ptap_state != HYDRA_PTAP_Q_CONTROLLED) {
		os_mutex_unlock(&q_pair->service->mutex);
		return PTAP_STATUS_INVALID_STATE;
	}

	if (type == PTAP_DATA_UP)
		status = handle_data_up(ptap, q_pair, mbuf);
	else
		status = handle_data_down(ptap, q_pair, mbuf);

	os_mutex_unlock(&q_pair->service->mutex);

	return status;
}
