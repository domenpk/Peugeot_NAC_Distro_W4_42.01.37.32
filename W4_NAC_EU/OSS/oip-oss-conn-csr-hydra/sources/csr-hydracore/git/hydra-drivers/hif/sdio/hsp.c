/*
 * Hydra driver -- Hydra SDIO Protocol (HSP) function driver.
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 * References:
 *   [CS-210290-SP] Hydra SDIO Protocol specification.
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
#include <hydra/chip_driver.h>

#include <oska/trace.h>

#include "card_event_log.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "hsp.tmh"
#endif

static int status_buf_num_entries(int from, int to)
{
	if (from >= to)
		return from - to;
	else
		return from - to + HYDRA_SDIO_HSP_STATUS_BUF_MAX_ENTRIES;
}

static void get_config_from_scratch_regs(struct hydra_sdio_func *func)
{
	CsrSdioRead8(func->function, TO_HOST_SCRATCH(7), &func->hsp.version);

	CsrSdioRead8(func->function, TO_HOST_SCRATCH(2), &func->hsp.status_handle);
	CsrSdioRead8(func->function, TO_HOST_SCRATCH(3), &func->hsp.control_handle);
	CsrSdioRead8(func->function, TO_HOST_SCRATCH(1), &func->hsp.command_handle);
}

static bool match_to_host_and_conid(struct os_list_node *node, void *arg)
{
	struct hydra_sdio_q *hard_q = (struct hydra_sdio_q *)node;
	uint16_t            *conid = arg;

	return hard_q->q->direction == HYDRA_Q_TO_HOST && hard_q->q->conid == *conid;
}

static struct hydra_sdio_q *find_to_host_queue_by_conid(struct hydra_sdio_func *func,
							uint16_t               conid)
{
	return (struct hydra_sdio_q *)os_list_find(&func->hard_qs,
						   match_to_host_and_conid, &conid);
}

static void add_to_host_request(struct hydra_sdio_card *card, struct hydra_sdio_func *func,
				struct hydra_sdio_hsp_status_entry *status, uint16_t conid)
{
	struct hydra_sdio_q          *hard_q;
	struct hydra_sdio_io_request *req;
	struct hydra_mbuf            *mbuf;
	os_int_status_t              istate;

	hard_q = find_to_host_queue_by_conid(func, conid);
	if (hard_q == NULL) {
		os_trace_err("hsp: F%d: no queue for %04x", func->function->sdioId.sdioFunction,
			     conid);
		return;
	}

	req = os_alloc(sizeof(*req));
	if (req == NULL) {
		os_trace_err("hsp: F%d: not enough memory for to-host I/O request",
			     func->function->sdioId.sdioFunction);
		return;
	}
	req->direction = HYDRA_Q_TO_HOST;
	req->func      = func;
	req->address   = status->handle;
	req->length    = status->length;
	req->execute   = hydra_sdio_hsp_read_request;

	os_spinlock_lock_intsave(&hard_q->q->hif->lock, &istate);

	mbuf = hydra_q_dequeue(hard_q->q);
	if (mbuf) {
		req->mbuf = mbuf;
		hydra_sdio_request_enqueue(card, req);
	} else
		os_list_add_tail(&hard_q->pending_reqs, &req->node);

	os_spinlock_unlock_intrestore(&hard_q->q->hif->lock, &istate);
}

static void rewind_done(struct hydra_sdio_card *card, uint8_t result_code, uint8_t handle)
{
	struct hydra_sdio_io_request *req;

	req = card->in_progress_request;
	if (req == NULL) {
		os_trace_warn("hsp: ignoring unexpected rewind completion");
		return;
	}

	os_timer_cancel(&card->request_timer);

	switch (result_code) {
	case 0:
		os_trace_dbg("hsp: rewind complete");
		hydra_sdio_request_requeue(card, req);
		break;
	case 1:
		os_trace_dbg("hsp: rewind requested for invalid buffer handle %d.", handle);
		/* If the reported invalid matches the handle for the next
		 * I/O request we must discard that request as it will
		 * probably never complete. */
		if (req->address == handle)
			hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_FAILED);
		else {
			card_event_log(CARD_EVENT_REWIND, req->address);
			hydra_sdio_request_requeue(card, req);
		}
		break;
	case 2:
		os_trace_dbg("hsp: rewind not required");
		hydra_sdio_request_complete(card, req, HYDRA_MBUF_STATUS_OK);
		break;
	}
}

