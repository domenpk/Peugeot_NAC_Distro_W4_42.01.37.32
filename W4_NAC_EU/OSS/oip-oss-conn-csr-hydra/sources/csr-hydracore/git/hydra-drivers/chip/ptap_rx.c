/*
 * Hydra driver -- packet taps (message reception).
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
#include <hydra/chip.h>

#include <oska/trace.h>
#include <hydra/uart_hif_common_def.h>
#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_rx.tmh"
#endif

static struct hydra_mbuf *hydra_ptap_alloc_response(uint16_t type, size_t len)
{
	struct hydra_mbuf *mbuf;

	type |= PTAP_RESPONSE;

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_err("ptap: no memory for response");
		return NULL;
	}

	mbuf->complete = hydra_mbuf_free;

	memset(mbuf->data, 0, len);

	mbuf->data[0] = (type >> 0) & 0xff;
	mbuf->data[1] = (type >> 8) & 0xff;

	return mbuf;
}

static void hydra_ptap_send_response(struct hydra_ptap *ptap, struct hydra_mbuf *rsp,
				     enum ptap_status_code status)
{
	rsp->data[2] = (status >> 0) & 0xff;
	rsp->data[3] = (status >> 8) & 0xff;

	ptap->send(ptap, rsp);
}

static bool handle_data(struct hydra_ptap *ptap,
			struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              type;
	uint16_t              class;
	uint16_t              sid;
	uint16_t              conid;
	enum ptap_status_code status;

	type  = (buf[1] << 8) | buf[0];
	class = (buf[3] << 8) | buf[2];
	sid   = (buf[5] << 8) | buf[4];
	conid = (buf[7] << 8) | buf[6];

	hydra_mbuf_pull(req, 8);

	status = hydra_ptap_data_down_or_up(ptap, type, class, sid, conid, req);

	/* Only send PTAP_DATA_UP or PTAP_DATA_DOWN responses if the
	 * request failed. */
	if (status != PTAP_STATUS_SUCCESS) {
		rsp = hydra_ptap_alloc_response(type, 4);
		if (rsp)
			hydra_ptap_send_response(ptap, rsp, status);
		return true;
	}
	return false;
}

