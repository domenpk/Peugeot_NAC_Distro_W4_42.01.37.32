/*
 * Hydra driver -- packet taps (query ops).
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
#include <hydra/service.h>
#include <hydra/ptap.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_query_ops.tmh"
#endif

struct query_state {
	struct hydra_mbuf     *rsp;
	size_t                len;
	enum ptap_status_code status;
};

static int hydra_ptap_expand_response(struct hydra_mbuf *mbuf)
{
	size_t len, new_len;
	int    ret;

	len = mbuf->length;
	new_len = 2 * len;

	ret = hydra_mbuf_realloc(mbuf, new_len);
	if (ret < 0)
		return ret;
	memset(mbuf->data + len, 0, new_len - len);

	return 0;
}

static void append_to_query_hifs_rsp(struct os_list_node *node, void *arg)
{
	struct hydra_hif   *hif = (struct hydra_hif *)node;
	struct query_state *state = arg;
	uint8_t            *buf;
	int                ret;

	if (state->status != PTAP_STATUS_SUCCESS)
		return;

	/* Allocate a larger mbuf if there isn't enough space for another entry. */
	if (state->len + PTAP_HIF_INFO_LEN > state->rsp->length) {
		ret = hydra_ptap_expand_response(state->rsp);
		if (ret < 0) {
			state->status = PTAP_STATUS_NO_MEMORY;
			return;
		}
	}

	buf = state->rsp->data + state->len;

	*buf++ = (hif->id >> 0) & 0xff;
	*buf++ = (hif->id >> 8) & 0xff;
	*buf++ = (hif->type >> 0) & 0xff;
	*buf++ = (hif->type >> 8) & 0xff;

	state->len += PTAP_HIF_INFO_LEN;
}

/**
 * Handle a PTAP_QUERY_HIFS request.
 *
 * This fills the response packet with information on the all the host
 * interfaces in the system.
 *
 * If the size of the response mbuf if insufficient the mbuf's buffer
 * is reallocated with hydra_mbuf_alloc().
 *
 * @param ptap The packet tap.
 * @param rsp  The mbuf for the response.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_query_hifs(struct hydra_ptap *ptap, struct hydra_mbuf *rsp)
{
	struct query_state state;
	OS_UNUSED_PARAMETER(ptap);

	state.rsp = rsp;
	state.len = 4;
	state.status = PTAP_STATUS_SUCCESS;

	hydra_hif_for_each(append_to_query_hifs_rsp, &state);

	hydra_mbuf_put(rsp, state.len);

	return state.status;
}

static void append_to_query_services_rsp(struct os_list_node *node, void *arg)
{
	struct hydra_service *service = (struct hydra_service *)node;
	struct query_state   *state = arg;
	uint8_t              *buf;
	int                  ret;

	if (state->status != PTAP_STATUS_SUCCESS)
		return;

	/* Allocate a larger mbuf if there isn't enough space for another entry. */
	if (state->len + PTAP_SERVICE_INFO_LEN > state->rsp->length) {
		ret = hydra_ptap_expand_response(state->rsp);
		if (ret < 0) {
			state->status = PTAP_STATUS_NO_MEMORY;
			return;
		}
	}

	buf = state->rsp->data + state->len;

	buf[0] = (service->sid >> 0) & 0xff;
	buf[1] = (service->sid >> 8) & 0xff;
	if (service->curator) {
		buf[2] = (service->curator->sid >> 0) & 0xff;
		buf[3] = (service->curator->sid >> 8) & 0xff;
	}
	buf[4] = (service->class >> 0) & 0xff;
	buf[5] = (service->class >> 8) & 0xff;

	os_mutex_lock(&service->mutex);
	buf[6] = (service->state & 0x7f) | (service->available ? 0x80 : 0x00);
	buf[7] = 0;
	if (service->hif) {
		buf[8] = (service->hif->id >> 0) & 0xff;
		buf[9] = (service->hif->id >> 8) & 0xff;
	}
	os_mutex_unlock(&service->mutex);

	state->len += PTAP_SERVICE_INFO_LEN;
}

/**
 * Handle a PTAP_QUERY_SERVICES request.
 *
 * This fills the response packet with information on the all the
 * services in the system.
 *
 * If the size of the response mbuf if insufficient the mbuf's buffer
 * is reallocated with hydra_mbuf_alloc().
 *
 * @param ptap The packet tap.
 * @param rsp  The mbuf for the response.
 *
 * @return A ptap status code for the response.
 */
enum ptap_status_code hydra_ptap_query_services(struct hydra_ptap *ptap, struct hydra_mbuf *rsp)
{
	struct query_state state;
	OS_UNUSED_PARAMETER(ptap);

	state.rsp = rsp;
	state.len = 4;
	state.status = PTAP_STATUS_SUCCESS;

	hydra_service_for_each(append_to_query_services_rsp, &state);

	hydra_mbuf_put(rsp, state.len);

	return state.status;
}