static void process_one_status_entry(struct hydra_sdio_card             *card,
				     struct hydra_sdio_hsp_status_entry *status)
{
	struct hydra_sdio_func *func;
	uint8_t                ssid, event_type;

	ssid       = status->event & 0x0f;
	event_type = status->event >> 4;

	if (ssid >= HYDRA_SDIO_NUM_FUNCTIONS) {
		os_trace_err("hsp: SSID %d out of range", ssid);
		return;
	}

	/* Map the SSID from the status buffer entry to its SDIO function.
	 * The SSID and function number are identitical except for the
	 * curator which is SSID 0 but SDIO function 1. */
	if (ssid == 0)
		func = card->func[1];
	else
		func = card->func[ssid];
	if (func == NULL) {
		os_trace_err("hsp: unknown SDIO function for SSID %d", ssid);
		return;
	}

	card_event_log(CARD_EVENT_STATUS_ENTRY, ssid, event_type);

	switch (event_type) {
	case HYDRA_SDIO_HSP_STATUS_DATA_DEFAULT:
		add_to_host_request(card, func, status, 0);
		break;
	case HYDRA_SDIO_HSP_STATUS_DATA_BULK:
		add_to_host_request(card, func, status, status->handle);
		break;
	case 2:
	case 3:
		os_trace_err("hsp: event type %d not supported yet", event_type);
		break;
	case HYDRA_SDIO_HSP_CURATOR_PANIC:
		os_trace_err("hsp: Curator panic report: ID 0x%04x, Diatribe 0x%04x",
			     status->length,
			     status->protocol_data[0] | (status->protocol_data[1] << 8));
		card_event_log(CARD_EVENT_PANIC_INFO,
			       status->length,
			       (status->protocol_data[0] | (status->protocol_data[1] << 8)));
		break;
	case HYDRA_SDIO_HSP_BUFFER_RESET:
		os_trace_dbg("hsp: Function %d Buffer %d reset request (offset was %d)",
			     ssid, status->handle, func->hsp.buffer_offset[status->handle]);
		func->hsp.buffer_offset[status->handle] = 0;
		break;
	case HYDRA_SDIO_HSP_STATUS_BUFFER_REWIND:
		rewind_done(card, status->protocol_data[0], status->handle);
		break;
	default:
		os_trace_err("hsp: event type %d not defined", event_type);
		break;
	}
}

