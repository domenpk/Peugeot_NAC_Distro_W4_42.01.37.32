/*
 * Hydra driver -- Hydra SDIO Protocol (HSP) function driver (packet I/O).
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#include <sdioemb/sdio.h>
#include <csr_sdio.h>

#include <hydra/sdio_hsp.h>
#include <hydra/sdio.h>
#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>

#include <oska/trace.h>

#include "card_event_log.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "hsp_io.tmh"
#endif

static int write_control_command(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				 size_t len)
{
	int       retry;
	CsrResult result;

	card_event_log(CARD_EVENT_IO_BUF, func->function->sdioId.sdioFunction,
		HYDRA_Q_FROM_HOST, func->hsp.control_handle, len, card->hsp.control_buf, len, card->hsp.control_buf);

	for (retry = 0; retry <= HYDRA_SDIO_MAX_REQUEST_RETRIES; retry++) {
		result = CsrSdioWrite(func->function, func->hsp.control_handle,
				      card->hsp.control_buf, len);
		if (result == CSR_RESULT_SUCCESS)
			break;
	}
	if (result != CSR_RESULT_SUCCESS)
		os_trace_err("hsp: F%d: control command %d error (%d)",
			     func->function->sdioId.sdioFunction,
			     card->hsp.control_cmd->type, result);

	return 0;
}

int hydra_sdio_hsp_control_command_std(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				       uint8_t type, uint16_t data)
{
	card->hsp.control_cmd->type    = type;
	card->hsp.control_cmd->seq_num = func->hsp.control_seq_num++;
	card->hsp.control_cmd->param0  = data;

	return write_control_command(card, func, 4);
}

int hydra_sdio_hsp_control_command_ext(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				       uint8_t type, uint16_t data0, uint32_t data1)
{
	card->hsp.control_cmd->type    = type;
	card->hsp.control_cmd->seq_num = func->hsp.control_seq_num++;
	card->hsp.control_cmd->param0  = data0;
	card->hsp.control_cmd->param1  = data1;

	return write_control_command(card, func, 8);
}

static void request_rewind(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req)
{
	card_event_log(CARD_EVENT_REWIND, req->address);
	hydra_sdio_hsp_control_command_ext(card, req->func, HYDRA_SDIO_HSP_CONTROL_REWIND,
					   req->address & MMU_HANDLE_MASK,
					   req->func->hsp.buffer_offset[req->address]);
	os_timer_set(&card->request_timer, HYDRA_SDIO_HSP_REWIND_TIMEOUT_MS);
}

int hydra_sdio_hsp_read_request(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req)
{
	struct hydra_sdio_func *func = req->func;
	struct hydra_mbuf      *mbuf = req->mbuf;
	size_t                 packet_len = req->length;
	size_t                 discard = 0;
	CsrResult              result;

	/* Truncate the packet to the length of the mbuf. */
	if (mbuf->length < packet_len) {
		os_trace_err("hsp: F%d: not enough space in mbuf (0x%" PR_SIZET "x" " < 0x%" PR_SIZET "x" ")",
			     func->function->sdioId.sdioFunction, mbuf->length, packet_len);
		discard = packet_len - mbuf->length;
		packet_len = mbuf->length;
	}

	/* Read the packet. */
	result = CsrSdioRead(func->function, req->address, mbuf->data, packet_len);
	if (result != CSR_RESULT_SUCCESS)
		goto error;

	card_event_log(CARD_EVENT_IO_BUF, func->function->sdioId.sdioFunction,
		HYDRA_Q_TO_HOST, req->address, packet_len, mbuf->data, packet_len, mbuf->data);

	/* If the packet was truncated and all of the packet hasn't been
	 * read yet, read the rest of the packet into the scratch buffer
	 * and discard the extra data. */
	while (discard) {
		size_t len = HYDRA_MIN(discard, (size_t)HYDRA_SDIO_SCRATCH_BUF_SIZE);

		result = CsrSdioRead(func->function, req->address, func->scratch_buf, len);
		if (result != CSR_RESULT_SUCCESS)
			goto error;

		card_event_log(CARD_EVENT_IO_BUF, func->function->sdioId.sdioFunction,
			HYDRA_Q_TO_HOST, req->address, len, func->scratch_buf, len, func->scratch_buf);

		discard -= len;
	}

	/* Successfully read a packet, advance the buffer offset. */
	func->hsp.buffer_offset[req->address] += req->length;

	hydra_mbuf_put(mbuf, packet_len);
	hydra_sdio_request_complete(card, req, 0);

	/* Workaround for jMicron host controller cards stopping the SD
	 * clock after a cmd53 read. That can prevent some chips from
	 * being able to raise the host interrupt line: http://ukbugdb/B-125598
	 * If no other requests are pending a dummy read of a function 0
	 * register is done which is enough to get the clocks running again.
	 */
	if (!hydra_sdio_request_pending(card)) {
		CsrUint8 result;
		CsrSdioF0Read8(func->function, 3, &result);
	}
	return 0;

