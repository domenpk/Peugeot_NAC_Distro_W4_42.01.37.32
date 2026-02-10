/*
 * Hydra drivers -- SDIO HIF driver (Bluetooth Type-A function).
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
#include <oska/types.h>
#include <hydra/sdio.h>
#include <hydra/service.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "bta.tmh"
#endif

#include "card_event_log.h"

#define HYDRA_SDIO_BTA_MAX_WRITE_RETRIES 3

static uint8_t conid_to_packet_type(uint16_t conid)
{
	switch (conid) {
	case CONID_BLUETOOTH_HCI_CMD_EVT:
		return HYDRA_SDIO_BTA_PKT_TYPE_CMD;
	case CONID_BLUETOOTH_HCI_ACL:
		return HYDRA_SDIO_BTA_PKT_TYPE_ACL;
	case CONID_BLUETOOTH_HCI_SCO:
		return HYDRA_SDIO_BTA_PKT_TYPE_SCO;
	case CONID_BLUETOOTH_HCI_VENDOR:
	default:
		return HYDRA_SDIO_BTA_PKT_TYPE_VENDOR;
	}
}

/**
 * Find the correct hard queue for a received packet.
 *
 * For ACL and SCO packets, the connection specific queue (if any) is
 * preferred.
 *
 * @param func   The SDIO function.
 * @param header The first few bytes of the packet (including the
 *               Type-A header and any ACL or SCO headers.
 */
static struct hydra_sdio_q *find_to_host_queue_by_header(struct hydra_sdio_func *func,
							 uint8_t *header, size_t *length)
{
	struct hydra_sdio_q *found = NULL;
	struct os_list_node *node;
	uint16_t            conid;
	uint16_t            alt_conid;
	uint8_t             type;
	uint32_t            i;
	bool                bcsp_channel = false;

	type = hydra_sdio_bta_packet_type(header);
	switch (type) {
	case HYDRA_SDIO_BTA_PKT_TYPE_CMD:
	case HYDRA_SDIO_BTA_PKT_TYPE_EVT:
		conid = alt_conid = CONID_BLUETOOTH_HCI_CMD_EVT;
		break;
	case HYDRA_SDIO_BTA_PKT_TYPE_ACL:
		conid = CONID_BLUETOOTH_HCI_ACL;
		alt_conid = CONID_BLUETOOTH_HCI_ALT | conid | ((header[5] << 8) & 0x0c) | header[4];
		break;
	case HYDRA_SDIO_BTA_PKT_TYPE_SCO:
		conid = CONID_BLUETOOTH_HCI_SCO;
		alt_conid = CONID_BLUETOOTH_HCI_ALT | conid | ((header[5] << 8) & 0x0c) | header[4];
		break;
	case HYDRA_SDIO_BTA_PKT_TYPE_VENDOR:
		switch (header[4]) {
		case HYDRA_SDIO_BTA_PKT_TYPE_BCCMD:
			/* This is a BCCMD packet. Remove the channel info "0x2" and alter the length*/
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_BCCMD;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_HQ:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_HQ;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_DM:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_DM;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_L2CAP:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_L2CAP;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_RFCOMM:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_RFCOMM;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_SDP:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_SDP;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_DFU:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_DFU;
			break;
		case HYDRA_SDIO_BTA_PKT_TYPE_VM:
			bcsp_channel = true;
			conid = alt_conid = CONID_BLUETOOTH_HCI_VM;
			break;
		default:
			bcsp_channel = false;
			conid = alt_conid = CONID_BLUETOOTH_HCI_VENDOR;
			break;
		}
		if (bcsp_channel) {
			for (i = 0; i < (*length); i++)
				header[i + 4] = header[i + 5];
			*length = *length - 1;
		}
		break;
	default:
		os_trace_err("bta: F%d: unknown packet type %02x", func->function->sdioId.sdioFunction,
			     type);
		return NULL;
	}

	for (node = os_list_head(&func->hard_qs); node != os_list_end(&func->hard_qs);
	     node = node->next) {
		struct hydra_sdio_q *hard_q = (struct hydra_sdio_q *)node;

		if (hard_q->q->direction == HYDRA_Q_TO_HOST) {
			if (hard_q->q->conid == alt_conid) {
				found = hard_q;
				break;
			}
			if (hard_q->q->conid == conid)
				found = hard_q;
		}
	}

	return found;
}