static void read_status_buffer(struct hydra_sdio_card *card, struct hydra_sdio_func *func)
{
	int       retry;
	CsrResult result;
	uint8_t   tail;
	struct hydra_chip      *chip = card->hif->chip;
	/*
	 * First, read the interrupt status buffer from the service.  The
	 * auto rewind bit is set to ensure we always read from the
	 * beginning of the buffer.
	 */
	for (retry = 0; retry <= HYDRA_SDIO_MAX_REQUEST_RETRIES; retry++) {
		result = CsrSdioRead(func->function, AUTO_REWIND | func->hsp.status_handle,
				     func->scratch_buf, HYDRA_SDIO_HSP_STATUS_BUF_SIZE);
		if (result == CSR_RESULT_SUCCESS)
			break;
	}
	if (result != CSR_RESULT_SUCCESS) {
		os_trace_err("hsp: F%d: status buffer read failed (%d)",
			     func->function->sdioId.sdioFunction, result);
		return;
	}

	/*
	 * Read of the status buffer automatically clears the interrupt so
	 * acknowledge the interrupt.
	 */
	card_event_log(CARD_EVENT_INT_ACK, func->function->sdioId.sdioFunction);
	CsrSdioInterruptAcknowledge(func->function);

	tail = func->scratch_buf[0];
	/* Using firmware's head. See hydra_sdio_hsp_inserted(). */
	if (func->hsp.status_head == 0xff)
		func->hsp.status_head = func->scratch_buf[2];

	func->hsp.non_acked_status_entries += status_buf_num_entries(tail, func->hsp.status_head);

	card_event_log(CARD_EVENT_STATUS_BUF, func->function->sdioId.sdioFunction,
		func->hsp.status_head, tail, func->hsp.non_acked_status_entries, HYDRA_SDIO_HSP_STATUS_BUF_SIZE, func->scratch_buf);

	/*
	 * Ack the status buffer indicating the tail value just read
	 */
	if (func->hsp.non_acked_status_entries >= HYDRA_SDIO_HSP_STATUS_BUF_ACK_THRESHOLD) {
		hydra_sdio_hsp_control_command_std(card, func, HYDRA_SDIO_HSP_CONTROL_STATUS_ACK,
						   tail);
		func->hsp.non_acked_status_entries = 0;
	}

	if (func->hsp.status_head == tail) {
		hydra_wake_lock_timeout(&card->hsp.wl, 500);
		os_trace_dbg("hsp: empty irq");
	}

	if ((func->hsp.status_head == tail) && (chip->power_state == CHIP_POWER_STATE_SUSPENDED)) {
		/* As the buffer is empty it is a resume interrupt */
		os_event32_raise(&card->test_resume_event, 1);
		os_trace_warn("hsp: Got a resume event");
	}

	/*
	 * Process all entries in the status buffer.
	 */
	while (func->hsp.status_head != tail) {
		process_one_status_entry(card, &func->hsp.status_entries[func->hsp.status_head]);

		/* Advance head. */
		func->hsp.status_head++;
		if (func->hsp.status_head >= HYDRA_SDIO_HSP_STATUS_BUF_MAX_ENTRIES)
			func->hsp.status_head = 0;
	}
}

static int hydra_sdio_hsp_interrupt_handler(struct hydra_sdio_card *card,
					     struct hydra_sdio_func *func)
{
	read_status_buffer(card, func);
	return 0;
}

static bool hydra_sdio_hsp_enqueue(struct hydra_hif *hif, struct hydra_q *q,
				   struct hydra_mbuf *mbuf)
{
	struct hydra_sdio_q          *hard_q = q->hif_data;
	struct hydra_sdio_func       *func = hard_q->func;
	struct hydra_sdio_card       *card = func->card;
	struct hydra_sdio_io_request *req = NULL;

	if (q->direction == HYDRA_Q_FROM_HOST) {
		/* Allocate and enqueue a new request. */
		req = os_alloc(sizeof(*req));
		if (req == NULL) {
			hydra_hif_complete(hif, mbuf, HYDRA_MBUF_STATUS_FAILED);
			return true;
		}

		req->direction = HYDRA_Q_FROM_HOST;
		req->func      = hard_q->func;
		req->address   = q->conid ? q->conid : func->hsp.command_handle;
		req->execute   = hydra_sdio_hsp_write_request;
	} else {
		/* See there is a pending to-host request. */
		struct os_list_node *head;
		head = os_list_head(&hard_q->pending_reqs);
		if (head != os_list_end(&hard_q->pending_reqs)) {
			req = (struct hydra_sdio_io_request *)head;
			os_list_del(head);
		}
	}

	if (req) {
		req->mbuf = mbuf;
		hydra_sdio_request_enqueue(card, req);
		return true;
	}
	return false;
}

static bool hydra_sdio_hsp_cancel(struct hydra_hif *hif, struct hydra_q *q,
				  struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	struct hydra_sdio_q    *hard_q = q->hif_data;
	struct hydra_sdio_func *func = hard_q->func;
	struct hydra_sdio_card *card = func->card;

	OS_UNUSED_PARAMETER(hif);

	return hydra_sdio_request_cancel(card, q, mbuf, status);
}

