/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 * This is common file across linux and windows. The functions here used by the hydra driver.
 * The functions here can only call platform specific calls for UART functions.
 * The platform specific calls should be of the format Uartvrv_*()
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


#include "uart_hif_common.h"
#include "csr_abcsp.h"

#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*//*This is a generated file. For more info, MSDN WPP*/
#include "uart_hif_hydra_iface.tmh"
#endif
#include <oska/trace.h>

struct os_list *find_list_for_channel(unsigned char chan, struct hydra_uart_hif *uhif)
{
	switch (chan) {
	case TRANSPORT_CHANNEL_ACL: return &uhif->acl_list;
	case TRANSPORT_CHANNEL_SCO: return &uhif->sco_list;
	case TRANSPORT_CHANNEL_HCI: return &uhif->hci_list;
	case TRANSPORT_CHANNEL_VENDOR: return &uhif->vendor_list;
	case TRANSPORT_CHANNEL_BCCMD: return &uhif->bccmd_list;
	case TRANSPORT_CHANNEL_HQ: return &uhif->hq_list;
	case TRANSPORT_CHANNEL_DM: return &uhif->dm_list;
	case TRANSPORT_CHANNEL_L2CAP: return &uhif->l2cap_list;
	case TRANSPORT_CHANNEL_RFCOMM: return &uhif->rfcomm_list;
	case TRANSPORT_CHANNEL_SDP: return &uhif->sdp_list;
	case TRANSPORT_CHANNEL_DFU: return &uhif->dfu_list;
	case TRANSPORT_CHANNEL_VM: return &uhif->vm_list;
	default:
		os_trace_dbg("RX MSG DEFAULTING %d", chan);
		return &uhif->hci_list;
	}
}
/**
 * uart_hif_read_complete is called When a BCSP msg is ready for delivery to upper layers.
 *
 * @param buffer Received from bcsp, length of data
 *
 * @param length Length of data
 *
 * @return void
 */