/**
 * Round an SDIO read or write length to an efficient value.
 *
 * If length greater than the block size, this rounds the length up to
 * a whole number of blocks (thus avoiding an additional byte mode
 * read or write).
 *
 * If the length is less than the block size, this rounds the length
 * to a whole number of words as some SDIO controlled cannot
 * efficiently DMA buffers that aren't a whole number of words.
 *
 * @param func The SDIO function.
 * @param len  Length to be rounded up.
 *
 * @return The rounded up length.
 */
static size_t round_up_length(struct hydra_sdio_func *func, size_t len)
{
	size_t block_size = 4;

	if (len > func->function->blockSize)
		block_size = func->function->blockSize;
	return ((len + (block_size - 1)) / block_size) * block_size;
}

/**
 * Copy the header out of the scratch buffer into an mbuf.
 *
 * @param func   The SDIO function.
 * @param mbuf   The destination mbuf.
 * @param length Length of the whole packet.
 */
static void copy_packet_header_into_mbuf(struct hydra_sdio_func *func, struct hydra_mbuf *mbuf,
					 size_t length)
{
	hydra_mbuf_push(mbuf, HYDRA_SDIO_BTA_HEADER_LEN);

	length = HYDRA_MIN(length, mbuf->length);
	length = HYDRA_MIN(length, (size_t)HYDRA_SDIO_BTA_MIN_READ);

	memcpy(mbuf->data, func->bta.header, length);
}

static enum hydra_mbuf_status read_packet(struct hydra_sdio_func *func,
					  struct hydra_mbuf *mbuf, size_t packet_len)
{
	size_t    discard = 0;
	CsrResult result;

	copy_packet_header_into_mbuf(func, mbuf, packet_len);

	/* Truncate the packet to the length of the mbuf. */
	if (mbuf->length < packet_len) {
		os_trace_err("bta: F%d: not enough space in mbuf (0x%" PR_SIZET "x" " < 0x%" PR_SIZET "x" ")",
			     func->function->sdioId.sdioFunction, mbuf->length, packet_len);
		if (packet_len > HYDRA_SDIO_BTA_MIN_READ)
			discard = packet_len - HYDRA_MAX(mbuf->length, (size_t)HYDRA_SDIO_BTA_MIN_READ);
		packet_len = mbuf->length;
	}

	/* Read the rest of the packet (if any). */
	if (packet_len > HYDRA_SDIO_BTA_MIN_READ) {
		result = CsrSdioRead(func->function, HYDRA_SDIO_BTA_RD,
				     mbuf->data + HYDRA_SDIO_BTA_MIN_READ,
				     round_up_length(func, packet_len - HYDRA_SDIO_BTA_MIN_READ));
		if (result != CSR_RESULT_SUCCESS)
			goto error;
	}

	/* If the packet was truncated and all of the packet hasn't been
	 * read yet, read the rest of the packet into the scratch buffer
	 * and discard the extra data. */
	while (discard) {
		size_t len = HYDRA_MIN(discard, (size_t)HYDRA_SDIO_SCRATCH_BUF_SIZE);

		result = CsrSdioRead(func->function, HYDRA_SDIO_BTA_RD, func->scratch_buf, len);
		if (result != CSR_RESULT_SUCCESS)
			goto error;
		discard -= len;
	}

	/* Successfully read the whole packet, acknowledge the read if
	 * required. */
	if (func->bta.ack_reads)
		CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_RX_PKT_CTRL, 0x00);

	/* Discard any padding and the Type-A header. */
	hydra_mbuf_put(mbuf, packet_len);
	hydra_mbuf_pull(mbuf, HYDRA_SDIO_BTA_HEADER_LEN);
	return HYDRA_MBUF_STATUS_OK;

error:
	/* If error, set retry bit and wait for next interrupt. */
	CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_RX_PKT_CTRL, PC_RRT);
	return HYDRA_MBUF_STATUS_FAILED;
}

static void copy_and_free_mbuf(struct hydra_sdio_func *func,
			       struct hydra_mbuf *dst, struct hydra_mbuf *src)
{
	size_t to_copy;