static int hydra_sdio_hsp_setup(struct hydra_sdio_func *func, struct hydra_service *service,
				const uint8_t *hif_info, size_t hif_info_len)
{
	struct hydra_sdio_card *card = func->card;
	CsrResult              result;
	int                    ret;

	OS_UNUSED_PARAMETER(hif_info);
	OS_UNUSED_PARAMETER(hif_info_len);

	os_trace_dbg("hsp: F%d: setup SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (++func->users > 1)
		return 0;

	/* Force out of deep sleep for initialisation */
	if (func->is_curator) {
		ret = hydra_write_chip_sleep_state(card, HYDRA_SDIO_AWAKE);
		if (ret)
			goto err;

		/* Limit the SDIO clock to a safe frequency until the Curator has
		 * downloaded its configuration and set up its clocks accordingly.
		 */
		hydra_sdio_set_bus_freq(func->card, HYDRA_SDIO_CLOCK_SAFE_MAX_HZ);
	}
	result = CsrSdioFunctionEnable(func->function);
	if (result != CSR_RESULT_SUCCESS) {
		os_trace_err("hsp: F%d: unable to enable function", func->function->sdioId.sdioFunction);
		ret = -EIO;
		goto err;
	}

	get_config_from_scratch_regs(func);

	os_trace_dbg("hsp: F%d: v%d  buffers: status: %d  control: %d  command: %d",
		     func->function->sdioId.sdioFunction,
		     func->hsp.version,
		     func->hsp.status_handle, func->hsp.control_handle, func->hsp.command_handle);

	/* Tell the sub-system what the function's block size is. */
	hydra_sdio_hsp_control_command_std(card, func, HYDRA_SDIO_HSP_CONTROL_BLOCK_SIZE,
					   func->function->blockSize);

	if (func->is_curator)
		CsrSdioInterruptEnable(func->function);

	return 0;

err:
	CsrSdioFunctionDisable(func->function);
	func->users--;
	return ret;
}

static void hydra_sdio_hsp_shutdown(struct hydra_sdio_func *func, struct hydra_service *service)
{
	struct hydra_sdio_card *card = func->card;

	os_trace_dbg("hsp: F%d: shutdown SID %d", func->function->sdioId.sdioFunction, service->sid);

	if (--func->users > 0)
		return;
	hydra_sdio_card_active(card);
	hydra_sdio_card_wake(card);
	CsrSdioInterruptDisable(func->function);
	CsrSdioFunctionDisable(func->function);
	hydra_sdio_card_idle(card);
}

static int hydra_sdio_hsp_map_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	int ret;

	os_trace_dbg("hsp: F%d: map %d/%04x %s", func->function->sdioId.sdioFunction,
		     q->service->sid, q->conid, hydra_q_dir_string(q));

	ret = hydra_sdio_func_map_q(func, q);
	if (ret < 0)
		return ret;

	q->enqueue  = hydra_sdio_hsp_enqueue;
	q->cancel   = hydra_sdio_hsp_cancel;

	return 0;
}

static void hydra_sdio_hsp_unmap_q(struct hydra_sdio_func *func, struct hydra_q *q)
{
	os_trace_dbg("hsp: F%d: unmap %d/%04x %s", func->function->sdioId.sdioFunction,
		     q->service->sid, q->conid, hydra_q_dir_string(q));

	hydra_sdio_func_unmap_q(func, q);
}

static void hydra_sdio_hsp_dsr(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	card_event_log(CARD_EVENT_INT_DSR, function->sdioId.sdioFunction);
	os_event32_raise(&func->card->event, 1 << function->sdioId.sdioFunction);
}

static int hydra_sdio_hsp_do_insert(struct hydra_sdio_func *func, CsrSdioFunction *function)
{
	int                    ret;

	if (func == NULL || function == NULL)
		return -EINVAL;
	CsrSdioFunctionActive(function);


	func->hsp.status_entries = (struct hydra_sdio_hsp_status_entry *)(func->scratch_buf + 8);

	/* Firmware doesn't yet reset its head so use 0xff to
	 * indicate that we should use the firmware's value. */
	func->hsp.status_head = 0xff;

	func->is_curator = function->sdioId.sdioFunction == 1;
	func->setup      = hydra_sdio_hsp_setup;
	func->shutdown   = hydra_sdio_hsp_shutdown;
	func->map_q      = hydra_sdio_hsp_map_q;
	func->unmap_q    = hydra_sdio_hsp_unmap_q;

	func->interrupt_handler = hydra_sdio_hsp_interrupt_handler;

	function->driverData = func;

	ret = hydra_sdio_card_add_func(func);
	if (ret < 0)
		return -EIO;

	return 0;
}