error:
	os_trace_err("hsp: F%d: to-host read failed %d bytes from %d (%d)",
		     func->function->sdioId.sdioFunction,
		     req->length, req->address, result);
	if (result == CSR_SDIO_RESULT_NO_DEVICE) {
		os_trace_err("result = CSR_SDIO_RESULT_NO_DEVICE(%d)", result);
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
		return -ENODEV;
	}
	request_rewind(card, req);
	return 0;
}

int hydra_sdio_hsp_write_request(struct hydra_sdio_card *card, struct hydra_sdio_io_request *req)
{
	struct hydra_mbuf *mbuf;
	CsrResult         result;
	CsrUint8          io_ready;

	mbuf = req->mbuf;

	/* A zero-payload HOSTMSG+ISP indicates a reset request from an upper layer,
	 * and triggers a reset instead of being written to the chip
	 */
	if (req->func->function->sdioId.sdioFunction == 1 &&
		mbuf->length == (HYDRA_HOSTMSG_HEADER_LEN + HYDRA_ISP_HEADER_LEN) &&
		mbuf->data[0] == ((HYDRA_HOSTMSG_HEADER >> 0) & 0xff) &&
		mbuf->data[1] == ((HYDRA_HOSTMSG_HEADER >> 8) & 0xff)) {

		/* Return an I/O failure, causing a reset */
		os_trace_info("hydra: hsp reset request");
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_OK);
		return -EINVAL;
	} else if (req->func->function->sdioId.sdioFunction == 1 &&
		mbuf->length == (HYDRA_HOSTMSG_HEADER_LEN + HYDRA_ISP_HEADER_LEN) &&
		mbuf->data[0] == ((HYDRA_HOSTMSG_CTRL >> 0) & 0xff) &&
		mbuf->data[1] == ((HYDRA_HOSTMSG_CTRL >> 8) & 0xff)) {

		/* Similarly, a zero-payload HOSTMSG+ISP with the HYDRA_HOSTMSG_CTRL header
		 * requests to raise the SDIO clock to maximum
		 */
		os_trace_info("hydra: hsp sdio max clock request");
		hydra_sdio_set_bus_freq(card, HYDRA_SDIO_CLOCK_NORMAL_MAX_HZ);
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_OK);

		/* If we've completed chip reset, clean up */
		if (card->resetting) {
			os_thread_stop(&card->reset_thread, NULL);
			card->resetting = false;
		}
		return 0;
	}

	card_event_log(CARD_EVENT_IO_BUF, req->func->function->sdioId.sdioFunction,
		HYDRA_Q_FROM_HOST, req->address, mbuf->length, mbuf->data, mbuf->length, mbuf->data);

	result = CsrSdioWrite(req->func->function, req->address,
			      mbuf->data, mbuf->length);
	if (result != CSR_RESULT_SUCCESS) {
		result = CsrSdioF0Read8(card->func[1]->function, SDIO_CCCR_IO_READY, &io_ready);
		if (result == 0 && io_ready == 0) {
			hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
			os_trace_info("hydra: watchdog reset in HSP detected");
			return -EIO;
		}

		os_trace_err("hsp: F%d: from-host write failed %d bytes from %d (%d)",
			     req->func->function->sdioId.sdioFunction,
			     req->length, req->address, result);
		if (result == CSR_SDIO_RESULT_NO_DEVICE) {
			os_trace_err("CsrSdioF0Read8 returned with result = CSR_SDIO_RESULT_NO_DEVICE(%d)", result);
			hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
			return -ENODEV;
		}
		request_rewind(card, req);
		return -EAGAIN;	/* Try a rewind */
	}

	/* Successfully written a packet, advance the buffer offset. */
	req->func->hsp.buffer_offset[req->address] += mbuf->length;

	/* If the write was a whole number of blocks. Need to mark the end
	 * of the packet with a control command. */
	if (mbuf->length % req->func->function->blockSize == 0)
		hydra_sdio_hsp_control_command_std(card, req->func, HYDRA_SDIO_HSP_CONTROL_END_PKT, 0);

	hydra_sdio_request_complete(card, req, 0);
	return 0;
}