	if (dst->length < src->length) {
		os_trace_err("bta: F%d: not enough space in mbuf (0x%" PR_SIZET "x" " < 0x%" PR_SIZET "x" ")",
			     func->function->sdioId.sdioFunction, dst->length, src->length);
		to_copy = dst->length;
	} else
		to_copy = src->length;

	memcpy(dst->data, src->data, to_copy);
	hydra_mbuf_put(dst, to_copy);
	hydra_mbuf_free(src);
}

static int hydra_sdio_bta_pending_read_request(struct hydra_sdio_card       *card,
					       struct hydra_sdio_io_request *req)
{
	struct hydra_sdio_func *func = req->func;

	/* Reenable interrupts to unthrottle packet reads. */
	CsrSdioInterruptEnable(func->function);

	hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_OK);
	return 0;
}

static int do_read_request(struct hydra_sdio_func *func, size_t length)
{
	struct hydra_sdio_card       *card = func->card;
	struct hydra_sdio_q          *hard_q;
	struct hydra_sdio_io_request *req;
	struct hydra_mbuf            *mbuf, *dst;
	enum hydra_mbuf_status       status;
	bool                         throttle = false;
	os_int_status_t              istate;

	hard_q = find_to_host_queue_by_header(func, func->bta.header, &length);
	if (hard_q == NULL) {
		os_trace_err("bta: F%d: no queue found", func->function->sdioId.sdioFunction);
		return -EINVAL;
	}

	/*
	 * The hardware does not support interleaving a packet write into
	 * the middle of a packet read so we must read the packet now
	 * (instead of queuing a request or pending request).
	 */
	os_spinlock_lock_intsave(&card->hif->lock, &istate);
	dst = hydra_q_dequeue(hard_q->q);
	os_spinlock_unlock_intrestore(&card->hif->lock, &istate);

	if (dst == NULL) {
		/* Allocate a temporary mbuf to read the packet into. */
		mbuf = hydra_mbuf_alloc(length);
		if (mbuf == NULL) {
			os_trace_err("bta: F%d: no memory for temporary mbuf",
				     func->function->sdioId.sdioFunction);
			return -ENOMEM;
		}
	} else
		mbuf = dst;

	status = read_packet(func, mbuf, length);

	os_spinlock_lock_intsave(&card->hif->lock, &istate);

	if (dst)
		hydra_hif_complete(card->hif, dst, status);
	else if (status != HYDRA_MBUF_STATUS_OK)
		/* The read will be retried, discard the temporary mbuf. */
		hydra_mbuf_free(mbuf);
	else {
		/* An mbuf might have been queued while a packet was being read. */
		dst = hydra_q_dequeue(hard_q->q);
		if (dst) {
			copy_and_free_mbuf(func, dst, mbuf);
			hydra_hif_complete(card->hif, dst, HYDRA_MBUF_STATUS_OK);
		} else {
			/* Queue a pending request and throttle reads. */
			req = os_alloc(sizeof(*req));
			if (req == NULL) {
				os_trace_err("bta: F%d: no memory for pending request",
					     func->function->sdioId.sdioFunction);
				os_spinlock_unlock_intrestore(&card->hif->lock, &istate);
				hydra_mbuf_free(mbuf);
				return -ENOMEM;
			}
			req->func    = func;
			req->execute = hydra_sdio_bta_pending_read_request;
			req->mbuf    = mbuf;
			os_list_add_tail(&hard_q->pending_reqs, &req->node);
			throttle = true;
		}
	}

	os_spinlock_unlock_intrestore(&card->hif->lock, &istate);

	if (throttle)
		CsrSdioInterruptDisable(func->function);

	return 0;
}

static int hydra_sdio_bta_write_request(struct hydra_sdio_card       *card,
					struct hydra_sdio_io_request *req)
{
	struct hydra_sdio_func *func = req->func;
	CsrResult              result;
	CsrUint8               io_ready;

	result = CsrSdioWrite(func->function, HYDRA_SDIO_BTA_TD,
			      req->mbuf->data, round_up_length(func, req->length));
	if (result == CSR_RESULT_SUCCESS) {
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_OK);
		return 0;
	}

	result = CsrSdioF0Read8(card->func[1]->function, SDIO_CCCR_IO_READY, &io_ready);
	if (result == 0 && io_ready == 0) {
		os_trace_info("watchdog:reset in BTA detected");
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
		return -EIO;
	}
	os_trace_warn("bta: F%d: write packet failed (%d), retrying",
		      func->function->sdioId.sdioFunction, result);
	CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_TX_PKT_CTRL, PC_WRT);

	hydra_sdio_request_requeue(card, req);
	return 0;
}

