/*
 * Hydra driver -- packet taps (queue pair ops).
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

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_q_pair_ops.tmh"
#endif

/**
 * Handle a PTAP_QUEUE_PAIR_ATTACH request.
 *
 * If the queue does not exist it is created and mapped.  The queue is
 * then attached to the packet tap.
 *
 * If \e to_host_count is greater than zero then the queue pair is
 * CONTROLLED, otherwise it is SNIFFED.  to_host_count * to_host_size
 * must be less than #HYDRA_PTAP_TO_HOST_MAX_MEMORY.
 *
 * @param ptap          The packet tap.
 * @param sid           The SID for the queue to attach.
 * @param conid         The CONID of the queue.
 * @param to_host_count Number of to host mbufs to allocate for a
 *                      CONTROLLED queue pair.
 * @param to_host_size  Size of the to-host mbufs.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_queue_pair_attach(struct hydra_ptap *ptap,
						   uint16_t sid, uint16_t conid,
						   uint16_t to_host_count, size_t to_host_size)
{
	struct hydra_service  *service = NULL;
	struct hydra_q_pair   *q_pair = NULL;
	enum ptap_status_code status;
	int                   ret;

	/* Limit the amount of memory a CONTROLLED queue pair uses in
	 * to-host mbufs. */
	if (to_host_count * to_host_size > HYDRA_PTAP_TO_HOST_MAX_MEMORY) {
		status = PTAP_STATUS_INVALID_PARAM;
		goto err;
	}

	service = hydra_service_get_by_sid(sid);
	if (service == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto err;
	}

	os_mutex_lock(&service->mutex);

	if (service->state != CHIP_DRIVER_SERVICE_MAPPED) {
		status = PTAP_STATUS_INVALID_STATE;
		goto err_unlock;
	}

	ret = hydra_service_get_or_create_q_pair(service, conid, false, &q_pair);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto err_unlock;
	}

	ret = hydra_ptap_attach(ptap, q_pair);
	if (ret < 0) {
		status = hydra_ptap_err_to_status(ret);
		goto err_unlock;
	}

	if (to_host_count > 0) {
		ret = hydra_ptap_set_controlled(ptap, q_pair, to_host_count, to_host_size);
		if (ret < 0) {
			status = hydra_ptap_err_to_status(ret);
			goto err_unlock;
		}
	}
	/* If q_pair->ptap_node is null, it means q_pair got created now and
	   its not added in list. So add it*/
	if (q_pair->ptap_node.next == NULL)
	     hydra_ptap_add_q_pair(ptap, q_pair);

	os_mutex_unlock(&service->mutex);

	hydra_service_unref(service);
	return PTAP_STATUS_SUCCESS;

err_unlock:
	if (q_pair) {
		hydra_ptap_detach(ptap, q_pair);
		if (!q_pair->used)
			hydra_hif_unmap_q_pair(service->hif, q_pair);
		hydra_q_pair_unref(q_pair);
	}
	os_mutex_unlock(&service->mutex);
err:
	hydra_service_unref(service);
	return status;
}

/**
 * Handle a PTAP_QUEUE_PAIR_DETACH request.
 *
 * If the queue was attached to this packet tap, it is detached.  If
 * the queue was created by an ATTACH request it is also unmapped.
 *
 * @param ptap  The packet tap.
 * @param sid   The SID for the queue to attach.
 * @param conid The CONID of the queue.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_queue_pair_detach(struct hydra_ptap *ptap,
						   uint16_t sid, uint16_t conid)
{
	struct hydra_q_pair   *q_pair;
	enum ptap_status_code status;

	q_pair = hydra_ptap_find_q_pair_by_sid_conid(ptap, sid, conid);
	if (q_pair == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto err;
	}

	hydra_ptap_detach_and_del(ptap, q_pair);

	return PTAP_STATUS_SUCCESS;

err:
	return status;
}