void uart_hif_read_complete(unsigned char *buf, unsigned int length, unsigned char chan, struct hydra_uart_hif *uhif)
{
	bool                  done = false;
	struct recv_msg_node  *rx_node = NULL;
	struct os_list_node   *head = NULL;
	struct recv_mbuf_node *mbuf_node = NULL;
	struct os_list        *list = NULL;

	if (uhif->bcsp_higher_msg_delivered == false) {
		uhif->bcsp_higher_msg_delivered = true;
		uhif->already_writing = false;
	}

	/* We will scan thru the pending mbuf lists if we can use any */
	switch (chan) {
	case TRANSPORT_CHANNEL_VENDOR:
	{
		list = &uhif->vendor_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_HCI:
	{
		list = &uhif->hci_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_SCO:
	{
		list = &uhif->sco_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_ACL:
	{
		list = &uhif->acl_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_BCCMD:
	{
		list = &uhif->bccmd_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_HQ:
	{
		list = &uhif->hq_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_DM:
	{
		list = &uhif->dm_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_L2CAP:
	{
		list = &uhif->l2cap_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_RFCOMM:
	{
		list = &uhif->rfcomm_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_SDP:
	{
		list = &uhif->sdp_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_DFU:
	{
		list = &uhif->dfu_mbuf_list;
		break;
	}
	case TRANSPORT_CHANNEL_VM:
	{
		list = &uhif->vm_mbuf_list;
		break;
	}
	}
	if (!os_list_empty(list)) {
		head = os_list_head(list);
		if (head != NULL) {
			mbuf_node = (struct recv_mbuf_node *)head;
			os_list_del(&mbuf_node->node);
			memcpy(mbuf_node->mbuf->data, buf, length);
			hydra_mbuf_put(mbuf_node->mbuf, length);
			/* The reader_thread holds the hif->lock */
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_OK);
			os_free(mbuf_node);
			done = true;
			return;
		}
	}

	/* insert into the list of recvd channel */
	list = find_list_for_channel(chan, uhif);
	if (list && !done) {
		rx_node = os_alloc(sizeof(struct recv_msg_node));
		if (rx_node) {
			/* setup this node to be inserted */
			rx_node->msg = os_alloc(length);
			rx_node->len = length;
			if (rx_node->msg) {
				memcpy(rx_node->msg, buf, length);
				os_list_add_tail(list, &rx_node->node);
			}
			else
			{
				os_free(rx_node);
			}
		}
	}
}
/**
 * hydra_uart_hif_protocol_init is called to initialise a protocol library.
 *
 * @param enum protocol name
 *
 * @param uhif - uart hif context
 *
 * @return Success- true or failure false
 */
bool hydra_uart_hif_protocol_init(enum hydra_uart_protocol prot, struct hydra_uart_hif *uhif)
{
	switch (prot) {
	case BCSP:
		uhif->CsrAbcspInstanceData.Drv_Instance = uhif;
		if (CsrAbcspInit(&uhif->CsrAbcspInstanceData) == 0)
			return true;
	default:
		return false;
	}
}
/**
 * Uninitialize a protocol
 *
 * @param enum protocol name
 *
 * @return Success- true or failure false
 */
bool hydra_uart_hif_protocol_deinit(enum hydra_uart_protocol prot, struct hydra_uart_hif *uhif)
{
	switch (prot) {
	case BCSP:
		CsrAbcspDeinit(&uhif->CsrAbcspInstanceData);
		return true;
	default:
		return false;
	}
}
/**
 * Initialize locks and flags
 *
 * @param hif context
 *
 * @return void
 */
void uarthif_init_all_mutices_locks_and_flags(struct hydra_uart_hif *uhif)
{
	os_list_init(&uhif->tx_mbuf_list);
	uhif->abcsp_running = false;
	uhif->run = true;
	os_spinlock_init(&uhif->read_spin_lock);
	os_spinlock_init(&uhif->rx_spin_lock);
	os_mutex_init(&uhif->read_mutex);
	os_list_init(&uhif->hci_list);
	os_list_init(&uhif->acl_list);
	os_list_init(&uhif->sco_list);
	os_list_init(&uhif->vendor_list);
	os_list_init(&uhif->bccmd_list);
	os_list_init(&uhif->hq_list);
	os_list_init(&uhif->dm_list);
	os_list_init(&uhif->l2cap_list);
	os_list_init(&uhif->rfcomm_list);
	os_list_init(&uhif->sdp_list);
	os_list_init(&uhif->dfu_list);
	os_list_init(&uhif->vm_list);
	os_list_init(&uhif->hci_mbuf_list);
	os_list_init(&uhif->acl_mbuf_list);
	os_list_init(&uhif->sco_mbuf_list);
	os_list_init(&uhif->vendor_mbuf_list);
	os_list_init(&uhif->bccmd_mbuf_list);
	os_list_init(&uhif->hq_mbuf_list);
	os_list_init(&uhif->dm_mbuf_list);
	os_list_init(&uhif->l2cap_mbuf_list);
	os_list_init(&uhif->rfcomm_mbuf_list);
	os_list_init(&uhif->sdp_mbuf_list);
	os_list_init(&uhif->dfu_mbuf_list);
	os_list_init(&uhif->vm_mbuf_list);
	uhif->already_writing = false;
	uhif->hci_q = 0;
	uhif->acl_q = 0;
	uhif->sco_q = 0;
	uhif->vendor_q = 0;
	uhif->bccmd_q = 0;
}
/**
 * Hydra calls set up soon after huart hif registers with hydra.
 *
 * @param hif - hydra framework's hif context for this hif
 *
 * @param service - hydra framework service driver context
 *
 * @param info - data containing configuration parameters for UART
 *
 * @return Success- 0 or failure non-0
 */
int uart_hif_setup(struct hydra_hif *hif, struct hydra_service *service, const uint8_t *hif_info, size_t hif_info_len)
{
	struct hydra_uart_hif       *uhif = hif->drv_data;
	struct uart_hif_config_data configdata;
	struct termios_common       term;
	bool                        result;
	enum hydra_uart_protocol    prot = BCSP;
	int                         ret = -1;

	service->hif_data = (void *)uhif;
	uhif->bt_service = service;
	os_trace_dbg("%s", __func__);
	/* If we want to set name of the com port to be opened, then we should call configure before start as below */
	configdata.ctl_code = IOCTL_UHIF_NAME_OF_THE_PORT;
	configdata.length = DEFAULT_PORT_NAME_LEN;
	configdata.data = os_alloc(sizeof(struct termios_common));
	memcpy(configdata.data, DEFAULT_PORT_NAME, DEFAULT_PORT_NAME_LEN);
	result = UartDrv_Configure(uhif, &configdata);

	if (uhif->tty == NULL || configdata.data == NULL)
		return ret;
	if (result) {
		result = UartDrv_Start(uhif);
		if (result) {
			/* Set the flags we need to monitor the states */
			uarthif_init_all_mutices_locks_and_flags(uhif);
			configdata.ctl_code = IOCTL_UHIF_PORT_CONFIGURATIONS; /* This is no more request to configure the port name */
			memset(&term, 0, sizeof(struct termios_common));
			if (hif_info == NULL)
				term.c_cflag |= BAUD115_2K | PARITY_ENABLE | CS_MASK8 | ENABLE_RECEIVER | IGNORE_MODEM_CONTROL;
			else
				/* Apparently hif_info will never be null. But for now, we hardcode values anyway since the interface design is not frozen */
				term.c_cflag |= BAUD115_2K | PARITY_ENABLE | CS_MASK8 | ENABLE_RECEIVER | IGNORE_MODEM_CONTROL;
			memcpy(configdata.data, &term, sizeof(struct termios_common));
			result = UartDrv_Configure(uhif, &configdata);
			if (result) {
				if (hydra_uart_hif_protocol_init(prot, uhif)) {
					UartDrv_StartReader(uhif);
					uhif->run = true;
					uhif->abcsp_running = true;
				} else
					result = false;
			}
		}
		os_free(configdata.data);
	}
	if (result)
		ret = 0;
	return ret;
}
/**
 * Shutdown the hif
 *
 * @param hif - hydra framework's this hif context
 *
 * @param service - hydra framework's service driver context
 *
 * @return Nothing
 */
void uart_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service)
{
	struct hydra_uart_hif *uhif = hif->drv_data;

	os_trace_dbg("%s", __func__);
	if (hif->drv_data == NULL)
		return;
	/*enum hydra_uart_protocol prot = BCSP; */

	hydra_uart_hif_protocol_deinit(BCSP, uhif); /*Fixme: This is being done inside UartDrv_Stop() function */
	drain_all_lists(uhif);
	UartDrv_Stop(uhif);
	uhif->abcsp_running = false;
	uhif->bcsp_higher_msg_delivered = false;
	/* Destroy the infrastructure elements */
	os_spinlock_destroy(&uhif->read_spin_lock);
	os_spinlock_destroy(&uhif->rx_spin_lock);
	os_mutex_destroy(&uhif->read_mutex);
}
/**
 * Send down a HCI transaction
 *
 * @param buf - data to send
 *
 * @param buflen - length of data
 *
 * @return True
 */
bool hydra_uart_hif_protocol_send(unsigned char *buf, unsigned int buflen, unsigned char chan, struct hydra_uart_hif *uhif)
{
	struct bcsp_msg_structure msg;

	msg.buf = os_alloc(buflen);
	if (msg.buf) {
		memcpy(msg.buf, buf, buflen);
		msg.buflen = buflen;
		msg.chan = chan;
		msg.dex = 0;
		if (CsrAbcspMsgSend(&msg, chan, 1, &uhif->CsrAbcspInstanceData)) /* TRANSPORT_CHANNEL_HCI = 5 (HCI) */
			return true;
		else
			os_free(msg.buf);
	}
	return false;
}
/**
 * Find the channel from the queue's conid
 *
 * @param conid - queue's conid
 *
 * @return transport channel
 */
unsigned char find_bcsp_channel_from_conid(unsigned short conid)
{
	switch (conid) {
	case CONID_BLUETOOTH_HCI_CMD_EVT:
		return TRANSPORT_CHANNEL_HCI;
	case CONID_BLUETOOTH_HCI_ACL:
		return TRANSPORT_CHANNEL_ACL;
	case CONID_BLUETOOTH_HCI_SCO:
		return TRANSPORT_CHANNEL_SCO;
	case CONID_BLUETOOTH_HCI_VENDOR:
		return TRANSPORT_CHANNEL_VENDOR;
	case CONID_BLUETOOTH_HCI_BCCMD:
		return TRANSPORT_CHANNEL_BCCMD;
	case CONID_BLUETOOTH_HCI_HQ:
		return TRANSPORT_CHANNEL_HQ;
	case CONID_BLUETOOTH_HCI_DM:
		return TRANSPORT_CHANNEL_DM;
	case CONID_BLUETOOTH_HCI_L2CAP:
		return TRANSPORT_CHANNEL_L2CAP;
	case CONID_BLUETOOTH_HCI_RFCOMM:
		return TRANSPORT_CHANNEL_RFCOMM;
	case CONID_BLUETOOTH_HCI_SDP:
		return TRANSPORT_CHANNEL_SDP;
	case CONID_BLUETOOTH_HCI_DFU:
		return TRANSPORT_CHANNEL_DFU;
	case CONID_BLUETOOTH_HCI_VM:
		return TRANSPORT_CHANNEL_VM;
	default:
		return TRANSPORT_CHANNEL_HCI;
	}
}

/**
 * Start sending down next packet from the Tx-MBUF-queue
 *
 * @param uhif - hydra_uart_hif context
 *
 * @note hif->lock must be held.
 *
 * @return 0 = success failre otherwise
 */
int start_next_packet(struct hydra_uart_hif *uhif)
{
	struct os_list_node *head = NULL;
	struct tx_mbuf_node *tx_node = NULL;
	int                 ret = 0;
	os_int_status_t     intsave;

	os_spinlock_lock_intsave(&uhif->read_spin_lock, &intsave);
	if (uhif->already_writing == false && !os_list_empty(&uhif->tx_mbuf_list)) {
		head = NULL;
		head = os_list_head(&uhif->tx_mbuf_list);
		if (head != NULL) {
			tx_node = (struct tx_mbuf_node *)head;
			os_list_del(&tx_node->node);
			os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
			if (hydra_uart_hif_protocol_send((unsigned char *)tx_node->mbuf->data, tx_node->mbuf->length, tx_node->chan, uhif)) {
				hydra_hif_complete(tx_node->hif, tx_node->mbuf, HYDRA_MBUF_STATUS_OK);
				os_free(tx_node);
				ret = 0;
			} else {
				uhif->already_writing = true;
				os_spinlock_lock_intsave(&uhif->read_spin_lock, &intsave);
				os_list_add_head(&uhif->tx_mbuf_list, &tx_node->node);
				os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
				ret = 1;
			}
		} else
			os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
	} else
		os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
	return ret;
}

/**
 * Performe a Tx or Rx
 *
 * @param hif - hydra framework's this hif context
 *
 * @param q - hydra framework's mapped queues
 *
 * @param mbuf - buffer structure that hold data
 *
 * @return Success or failure
 */
bool uart_hif_enqueue(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf)
{
	struct os_list_node   *head = NULL;
	struct recv_msg_node  *rx_node = NULL;
	struct recv_mbuf_node *mbuf_node = NULL;
	struct os_list        *msg_list;
	struct os_list        *mbuf_list;
	int                   current_q = 0;
	struct hydra_uart_hif *uhif = q->service->hif_data;
	bool                  ret = true;
	unsigned char         chan = 0;
	struct tx_mbuf_node   *tx_node = NULL;

	chan = find_bcsp_channel_from_conid(mbuf->q->conid);
	if (q->direction == HYDRA_Q_FROM_HOST) {
		/* We queue the mbufs here, since each "write" takes time to complete, will will notify the sender later */
		tx_node = os_alloc(sizeof(struct tx_mbuf_node));
		if (tx_node) {
			tx_node->mbuf = mbuf;
			tx_node->hif = q->hif;
			tx_node->chan = chan;
			tx_node->q = q;
			os_list_add_tail(&uhif->tx_mbuf_list, &tx_node->node);
			/* Protect the reader thread and enqueue thread from simultaneous TX.
			 * hif->lock already held
			 */
			start_next_packet(uhif);
		} else {
			os_trace_err("UARTHIF:SEND FAILED\n");
			hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_FAILED);
			ret = false;
		}
	} else {
		/* in reality, the BCSP delivers a higher layer msg by repeatedly quering UART
		 * and that msg will be copied into the mbuf */
		ret = true;
		switch (chan) {
		case TRANSPORT_CHANNEL_HCI:
			msg_list = &uhif->hci_list;
			mbuf_list = &uhif->hci_mbuf_list;
			current_q = uhif->hci_q;
			break;
		case TRANSPORT_CHANNEL_ACL:
			msg_list = &uhif->acl_list;
			mbuf_list = &uhif->acl_mbuf_list;
			current_q = uhif->acl_q;
			break;
		case TRANSPORT_CHANNEL_SCO:
			msg_list = &uhif->sco_list;
			mbuf_list = &uhif->sco_mbuf_list;
			current_q = uhif->sco_q;
			break;
		case TRANSPORT_CHANNEL_VENDOR:
			msg_list = &uhif->vendor_list;
			mbuf_list = &uhif->vendor_mbuf_list;
			current_q = uhif->vendor_q;
			break;
		case TRANSPORT_CHANNEL_BCCMD:
			msg_list = &uhif->bccmd_list;
			mbuf_list = &uhif->bccmd_mbuf_list;
			current_q = uhif->bccmd_q;
			break;
		case TRANSPORT_CHANNEL_HQ:
			msg_list = &uhif->hq_list;
			mbuf_list = &uhif->hq_mbuf_list;
			current_q = uhif->hq_q;
			break;
		case TRANSPORT_CHANNEL_DM:
			msg_list = &uhif->dm_list;
			mbuf_list = &uhif->dm_mbuf_list;
			current_q = uhif->dm_q;
			break;
		case TRANSPORT_CHANNEL_L2CAP:
			msg_list = &uhif->l2cap_list;
			mbuf_list = &uhif->l2cap_mbuf_list;
			current_q = uhif->l2cap_q;
			break;
		case TRANSPORT_CHANNEL_RFCOMM:
			msg_list = &uhif->rfcomm_list;
			mbuf_list = &uhif->rfcomm_mbuf_list;
			current_q = uhif->rfcomm_q;
			break;
		case TRANSPORT_CHANNEL_SDP:
			msg_list = &uhif->sdp_list;
			mbuf_list = &uhif->sdp_mbuf_list;
			current_q = uhif->sdp_q;
			break;
		case TRANSPORT_CHANNEL_DFU:
			msg_list = &uhif->dfu_list;
			mbuf_list = &uhif->dfu_mbuf_list;
			current_q = uhif->dfu_q;
			break;
		case TRANSPORT_CHANNEL_VM:
			msg_list = &uhif->vm_list;
			mbuf_list = &uhif->vm_mbuf_list;
			current_q = uhif->vm_q;
			break;
		default:
			hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_OK);
			ret = false;
			return true;
		}
		if (!os_list_empty(msg_list)) {
			head = os_list_head(msg_list);
			if (head != NULL) {
				rx_node = (struct recv_msg_node *)head;
				os_list_del(&rx_node->node);
				memcpy(mbuf->data, rx_node->msg, rx_node->len);
				hydra_mbuf_put(mbuf, rx_node->len);
				hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_OK);
				os_free(rx_node->msg);
				os_free(rx_node);
			}
		} else if (mbuf_list != NULL) {
			mbuf_node = os_alloc(sizeof(struct recv_mbuf_node));
			if (mbuf_node) {
				/* setup this node to be inserted */
				mbuf_node->len = mbuf->length;
				mbuf_node->mbuf = mbuf;
				mbuf_node->hif = q->hif;
				os_list_add_tail(mbuf_list, &mbuf_node->node);
			}
		} else
			hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_FAILED);
	}
	return true;
}
/**
 * Cancel routine
 *
 * @param hydra hif,  Rx or Tx queue, data in the mbuf
 *
 * @return Success or failure
 */
bool uart_hif_cancel(struct hydra_hif *hif, struct hydra_q *q, struct hydra_mbuf *mbuf, enum hydra_mbuf_status status)
{
	os_trace_dbg("%s\n", __func__);
	return true;
}
/**
 * Request hif to map it's queues to that of hydra
 *
 * @param hydra hif, Rx or Tx queue
 *
 * @return Success-0
 */
int uart_hif_map_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct hydra_uart_hif *uhif = q->service->hif_data;

	os_trace_dbg("%s", __func__);
	q->enqueue = uart_hif_enqueue;
	q->cancel = uart_hif_cancel;
	q->hif_data = uhif;
	return 0;
}
void remove_node(struct os_list_node *node, void *q)
{
	os_int_status_t     intsave;
	struct tx_mbuf_node *tx_node = (tx_mbuf_node *)node;

	if (tx_node->q == (struct hydra_q *)q) {
		os_spinlock_lock_intsave(&tx_node->hif->lock, &intsave);
		hydra_hif_complete(tx_node->hif, tx_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
		os_spinlock_unlock_intrestore(&tx_node->hif->lock, &intsave);
		os_list_del(&tx_node->node);
		os_free(tx_node->data);
		os_free(tx_node);
	}
}
/**
 * Request hif to unmap it's queues
 *
 * @param hydra hif, Rx or Tx queue
 *
 * @return nothing
 */
void uart_hif_unmap_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct hydra_uart_hif *this_hif = q->service->hif_data;
	struct recv_mbuf_node *mbuf_node = NULL;
	unsigned char         chan;
	struct os_list        *list = NULL;
	os_int_status_t       intsave;
	os_int_status_t       intsave1;

	os_trace_dbg("%s", __func__);
	chan = find_bcsp_channel_from_conid(q->conid);
	if (!os_list_empty(&this_hif->tx_mbuf_list))
		os_list_for_each(&this_hif->tx_mbuf_list, remove_node, q);
	os_spinlock_lock_intsave(&this_hif->rx_spin_lock, &intsave);
	if (chan == TRANSPORT_CHANNEL_HCI)
		list = &this_hif->hci_mbuf_list;

	if (chan == TRANSPORT_CHANNEL_ACL)
		list = &this_hif->acl_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_SCO)
		list = &this_hif->sco_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_VENDOR)
		list = &this_hif->vendor_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_BCCMD)
		list = &this_hif->bccmd_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_HQ)
		list = &this_hif->hq_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_DM)
		list = &this_hif->dm_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_L2CAP)
		list = &this_hif->l2cap_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_RFCOMM)
		list = &this_hif->rfcomm_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_SDP)
		list = &this_hif->sdp_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_DFU)
		list = &this_hif->dfu_mbuf_list;
	if (chan == TRANSPORT_CHANNEL_VM)
		list = &this_hif->vm_mbuf_list;
	while (!os_list_empty(list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(list);
		if (mbuf_node) {
			os_list_del(&mbuf_node->node);
			os_spinlock_unlock_intrestore(&this_hif->rx_spin_lock, &intsave);
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_spinlock_lock_intsave(&this_hif->rx_spin_lock, &intsave);
			os_free(mbuf_node);
		}
	}
	q->cancel = NULL;
	q->enqueue = NULL;
	q->hif_data = NULL;

	os_spinlock_unlock_intrestore(&this_hif->rx_spin_lock, &intsave);
}