static struct hydra_sdio_io_request *prepare_write_request(struct hydra_sdio_func *func,
							   struct hydra_sdio_q    *hard_q,
							   struct hydra_mbuf      *mbuf)
{
	struct hydra_sdio_io_request *req;
	size_t                       pkt_len;
	size_t                       i = 0;
	uint8_t                      channel_prefix = 0x0;
	bool                         bcsp_channel = false;

	OS_UNUSED_PARAMETER(func);

	req = os_alloc(sizeof(*req));
	if (req == NULL)
		return NULL;

	switch (mbuf->q->conid) {
	case CONID_BLUETOOTH_HCI_BCCMD:
		bcsp_channel = true;
		channel_prefix = 0x2;
		break;
	case CONID_BLUETOOTH_HCI_HQ:
		bcsp_channel = true;
		channel_prefix = 0x3;
		break;
	case CONID_BLUETOOTH_HCI_DM:
		bcsp_channel = true;
		channel_prefix = 0x4;
		break;
	case CONID_BLUETOOTH_HCI_L2CAP:
		bcsp_channel = true;
		channel_prefix = 0x8;
		break;
	case CONID_BLUETOOTH_HCI_RFCOMM:
		bcsp_channel = true;
		channel_prefix = 0x9;
		break;
	case CONID_BLUETOOTH_HCI_SDP:
		bcsp_channel = true;
		channel_prefix = 0xa;
		break;
	case CONID_BLUETOOTH_HCI_DFU:
		bcsp_channel = true;
		channel_prefix = 0xc;
		break;
	case CONID_BLUETOOTH_HCI_VM:
		bcsp_channel = true;
		channel_prefix = 0xd;
		break;
	default:
		bcsp_channel = false;
		pkt_len = HYDRA_SDIO_BTA_HEADER_LEN + mbuf->length;
		hydra_mbuf_push(mbuf, 4);
		break;
	}

	/* Prepend Type-A header. */
	if (bcsp_channel) {
		/* This must be BCCMD, for which we will add a prefix a "0x2" to the payload to help the firmware
		 * understand that it is BCCMD coming over packet type VENDOR*/
		pkt_len = HYDRA_SDIO_BTA_HEADER_LEN + mbuf->length + 1;
		/* There is an issue if you do not provide even aligned memory to SDIOEMB. Hence we push by 6 and shift the bytes */
		hydra_mbuf_push(mbuf, 6);
		mbuf->data[4] = channel_prefix;
		for (i = 0; i < mbuf->length -6; i++)
			mbuf->data[i + 5] = mbuf->data[i + 6];
	}
	mbuf->data[0] = (pkt_len >> 0) & 0xff;
	mbuf->data[1] = (pkt_len >> 8) & 0xff;
	mbuf->data[2] = (pkt_len >> 16) & 0xff;
	mbuf->data[3] = conid_to_packet_type(mbuf->q->conid);

	req->direction = HYDRA_Q_FROM_HOST;
	req->func      = hard_q->func;
	req->address   = 0;
	req->length    = pkt_len;
	req->execute   = hydra_sdio_bta_write_request;

	return req;
}

static int hydra_sdio_bta_interrupt_handler(struct hydra_sdio_card *card,
					     struct hydra_sdio_func *func)
{
	CsrResult result;
	int       ret = 0;
	size_t    packet_len;

	OS_UNUSED_PARAMETER(card);

	CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_INTRD, CL_INTRD);

	/*
	 * Read the header and part of the packet data into the scratch
	 * buffer.  This is copied into the mbuf when it becomes available
	 * (see copy_packet_header_into_mbuf()).
	 */
	result = CsrSdioRead(func->function, HYDRA_SDIO_BTA_RD,
			     func->bta.header, HYDRA_SDIO_BTA_MIN_READ);
	if (result != CSR_RESULT_SUCCESS) {
		ret = -EIO;
		goto done;
	}

	/*
	 * Calculate the size of the packet and add an I/O request to read
	 * the remainder of the packet.
	 */
	packet_len = hydra_sdio_bta_packet_len(func->bta.header);

	if (packet_len < HYDRA_SDIO_BTA_HEADER_LEN || packet_len > HYDRA_SDIO_BTA_PACKET_LEN_MAX) {
		os_trace_err("bta: F%d: bad rx packet length (0x%" PR_SIZET "x" ")",
			     func->function->sdioId.sdioFunction, packet_len);
		ret = -EINVAL;
		goto done;
	}

	ret = do_read_request(func, packet_len);

	/*
	 * Now the packet as been read, acknowledge the interrupt.  This
	 * is done here (rather than immediately after the write to
	 * CL_INTRD) because if reads have been throttled the interrupt
	 * line will be asserted briefly between the end of the packet
	 * read and the interrupt being disabled.
	 */
	card_event_log(CARD_EVENT_INT_ACK, func->function->sdioId.sdioFunction);
	CsrSdioInterruptAcknowledge(func->function);

done:
	/* If an error occurred either: a) acknowledge the read if it was
	 * a non-retryable error (so the hardware discards the packet); or
	 * b) request a read retry. */
	if (ret < 0) {
		switch (ret) {
		case -ENODEV:
			CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_RX_PKT_CTRL, 0x00);
			break;
		default:
			CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_RX_PKT_CTRL, PC_RRT);
		}
	}
	return 0;
}

static bool hydra_sdio_bta_enqueue(struct hydra_hif *hif, struct hydra_q *q,
				   struct hydra_mbuf *mbuf)
{
	struct hydra_sdio_q          *hard_q = q->hif_data;
	struct hydra_sdio_func       *func = hard_q->func;
	struct hydra_sdio_card       *card = func->card;
	struct hydra_sdio_io_request *req = NULL;

	if (q->direction == HYDRA_Q_FROM_HOST) {
		req = prepare_write_request(func, hard_q, mbuf);
		if (req == NULL) {
			hydra_hif_complete(hif, mbuf, HYDRA_MBUF_STATUS_FAILED);
			return true;
		}
	} else {
		/* See if there is a pending to-host request. */
		struct os_list_node *head;
		head = os_list_head(&hard_q->pending_reqs);
		if (head != os_list_end(&hard_q->pending_reqs)) {
			req = (struct hydra_sdio_io_request *)head;
			os_list_del(head);
			copy_and_free_mbuf(func, mbuf, req->mbuf);
		}
	}

	if (req) {
		req->mbuf = mbuf;
		hydra_sdio_request_enqueue(card, req);
		return true;
	}
	return false;
}

static bool hydra_sdio_bta_cancel(struct hydra_hif *hif, struct hydra_q *q,
				  struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	struct hydra_sdio_q    *hard_q = q->hif_data;
	struct hydra_sdio_func *func = hard_q->func;
	struct hydra_sdio_card *card = func->card;

	OS_UNUSED_PARAMETER(hif);

	return hydra_sdio_request_cancel(card, q, mbuf, status);
}

static int hydra_sdio_bta_setup(struct hydra_sdio_func *func, struct hydra_service *service,
				const uint8_t *hif_info, size_t hif_info_len)
{
	CsrResult result;
	int       ret;

	OS_UNUSED_PARAMETER(hif_info);
	OS_UNUSED_PARAMETER(hif_info_len);

	os_trace_dbg("bta: F%d: setup SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (++func->users > 1)
		return 0;

	result = CsrSdioFunctionEnable(func->function);
	if (result != CSR_RESULT_SUCCESS) {
		os_trace_err("bta: F%d: unable to enable function", func->function->sdioId.sdioFunction);
		ret = -EIO;
		goto err;
	}

	/* Disable read acknowledges if they're not being used. */
	if (!func->bta.ack_reads)
		CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_RETRY_CTRL, RTC_SET);

	result = CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_INT_EN, EN_INTRD);
	if (result != CSR_RESULT_SUCCESS) {
		ret = -EIO;
		goto err;
	}

	return 0;

err:
	CsrSdioFunctionDisable(func->function);
	func->users--;
	return ret;
}

