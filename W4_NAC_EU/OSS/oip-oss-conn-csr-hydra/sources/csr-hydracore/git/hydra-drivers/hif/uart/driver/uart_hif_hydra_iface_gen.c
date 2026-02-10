/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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


#include "uart_hif_common_gen.h"

#ifdef OS_TRACE_INCLUDE_TMH
/*This file is included for WPP trace*//*This is a generated file. For more info, MSDN WPP*/
#include "uart_hif_hydra_iface.tmh"
#endif
#include <oska/trace.h>

EXPORT_SYMBOL(uart_hif_tx_msg_q_clean);
EXPORT_SYMBOL(start_next_packet);
EXPORT_SYMBOL(uart_proto_init);
EXPORT_SYMBOL(uart_proto_exit);
EXPORT_SYMBOL(uart_hif_read_complete);
EXPORT_SYMBOL(UartDrv_Tx);

static struct uart_proto *u_prot[UART_MAX_PROTO];

int uart_hif_default_init(struct hydra_uart_hif *uhif)
{
    uhif->CsrUartInstanceData = (void *)uhif;
    return 0;
}


void uart_hif_default_exit(struct hydra_uart_hif *uhif)
{
    uhif->CsrUartInstanceData = NULL;
}


uint32_t uart_hif_default_TxMsgSend(unsigned char *buf, unsigned int buflen, unsigned char chan, void *InstanceData)
{
    int numSent;

    if(UartDrv_Tx(buf, buflen, &numSent, (struct hydra_uart_hif *)InstanceData))
        return 1;
    else
        return 0;
}

uint32_t uart_hif_RxBytesDeliver(unsigned char *buf, unsigned int len, void *InstanceData)
{
    unsigned int bytesConsumed;
    bytesConsumed = uart_hif_read_complete(buf, len, 1, (struct hydra_uart_hif *)InstanceData);
    return bytesConsumed;
}

static struct uart_proto no_proto = {
    .id             = NO_PROTO,
    .init           = uart_hif_default_init,
    .exit           = uart_hif_default_exit,
    .TxMsgSend      = uart_hif_default_TxMsgSend,
    .RxBytesDeliver = uart_hif_RxBytesDeliver,
};

/**
 * Find the conid from the channel
 *
 * @param chan - channel
 *
 * @return queue's conid
 */
unsigned short find_conid_from_channel(unsigned char chan)
{
    switch(chan)
    {
    case TRANSPORT_CHANNEL_HCI:
        return CONID_BLUETOOTH_HCI_CMD_EVT;
    case TRANSPORT_CHANNEL_ACL:
        return CONID_BLUETOOTH_HCI_ACL;
    case TRANSPORT_CHANNEL_SCO:
        return CONID_BLUETOOTH_HCI_SCO;
    case TRANSPORT_CHANNEL_VENDOR:
        return CONID_BLUETOOTH_HCI_VENDOR;
    case TRANSPORT_CHANNEL_BCCMD:
        return CONID_BLUETOOTH_HCI_BCCMD;
    case TRANSPORT_CHANNEL_HQ:
        return CONID_BLUETOOTH_HCI_HQ;
    case TRANSPORT_CHANNEL_DM:
        return CONID_BLUETOOTH_HCI_DM;
    case TRANSPORT_CHANNEL_L2CAP:
        return CONID_BLUETOOTH_HCI_L2CAP;
    case TRANSPORT_CHANNEL_RFCOMM:
        return CONID_BLUETOOTH_HCI_RFCOMM;
    case TRANSPORT_CHANNEL_SDP:
        return CONID_BLUETOOTH_HCI_SDP;
    case TRANSPORT_CHANNEL_DFU:
        return CONID_BLUETOOTH_HCI_DFU;
    case TRANSPORT_CHANNEL_VM:
        return CONID_BLUETOOTH_HCI_VM;
    default: return TRANSPORT_CHANNEL_HCI;
    }
}

/**
 * Find the channel from the queue's conid
 *
 * @param conid - queue's conid
 *
 * @return transport channel
 */