static bool handle_query_hifs(struct hydra_ptap *ptap,
			      struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	enum ptap_status_code status;
	OS_UNUSED_PARAMETER(req);

	status = hydra_ptap_query_hifs(ptap, rsp);
	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_query_services(struct hydra_ptap *ptap,
				  struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	enum ptap_status_code status;
	OS_UNUSED_PARAMETER(req);

	status = hydra_ptap_query_services(ptap, rsp);
	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_add(struct hydra_ptap *ptap,
			       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              curator_sid;
	uint16_t              class;
	uint16_t              sid;
	size_t                ies_len;
	uint8_t               *ies;
	enum ptap_status_code status;

	curator_sid = (buf[3] << 8) | buf[2];
	class       = (buf[5] << 8) | buf[4];
	ies_len     = (buf[7] << 8) | buf[6];
	ies         = &buf[8];

	if (req->length < 8 + ies_len)
		status = PTAP_STATUS_INVALID_PARAM;
	else {
		status = hydra_ptap_service_add(ptap, curator_sid, class, ies, ies_len, &sid);
		if (status == PTAP_STATUS_SUCCESS) {
			rsp->data[4] = (sid >> 0) & 0xff;
			rsp->data[5] = (sid >> 8) & 0xff;
		}
	}

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_del(struct hydra_ptap *ptap,
			       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_del(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_map(struct hydra_ptap *ptap,
			       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_map(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_unmap(struct hydra_ptap *ptap,
				 struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_unmap(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_start(struct hydra_ptap *ptap,
				 struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t                              *buf = req->data;
	uint16_t                             sid;
	uint8_t                              buffer1[2];
	uint8_t                              buffer2[2];
	enum ptap_status_code                status;
	struct hydra_service_additional_info hif_add_info;

	sid = (buf[3] << 8) | buf[2];
	memset(&hif_add_info, 0, sizeof(struct hydra_service_additional_info));
	/* If this is UART we will have baud rate stored in hif_info_buf */
	status = hydra_ptap_service_start(ptap, sid, &hif_add_info);
	/* Send hif_info_buf to Btcli. It is waiting for baudrate */
	if (rsp->length >= 11) {
		memcpy(buffer1, &hif_add_info.hwconfig, 2);
		memcpy(buffer2, &hif_add_info.swconfig, 2);
		rsp->data[4] = hif_add_info.type & 0xff;
		rsp->data[5] = (hif_add_info.type >> 8) & 0xff;
		rsp->data[6] = (hif_add_info.baud) & 0xff;
		rsp->data[7] = (hif_add_info.baud >> 8) & 0xff;
		rsp->data[8]  = (hif_add_info.baud >> 16) & 0xff;
		rsp->data[9]  = (hif_add_info.baud >> 24) & 0xff;
		rsp->data[10] = (buffer1[0]) & 0xff;
		rsp->data[11] = (buffer1[1]) & 0xff;
		rsp->data[12] = (buffer2[0]) & 0xff;
		rsp->data[13] = (buffer2[1]) & 0xff;
	}

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_stop(struct hydra_ptap *ptap,
				struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_stop(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_service_available(struct hydra_ptap *ptap,
				     struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_available(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}
static bool handle_service_unavailable(struct hydra_ptap *ptap,
				       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	enum ptap_status_code status;

	sid = (buf[3] << 8) | buf[2];

	status = hydra_ptap_service_unavailable(ptap, sid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_queue_pair_attach(struct hydra_ptap *ptap,
				     struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	uint16_t              conid;
	uint16_t              to_host_count;
	uint32_t              to_host_size;
	enum ptap_status_code status;

	sid   = (buf[3] << 8) | buf[2];
	conid = (buf[5] << 8) | buf[4];
	to_host_count = (buf[7] << 8) | buf[6];
	to_host_size  = (buf[11] << 24) | (buf[10] << 16) | (buf[9] << 8) | buf[8];

	status = hydra_ptap_queue_pair_attach(ptap, sid, conid, to_host_count, to_host_size);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

static bool handle_queue_pair_detach(struct hydra_ptap *ptap,
				     struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              sid;
	uint16_t              conid;
	enum ptap_status_code status;

	sid   = (buf[3] << 8) | buf[2];
	conid = (buf[5] << 8) | buf[4];

	status = hydra_ptap_queue_pair_detach(ptap, sid, conid);

	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

void hydra_ptap_isp_client_rpc(struct hydra_ptap *ptap,
			       uint8_t rpc_id,
			       uint8_t *buf, size_t len);

static bool handle_isp_client_rpc(struct hydra_ptap *ptap,
				  struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t *buf = req->data;
	OS_UNUSED_PARAMETER(rsp);

	hydra_ptap_isp_client_rpc(ptap, buf[2], &buf[3], req->length - 3);

	return true;
}

static bool handle_ptest_start(struct hydra_ptap *ptap,
			       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
    uint8_t*                             buf = req->data;
	struct hydra_service*                curator = NULL;
	enum ptap_status_code                status;
	struct hydra_service*                wlan = NULL;
	struct hydra_service_additional_info hif_add_info;
	struct hydra_chip*                   chip = NULL;
	struct hydra_ptest_info*             ptest_info;

	if (req->length < 4){
		status = PTAP_STATUS_INVALID_PARAM;
		goto out;
	}
	ptest_info = (struct hydra_ptest_info*)&buf[2];
	curator = hydra_service_get_by_sid(ptest_info->curator_id);
	if (curator == NULL) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}
	/*Check if WLAN service exists.*/
	wlan = hydra_service_find_by_class(curator,HYDRA_SERVICE_CLASS_WLAN);
	if((wlan == NULL)||(wlan->state != CHIP_DRIVER_SERVICE_INACTIVE)) {
		status = PTAP_STATUS_NOT_FOUND;
		goto out;
	}
	chip = wlan->chip;
	chip->is_ptest = true;
	/*We are checking if ptest has already started here*/

	/*Ideally we slould be able to know if service is started from wlan->state.
	  But as we are changing the service state to avoid sending service_stop(see below),
	  we need a new flag here. This can be removed once ptest firmware starts talking
	  hydra protocol(CCP)
	 */
	if(chip->ptest_running){
		status = PTAP_STATUS_INVALID_STATE;
		goto out;
	}
	status = hydra_ptap_service_unavailable(ptap, wlan->sid);
	if(status != PTAP_STATUS_SUCCESS){
		goto out;
	}
	os_trace_warn("Ptest info  cur id = %x file len = %d file name %s",ptest_info->curator_id,ptest_info->file_len,ptest_info->file_name);
	memcpy(chip->ptest_filename,ptest_info->file_name,ptest_info->file_len);
	memset(&hif_add_info, 0, sizeof(struct hydra_service_additional_info));
	/* If this is UART we will have baud rate stored in hif_info_buf */
	status = hydra_ptap_service_start(ptap, wlan->sid, &hif_add_info);
	os_trace_warn("Ptest status is %x",status);
	/*make service state as inactive as we dont want sending service_stop to ptest when exiting*/
	if(wlan->state ==CHIP_DRIVER_SERVICE_STARTED)
		wlan->state = CHIP_DRIVER_SERVICE_INACTIVE;
	if(chip->ptest_err == true){
		chip->ptest_err = false;
		/*service_start would have marked success even if ptest.xbv is not found.
		  So handling this error*/
		if(status == PTAP_STATUS_SUCCESS)
			status = PTAP_STATUS_NOT_FOUND;
	}
	else{
		chip->ptest_running = true;
	}
out:
	os_trace_warn("Ptest before sending response status is %x",status);
	hydra_ptap_send_response(ptap, rsp, status);
	return true;

}

static bool handle_get_efuse_hash(struct hydra_ptap *ptap,
			       struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t               *buf = req->data;
	uint16_t              curator_sid;
	struct hydra_service  *curator = NULL;
	uint16_t		efuse_hash;
	enum ptap_status_code status;

	curator_sid = (buf[3] << 8) | buf[2];

	if (req->length < 4)
		status = PTAP_STATUS_INVALID_PARAM;
	else {
		curator = hydra_service_get_by_sid(curator_sid);

		if (curator == NULL) {
			status = PTAP_STATUS_NOT_FOUND;
			goto out;
		}

		/* check if the service is really the curator */
		if (curator->curator != NULL) {
			status = PTAP_STATUS_NOT_FOUND;
			goto out;
		}

		efuse_hash = curator->chip->efuse_hash;

		/* Check if the efuse hash was updated */
		if (efuse_hash != INVALID_EFUSE_HASH) {
			rsp->data[4] = (efuse_hash >> 0) & 0xff;
			rsp->data[5] = (efuse_hash >> 8) & 0xff;
			status = PTAP_STATUS_SUCCESS;
		} else
			status = PTAP_STATUS_INVALID_STATE;

	}
out:
	hydra_ptap_send_response(ptap, rsp, status);
	return true;
}

void hydra_ptap_service_driver_api_rpc(struct hydra_ptap *ptap,
				       uint8_t rpc_id,
				       uint8_t *buf, size_t len);

static bool handle_service_driver_api_rpc(struct hydra_ptap *ptap,
					  struct hydra_mbuf *req, struct hydra_mbuf *rsp)
{
	uint8_t *buf = req->data;
	OS_UNUSED_PARAMETER(rsp);

	hydra_ptap_service_driver_api_rpc(ptap, buf[2], &buf[3], req->length - 3);

	return true;
}

struct ptap_request_handler {
	uint16_t type;
	size_t   req_min_len;
	size_t   rsp_max_len;
	bool     (*handler)(struct hydra_ptap *ptap, struct hydra_mbuf *req, struct hydra_mbuf *rsp);
};

static struct ptap_request_handler ptap_request_handlers[] = {
#ifndef HYDRA_FOR_SYNERGY
	/* Keep in numerical order by type. */
	{ PTAP_DATA_DOWN,              8,  0,   handle_data },
	{ PTAP_DATA_UP,                8,  0,   handle_data },
	{ PTAP_QUERY_HIFS,             0,  512, handle_query_hifs, },
	{ PTAP_QUERY_SERVICES,         0,  512, handle_query_services, },
	{ PTAP_SERVICE_ADD,            6,  6,   handle_service_add, },
	{ PTAP_SERVICE_DEL,            2,  4,   handle_service_del, },
	{ PTAP_SERVICE_MAP,            2,  4,   handle_service_map, },
	{ PTAP_SERVICE_UNMAP,          2,  4,   handle_service_unmap, },
	{ PTAP_SERVICE_START,          2,  14,  handle_service_start },
	{ PTAP_SERVICE_STOP,           2,  4,   handle_service_stop },
	{ PTAP_SERVICE_AVAILABLE,      2,  4,   handle_service_available, },
	{ PTAP_SERVICE_UNAVAILABLE,    2,  4,   handle_service_unavailable, },
	{ PTAP_QUEUE_PAIR_ATTACH,      12, 4,   handle_queue_pair_attach, },
	{ PTAP_QUEUE_PAIR_DETACH,      6,  4,   handle_queue_pair_detach, },
	{ PTAP_ISP_CLIENT_RPC,         3,  0,   handle_isp_client_rpc, },
	{ PTAP_GET_EFUSE_HASH,         2,  6,   handle_get_efuse_hash, },
	{ PTAP_PTEST_START,            2,  512, handle_ptest_start, },
#endif
	{ PTAP_SERVICE_DRIVER_API_RPC, 3,  0,   handle_service_driver_api_rpc, },
};
#define NUM_HANDLERS (sizeof(ptap_request_handlers) / sizeof(ptap_request_handlers[0]))

static struct ptap_request_handler *ptap_lookup_request(uint16_t type)
{
	unsigned int i;

	for (i = 0; i < NUM_HANDLERS; i++)
		if (type == ptap_request_handlers[i].type)
			return &ptap_request_handlers[i];
	return NULL;
}

/**
 * Process a message received from a packet tap interface.
 *
 * The received message will be (eventually) freed.
 *
 * @param ptap The packet tap that received the message,
 * @param req  The received message.
 */
void hydra_ptap_received(struct hydra_ptap *ptap, struct hydra_mbuf *req)
{
	uint16_t                    type;
	struct ptap_request_handler *handler;
	struct hydra_mbuf           *rsp = NULL;
	bool                        done = true;

	type = (req->data[1] << 8) | req->data[0];

	handler = ptap_lookup_request(type);
	if (handler == NULL) {
		os_trace_err("ptap: unsupported request 0x%04x", type);
		goto out;
	}
	if (req->length < handler->req_min_len) {
		os_trace_err("ptap: request %d is too short (0x%" PR_SIZET "x" " < 0x%" PR_SIZET "x" ")",
			     type, req->length, handler->req_min_len);
		goto out;
	}

	if (handler->rsp_max_len) {
		rsp = hydra_ptap_alloc_response(type, handler->rsp_max_len);
		if (rsp == NULL)
			goto out;
	}

	done = handler->handler(ptap, req, rsp);

out:
	if (done)
		hydra_mbuf_free(req);
}