static void hydra_sdio_bta_shutdown(struct hydra_sdio_func *func, struct hydra_service *service)
{
	os_trace_dbg("bta: F%d: shutdown SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (--func->users > 0)
		return;

	/* Card needs to be woken from deep sleep to respond to SDIO */
	hydra_sdio_card_wake(func->card);
	CsrSdioWrite8(func->function, HYDRA_SDIO_BTA_INT_EN, 0);
	CsrSdioFunctionDisable(func->function);
}

static int hydra_sdio_bta_map_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	int ret;

	os_trace_dbg("bta: F%d: map %d/%04x %s", func->function->sdioId.sdioFunction,
		     q->service->sid, q->conid, hydra_q_dir_string(q));

	ret = hydra_sdio_func_map_q(func, q);
	if (ret < 0)
		return ret;

	q->enqueue = hydra_sdio_bta_enqueue;
	q->cancel  = hydra_sdio_bta_cancel;

	return 0;
}

static void hydra_sdio_bta_unmap_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	os_trace_dbg("bta: F%d: unmap %d/%04x %s", func->function->sdioId.sdioFunction,
		     q->service->sid, q->conid, hydra_q_dir_string(q));

	hydra_sdio_func_unmap_q(func, q);
}

static void hydra_sdio_bta_dsr(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	card_event_log(CARD_EVENT_INT_DSR, function->sdioId.sdioFunction);
	os_event32_raise(&func->card->event, 1 << function->sdioId.sdioFunction);
}

static void hydra_sdio_bta_inserted(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func;
	int                    ret;

	os_trace_dbg("bta: F%d: inserted", function->sdioId.sdioFunction);

	func = hydra_sdio_func_create(function);
	if (func == NULL)
		goto err;

	func->bta.header = func->scratch_buf;
	func->bta.ack_reads = false;

	/*
	 * Waldo digits do not work correctly if reads are not
	 * acknowledged.
	 */
	if (function->sdioId.cardId == SDIO_CARD_ID_CSR_WALDO)
		func->bta.ack_reads = true;

	func->is_curator = false;
	func->setup      = hydra_sdio_bta_setup;
	func->shutdown   = hydra_sdio_bta_shutdown;
	func->map_q      = hydra_sdio_bta_map_q;
	func->unmap_q    = hydra_sdio_bta_unmap_q;

	func->interrupt_handler = hydra_sdio_bta_interrupt_handler;

	function->driverData = func;

	ret = hydra_sdio_card_add_func(func);
	if (ret < 0)
		goto err;

	CsrSdioInsertedAcknowledge(function, CSR_RESULT_SUCCESS);
	CsrSdioFunctionActive(function);
	return;

err:
	os_free(func);
	CsrSdioInsertedAcknowledge(function, CSR_RESULT_FAILURE);
}

static void hydra_sdio_bta_removed(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	os_trace_dbg("bta: F%d: removed", function->sdioId.sdioFunction);

	hydra_sdio_card_del_func(func);
	hydra_sdio_func_destroy(func);

	CsrSdioRemovedAcknowledge(function);
}

static CsrSdioInterruptDsrCallback hydra_sdio_bta_isr(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
	return hydra_sdio_bta_dsr;
}

static CsrSdioFunctionId     hydra_sdio_bta_ids[] = {
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_WALDO, 2, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_AMBER, 2, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_A7CA, 2, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_CRESCENDO, 2, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_SAMSUNG, SDIO_CARD_ID_SAMSUNG_S5N2230, 2, CSR_SDIO_ANY_SDIO_INTERFACE, },
};

static CsrSdioFunctionDriver hydra_sdio_bta_driver = {
	hydra_sdio_bta_inserted,
	hydra_sdio_bta_removed,
	hydra_sdio_bta_isr,
	NULL,
	NULL,
	hydra_sdio_bta_ids,
	sizeof(hydra_sdio_bta_ids) / sizeof(hydra_sdio_bta_ids[0]),
};

/**
 * Setup the SDIO Bluetooth Type-A function driver.
 *
 * This registers the SDIO function driver for Bluetooth Type-A
 * functions.
 *
 * @return 0 on success; -ve on error;
 */
int hydra_sdio_bta_driver_setup(void)
{
	return CsrSdioFunctionDriverRegister(&hydra_sdio_bta_driver);
}

/**
 * Shutdown the SDIO Bluetooth Type-A function driver.
 *
 * This unregisters the SDIO function driver for Bluetooth Type-A
 * functions.
 */
void hydra_sdio_bta_driver_shutdown(void)
{
	CsrSdioFunctionDriverUnregister(&hydra_sdio_bta_driver);
}