void drain_all_lists(struct hydra_uart_hif *this_hif)
{
	os_int_status_t       intsave1;
	struct recv_mbuf_node *mbuf_node = NULL;
	struct recv_msg_node  *rx_node = NULL;
	struct tx_mbuf_node   *tx_node = NULL;

	os_trace_info("UARTHIF: Draining all lists\n");
	while (!os_list_empty(&this_hif->hci_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->hci_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->acl_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->acl_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->sco_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->sco_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->vendor_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->vendor_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->bccmd_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->bccmd_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->hq_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->hq_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->dm_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->dm_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->l2cap_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->l2cap_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->rfcomm_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->rfcomm_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->sdp_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->sdp_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->dfu_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->dfu_list);
		os_list_del(&rx_node->node);
	}
	while (!os_list_empty(&this_hif->vm_list)) {
		rx_node = (struct recv_msg_node *)os_list_head(&this_hif->vm_list);
		os_list_del(&rx_node->node);
	}
	/* We will complete the mbuf as STATUS_CANCELED as part of purging them */
	while (!os_list_empty(&this_hif->hci_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->hci_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->acl_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->acl_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->sco_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->sco_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->vendor_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->vendor_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->bccmd_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->bccmd_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->hq_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->hq_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->dm_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->dm_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->l2cap_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->l2cap_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->rfcomm_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->rfcomm_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->sdp_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->sdp_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->dfu_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->dfu_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->vm_mbuf_list)) {
		mbuf_node = (struct recv_mbuf_node *)os_list_head(&this_hif->vm_mbuf_list);
		if (mbuf_node) {
			os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
			hydra_hif_complete(mbuf_node->hif, mbuf_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
			os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
			os_list_del(&mbuf_node->node);
			os_free(mbuf_node);
		}
	}
	while (!os_list_empty(&this_hif->tx_mbuf_list)) {
		tx_node = (struct tx_mbuf_node *)os_list_head(&this_hif->tx_mbuf_list);
		os_spinlock_lock_intsave(&this_hif->hif->lock, &intsave1);
		hydra_hif_complete(tx_node->hif, tx_node->mbuf, HYDRA_MBUF_STATUS_CANCELED);
		os_spinlock_unlock_intrestore(&this_hif->hif->lock, &intsave1);
		os_list_del(&tx_node->node);
		os_free(tx_node->data);
		os_free(tx_node);
	}
}