unsigned char find_channel_from_conid(unsigned short conid)
{
    switch(conid)
    {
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
    default: return TRANSPORT_CHANNEL_HCI;
    }
}

/**
 * Find the correct hard queue for a received packet.
 *
 * @param chan   - channel
 * @param header - uart hif context
 */
static struct hydra_uart_q *find_to_host_queue_by_channel(unsigned char chan, struct hydra_uart_hif *uhif)
{
    /* Temporary */
    struct hydra_uart_q *hard_q = NULL, *found = NULL;
    struct os_list_node *node = NULL;
    unsigned short conid;

    if (uhif->proto->id == NO_PROTO) {

       /* REVISIT: Picks 1st queue in the list */
        node = os_list_head(&uhif->hard_qs);

        if (node != os_list_end(&uhif->hard_qs))
            hard_q = (struct hydra_uart_q *)node;

    } else {

        conid = find_conid_from_channel(chan);

        for (node = os_list_head(&uhif->hard_qs); node != os_list_end(&uhif->hard_qs);
             node = node->next) {
            hard_q = (struct hydra_uart_q *)node;

            if (hard_q->q->direction == HYDRA_Q_TO_HOST) {
                if (hard_q->q->conid == conid) {
                    found = hard_q;
                    break;
                }
            }
        }
    }

    return hard_q;

}