static void hydra_sdio_hsp_inserted(CsrSdioFunction *function)
{
	int r = -EIO;
	struct hydra_sdio_func *func;

	os_trace_dbg("hsp: F%d: inserted", function->sdioId.sdioFunction);

	func = hydra_sdio_func_create(function);
	if (func == NULL)
		goto done;

	r = hydra_sdio_hsp_do_insert(func, function);
	if (r) {
		os_trace_err("hsp: insert failed");
		os_free(func);
	}
done:
	CsrSdioInsertedAcknowledge(function, (r ? CSR_RESULT_FAILURE : CSR_RESULT_SUCCESS));
}

static void hydra_sdio_hsp_removed(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	os_trace_dbg("hsp: F%d: removed", function->sdioId.sdioFunction);

	hydra_sdio_card_del_func(func);
	hydra_sdio_func_destroy(func);

	CsrSdioRemovedAcknowledge(function);
}

static CsrSdioInterruptDsrCallback hydra_sdio_hsp_isr(CsrSdioFunction *function)
{
	OS_UNUSED_PARAMETER(function);
	return hydra_sdio_hsp_dsr;
}


static int hydra_suspend(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;
	struct hydra_sdio_card *card = func->card;
	struct hydra_chip      *chip = card->hif->chip;
	int                    err = 0;

	os_trace_dbg("hsp: hydra_sdio_hsp_suspend called ");

	/* Hardware version 0x1044 doesn't support host wake CCP signals */
	if (chip->curator && chip->curator->service_info.hw_ver == 0x1044)
		goto done;

	err = hydra_chip_suspend(chip);
	if (err < 0)
		os_trace_err("hsp: hydra_suspend failed ");

	os_trace_dbg("hsp: hydra_suspend called");

	if (err == 0) {
		os_mutex_lock(&card->io_lock);

		/* We assume that suspend/resume callbacks will be serialised */
		card->io_locked = true;

		/* Leave the chip in deep sleep */
		if (func->is_curator && card->sleep_enabled)
			(void)hydra_write_chip_sleep_state(card, HYDRA_SDIO_SLEEP);

		hydra_sdio_card_idle(card);
	}
done:
	CsrSdioSuspendAcknowledge(function, (err == 0 ? CSR_RESULT_SUCCESS : CSR_RESULT_FAILURE));
	return err;
}

/* This function is an OS callback */
void hydra_sdio_hsp_suspend(CsrSdioFunction *function)
{
	hydra_suspend(function);
	os_trace_dbg("hsp: hydra_sdio_hsp_suspend called");
}

/* This function is a test interface, the platform will not actually suspend */
int hydra_sdio_hsp_suspend_card(struct hydra_sdio_card *card)
{
	int ret = CSR_RESULT_SUCCESS;
	struct hydra_sdio_func *curator = card->curator;

	/* We assume that suspend/resume calls will be serialised */

	if (curator == NULL || curator->function == NULL) {
		os_trace_err("hsp: hydra_sdio_hsp_suspend_card failed: bad params");
		return -EINVAL;
	}
	ret = hydra_suspend(curator->function);

	/* The test interface relies on the IO thread processing wake-up interrupts,
	 * so release the claim made by hydra_suspend().
	 */
	if (card->io_locked) {
		os_mutex_unlock(&card->io_lock);
		card->io_locked = false;
	}

	os_trace_warn("hsp: hydra_sdio_hsp_suspend_card called: ret=0x%x", ret);
	return ret;
}

int hydra_resume(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;
	struct hydra_sdio_card *card = func->card;
	struct hydra_chip      *chip = card->hif->chip;
	int                    err = 0;

	if (card->io_locked) {
		os_mutex_unlock(&card->io_lock);
		card->io_locked = false;
	}

	/* Wake the chip from deep sleep before processing the resume signalling */
	err = hydra_sdio_card_wake(card);
	if (err)
		os_trace_err("hsp: hydra_sdio_hsp_resume failed to wake chip %d", err);

	/* Hardware version 0x1044 doesn't support host wake CCP signals */
	if (chip->curator && chip->curator->service_info.hw_ver == 0x1044)
		goto done;

	err = hydra_chip_resume(chip);
	if (err < 0)
		os_trace_err("hsp: hydra_resume failed");

	os_trace_dbg("hsp: hydra_resume called");
done:
	CsrSdioResumeAcknowledge(function, (err == 0 ? CSR_RESULT_SUCCESS : CSR_RESULT_FAILURE));
	return err;
}

/* This function is an OS callback */
void hydra_sdio_hsp_resume(CsrSdioFunction *function)
{
	hydra_resume(function);
	os_trace_dbg("hsp: hydra_sdio_hsp_resume called");
}

/* This function is a test interface, the platform will not actually suspend */
int hydra_sdio_hsp_resume_card(struct hydra_sdio_card *card)
{
	int ret = CSR_RESULT_SUCCESS;
	struct hydra_sdio_func *curator = card->curator;

	/* We assume that suspend/resume calls will be serialised */

	if (curator == NULL || curator->function == NULL) {
		os_trace_dbg("hsp: hydra_sdio_hsp_resume_card failed: bad params");
		return -EINVAL;
	}

	/* io_lock was released upon entering suspend in test mode */

	ret = hydra_resume(curator->function);
	os_trace_warn("hsp: hydra_sdio_hsp_resume_card called: ret=0x%x", ret);
	return ret;
}


static CsrSdioFunctionId     hydra_sdio_hsp_ids[] = {
	/* Curator and NFC functions. */
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_WALDO, 1, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_WALDO, 3, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_AMBER, 1, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_A7CA, 1, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_CSR, SDIO_CARD_ID_CSR_CRESCENDO, 1, CSR_SDIO_ANY_SDIO_INTERFACE, },
	{ SDIO_MANF_ID_SAMSUNG, SDIO_CARD_ID_SAMSUNG_S5N2230, 1, CSR_SDIO_ANY_SDIO_INTERFACE, },
};

static CsrSdioFunctionDriver hydra_sdio_hsp_driver = {
	hydra_sdio_hsp_inserted,
	hydra_sdio_hsp_removed,
	hydra_sdio_hsp_isr,
	hydra_sdio_hsp_suspend,
	hydra_sdio_hsp_resume,
	hydra_sdio_hsp_ids,
	sizeof(hydra_sdio_hsp_ids) / sizeof(hydra_sdio_hsp_ids[0]),
};

int hydra_sdio_hsp_driver_setup(void)
{
	return CsrSdioFunctionDriverRegister(&hydra_sdio_hsp_driver);
}

void hydra_sdio_hsp_driver_shutdown(void)
{
	CsrSdioFunctionDriverUnregister(&hydra_sdio_hsp_driver);
}

void hydra_sdio_hsp_inserted_wrapper(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;
	int r;

	os_trace_dbg("hsp: F%d: reinsert", function->sdioId.sdioFunction);

	if (func == NULL)
		return;

	/* Reset the state set in hydra_sdio_func_create() */
	os_list_init(&func->hard_qs);
	func->allow_sleep = true;

	/* Re-initialise chip using the existing Curator func */
	r = hydra_sdio_hsp_do_insert(func, function);
	if (r)
		os_trace_err("hsp: F%d: reinsert failed", function->sdioId.sdioFunction);
}

void hydra_sdio_hsp_removed_wrapper(CsrSdioFunction *function)
{
	struct hydra_sdio_func *func = function->driverData;

	os_trace_dbg("hsp: F%d: removing", function->sdioId.sdioFunction);

	hydra_sdio_card_del_func_on_wd_reset(func);

	/* Don't free the func, as it'll be reused after reset */
}