static void remove_node(struct os_list_node* node,void* q)
{
    os_int_status_t intsave;
    struct tx_mbuf_node *tx_node = (tx_mbuf_node*)node;

    if (tx_node->q == (struct hydra_q*)q) {

         os_spinlock_lock_intsave(&tx_node->hif->lock,&intsave);
        hydra_hif_complete(tx_node->hif, tx_node->mbuf,
                                    HYDRA_MBUF_STATUS_CANCELED);
         os_spinlock_unlock_intrestore(&tx_node->hif->lock,&intsave);

        os_list_del(&tx_node->node);
        os_free(tx_node->data);
        os_free(tx_node);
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
bool hydra_uart_hif_protocol_init(enum hydra_uart_protocol prot, struct hydra_uart_hif* uhif)
{
    if (prot < UART_MAX_PROTO) {
        if (u_prot[prot]) {
            os_trace_dbg("Protocol found with id=%d",prot);
            uhif->proto = u_prot[prot];
        } else {
            os_trace_dbg("No protocol found, using default");
            uhif->proto = &no_proto;
        }
    } else {
        os_trace_dbg("Invalid protocol, using default");
        uhif->proto = &no_proto;
    }

    if (uhif->proto->init(uhif) == 0) {
         return true;
    } else {
         return false;
    }
}

/**
 * Uninitialize a protocol
 *
 * @param uhif - uart hif context
 *
 * @return Success- true or failure false
 */
bool hydra_uart_hif_protocol_deinit(struct hydra_uart_hif *uhif)
{
    struct uart_proto *p = uhif->proto;

    if (!p) {
        os_trace_err("De-init an Unitialized protocol!!");
        return false;
    }

    p->exit(uhif);
    return true;
}

void uart_hif_tx_msg_q_clean(struct hydra_uart_hif *this_hif)
{
    struct tx_mbuf_node *tx_node = NULL;
    os_int_status_t intsave;
    os_spinlock_lock_intsave(&this_hif->read_spin_lock,&intsave);

    while (!os_list_empty(&this_hif->tx_mbuf_list)) {
        tx_node = (struct tx_mbuf_node*)os_list_head(&this_hif->tx_mbuf_list);
        os_list_del(&tx_node->node);
        os_free(tx_node->data);
        os_free(tx_node);
    }
    os_spinlock_unlock_intrestore(&this_hif->read_spin_lock,&intsave);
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
int uart_hif_read_complete(unsigned char* buf, unsigned int length, unsigned char chan, struct hydra_uart_hif *uhif)
{
    struct recv_msg_node *rx_node = NULL;
    struct hydra_mbuf *dst;
    struct hydra_uart_q *hard_q;
     os_int_status_t intsave;

    if (uhif == NULL || buf == NULL) {
	os_trace_err("%s NULL pointers passed \n", __FUNCTION__);
	return 0;
    }

    if (uhif->uart_higher_msg_delivered == false) {
        uhif->uart_higher_msg_delivered = true;
        uhif->already_writing = false;
    }

    hard_q = find_to_host_queue_by_channel(chan, uhif);
    if (hard_q == NULL) {
        os_trace_dbg("%s No queue found Dropping packet len=%d\n", __FUNCTION__, length);
        return length;
    }
	os_spinlock_lock_intsave(&uhif->hif->lock, &intsave);
    dst = hydra_q_dequeue(hard_q->q);
	os_spinlock_unlock_intrestore(&uhif->hif->lock, &intsave);
    /* os_trace_info("UART: %s %d/%04x %s", __FUNCTION__,
                    hard_q->q->service->sid, hard_q->q->conid, hydra_q_dir_string(hard_q->q)); */

    if (dst == NULL) {
        /* No MBUF queued store in pending list of queue*/
        rx_node = os_alloc(sizeof(struct recv_msg_node));
	if (!rx_node) {
		os_trace_err("%s No memory to store received msg \n", __FUNCTION__);
		return 0;
	}
        rx_node->msg  = os_alloc(length);
	if (!rx_node->msg) {
	    os_trace_err("%s No memory to store received data \n", __FUNCTION__);
            os_free(rx_node);
	    return 0;
	}

        memcpy(rx_node->msg, buf, length);
        rx_node->len = length;
		os_spinlock_lock_intsave(&uhif->recv_buff_spin_lock, &intsave);
        os_list_add_tail(&hard_q->pending_recv_msg_node, &rx_node->node);
		os_spinlock_unlock_intrestore(&uhif->recv_buff_spin_lock, &intsave);

    } else {

        memcpy(dst->data, buf, length);
        hydra_mbuf_put(dst, length);

        os_spinlock_lock_intsave(&uhif->hif->lock, &intsave);
        hydra_hif_complete(hard_q->q->hif, dst, HYDRA_MBUF_STATUS_OK);
        os_spinlock_unlock_intrestore(&uhif->hif->lock, &intsave);
    }

    return length;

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
bool hydra_uart_hif_protocol_send(unsigned char* buf, unsigned int buflen,unsigned char chan, struct hydra_uart_hif *uhif)
{
    if(uhif->proto->TxMsgSend(buf, buflen, chan, uhif->CsrUartInstanceData))
        return true;
    else
        return false;
}

/**
 * Initialize locks and flags
 *
 * @param hif context
 *
 * @return void
 */
static void uarthif_init_all_mutices_locks_and_flags(struct hydra_uart_hif *uhif)
{
    os_list_init(&uhif->tx_mbuf_list);
    os_list_init(&uhif->hard_qs);
    os_mutex_init(&uhif->read_mutex);

    os_spinlock_init(&uhif->read_spin_lock);
	os_spinlock_init(&uhif->recv_buff_spin_lock);

    uhif->run = true;
    uhif->uart_running = false;
    uhif->already_writing = false;
}

/**
 * Start sending down next packet from the Tx-MBUF-queue
 *
 * @param uhif - hydra_uart_hif context
 *
 * @return 0 = success failre otherwise
 */
int start_next_packet(struct hydra_uart_hif *uhif)
{
    struct os_list_node *head = NULL;
    struct tx_mbuf_node *tx_node = NULL;
    int ret = 0;
    os_int_status_t intsave;

    os_spinlock_lock_intsave(&uhif->read_spin_lock, &intsave);

    if (!os_list_empty(&uhif->tx_mbuf_list)) {
        head = NULL;
        head = os_list_head(&uhif->tx_mbuf_list);

        if(head != NULL ){
            tx_node = (struct tx_mbuf_node*)head;
            os_list_del(&tx_node->node);

            os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);

            if(hydra_uart_hif_protocol_send((unsigned char*)tx_node->mbuf->data, tx_node->mbuf->length, tx_node->chan, uhif)){
                hydra_hif_complete(tx_node->hif, tx_node->mbuf, HYDRA_MBUF_STATUS_OK);
                os_free(tx_node);
                ret = 0;
            } else {
                uhif->already_writing = true;

				hydra_hif_complete(tx_node->hif, tx_node->mbuf, HYDRA_MBUF_STATUS_FAILED);
				os_free(tx_node);
				os_trace_dbg("Start_Next_Pkt::Failed sending mbuf********");
                ret = 1;
            }

        } else {
            os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
        }

    } else {
        os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
    }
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
    struct tx_mbuf_node *tx_node = NULL;
    struct recv_msg_node *rx_node = NULL;
    struct os_list_node *head = NULL;
    struct hydra_uart_hif *uhif = q->service->hif_data;
    struct hydra_uart_q *hard_q = q->hif_data;
    unsigned char chan = 0;
    bool ret = true;
	os_int_status_t intsave;

    if (uhif->proto->id != NO_PROTO)
        chan = find_channel_from_conid(mbuf->q->conid);

    if (q->direction == HYDRA_Q_FROM_HOST) {
        /* We queue the mbufs here, since each "write" takes time to
         * complete, will will notify the sender later
         */
        tx_node = os_alloc(sizeof(struct tx_mbuf_node));

        if (tx_node) {
            tx_node->mbuf = mbuf;
            tx_node->hif = q->hif;
            tx_node->chan = chan;
            tx_node->q = q;
			os_spinlock_lock_intsave(&uhif->read_spin_lock, &intsave);
            os_list_add_tail(&uhif->tx_mbuf_list, &tx_node->node);
			os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);
            start_next_packet(uhif);
        } else {
            os_trace_err("UARTHIF:SEND FAILED\n");
            hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_FAILED);
            ret = false;
        }

    } else {
        /* See if there is a pending to-host request. */
        head = os_list_head(&hard_q->pending_recv_msg_node);

        if (head != os_list_end(&hard_q->pending_recv_msg_node)) {
             rx_node = (struct recv_msg_node *)head;
             os_list_del(&rx_node->node);
             memcpy(mbuf->data, rx_node->msg, rx_node->len);
             hydra_mbuf_put(mbuf, rx_node->len);
             hydra_hif_complete(q->hif, mbuf, HYDRA_MBUF_STATUS_OK);
             os_free(rx_node->msg);
             os_free(rx_node);
        } else {
             return false;
        }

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
    struct hydra_uart_q *hard_q;

    hard_q = os_alloc(sizeof(*hard_q));
    if (hard_q == NULL) {
        return -ENOMEM;
    }

    os_trace_info("UART: map queue %d/%04x %s", q->service->sid, q->conid, hydra_q_dir_string(q));

    os_list_init(&hard_q->pending_recv_msg_node);

    hard_q->q = q;
    os_list_add_tail(&uhif->hard_qs, &hard_q->node);

    q->enqueue = uart_hif_enqueue;
    q->cancel = uart_hif_cancel;
    q->hif_data = hard_q;

    return 0;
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
    struct hydra_uart_q *hard_q = q->hif_data;
    struct hydra_uart_hif *uhif = q->service->hif_data;
    struct recv_msg_node *rx_node;
	os_int_status_t intsave;

    os_trace_info("UART: unmap queue %d/%04x %s", q->service->sid, q->conid, hydra_q_dir_string(q));

	os_spinlock_lock_intsave(&uhif->read_spin_lock, &intsave);
    if (!os_list_empty(&uhif->tx_mbuf_list)) {
        os_list_for_each(&uhif->tx_mbuf_list, remove_node, q);
    }
	os_spinlock_unlock_intrestore(&uhif->read_spin_lock, &intsave);

    while (!os_list_empty(&hard_q->pending_recv_msg_node)) {
        rx_node = (struct recv_msg_node *)os_list_head(&hard_q->pending_recv_msg_node);
        os_list_del(&rx_node->node);
        os_free(rx_node);
    }

    os_list_del(&hard_q->node);
    os_free(hard_q);

    q->cancel = NULL;
    q->enqueue = NULL;
    q->hif_data = NULL;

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
int uart_hif_setup(struct hydra_hif* hif, struct hydra_service* service, const uint8_t* hif_info, size_t hif_info_len)
{

    struct hydra_uart_hif *uhif = hif->drv_data;
    struct termios_common term;
    struct uart_hif_config_data configdata;
    bool result;
    int ret = -1;

    os_trace_dbg("%s",__FUNCTION__);

    service->hif_data = (void*)uhif;
    uhif->bt_service = service;
    /* If we want to set name of the com port to be opened,
     * then we should call configure before start as below
     */
    configdata.ctl_code = IOCTL_UHIF_NAME_OF_THE_PORT;
    configdata.length = DEFAULT_PORT_NAME_LEN;
    configdata.data = os_alloc(sizeof(struct termios_common));
    memcpy(configdata.data, DEFAULT_PORT_NAME, DEFAULT_PORT_NAME_LEN);

    result = UartDrv_Configure(uhif, &configdata);

    if (uhif->tty == NULL || configdata.data == NULL) {
        return ret;
    }

    if (result) {
        result = UartDrv_Start(uhif);

        if (result) {
            /* Set the flags we need to monitor the states */
            uarthif_init_all_mutices_locks_and_flags(uhif);

            /* This is no more request to configure the port name */
            configdata.ctl_code = IOCTL_UHIF_PORT_CONFIGURATIONS;
            memset(&term,0,sizeof(struct termios_common));

            if (hif_info == NULL) {
                term.c_cflag |= BAUD115_2K|PARITY_ENABLE|CS_MASK8|ENABLE_RECEIVER|IGNORE_MODEM_CONTROL;
            } else {
                /* Apparently hif_info will never be null. But for now,
                 * we hardcode values anyway since the interface design
                 * is not frozen
                 */
                term.c_cflag |= BAUD115_2K|PARITY_ENABLE|CS_MASK8|ENABLE_RECEIVER|IGNORE_MODEM_CONTROL;
            }

            memcpy(configdata.data, &term, sizeof(struct termios_common));
            result = UartDrv_Configure(uhif, &configdata);

            if (result) {
                if(hydra_uart_hif_protocol_init(UART_PROTO,uhif)){
                    UartDrv_StartReader(uhif);
                    uhif->run = true;
                    uhif->uart_running = true;
                } else {
                    result = false;
                }
            }
       }
       os_free(configdata.data);
    }

    if (result) {
        ret = 0;
    }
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
    os_trace_dbg("%s",__FUNCTION__);

    if(hif->drv_data == NULL){
        return;
    }

    /* drain_all_lists(uhif); */

    UartDrv_Stop(uhif);

    /* De-initialize protocol after stopping reader/writer threads */
    hydra_uart_hif_protocol_deinit(uhif);

    uhif->uart_running = false;
    uhif->uart_higher_msg_delivered = false;

    /* Destroy the infrastructure elements */
    os_spinlock_destroy(&uhif->read_spin_lock);
	os_spinlock_destroy(&uhif->recv_buff_spin_lock);
    os_mutex_destroy(&uhif->read_mutex);

}


/**
 * Register a protocol with UART
 *
 * @param p - uart protocol instance
 *
 * @return Success- 0 or failure non-0
 */
int uart_proto_init(struct uart_proto *p)
{
    os_trace_info("UART: Register protocol");
    if(p->id > UART_MAX_PROTO)
        return -EINVAL;
    else
        u_prot[p->id] = p;

    return 0;
}

/**
 * Unregister a protocol with UART
 *
 * @param p - uart protocol instance
 *
 * @return Success- 0 or failure non-0
 */
int uart_proto_exit(struct uart_proto *p)
{
    os_trace_info("UART: Unregister protocol");
    if(p->id > UART_MAX_PROTO)
        return -EINVAL;
    else
        u_prot[p->id] = NULL;

    return 0;
}
