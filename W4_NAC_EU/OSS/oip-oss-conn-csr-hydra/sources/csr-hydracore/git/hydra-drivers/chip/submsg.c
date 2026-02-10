/*
 * Hydra driver -- Submsg layer.
 *
 * Copyright (c) 2015 The Linux Foundation. All rights reserved.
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
#include <hydra/service_driver.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/debugif.h>
#include <hydra/submsg.h>
#include <hydra/vmlookup.h>
#include <oska/trace.h>
#include <oska/mutex.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "submsg.tmh"
#endif


void add_trb_hdr(		struct hydra_mbuf *mbuf,
	uint8_t              src_addr,
	uint8_t              src_port,
	uint8_t              dst_addr,
	uint8_t              dst_port,
	uint8_t			offset);

#define NOTIFY_RX	1
#define NOTIFY_TX	0
#define WRITE_REQ	1
#define READ_REQ	0
#define DEFER_PROCESSING 1
#define PROCESSED_NOW 1
//forward decl
static void Handle_sup_Submsg(struct hydra_mbuf *mbuf,struct hydra_mbuf **rsp);
uint8_t GetAppID(void);
struct hydra_mbuf * prepare_trb_packets(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count);
void Add_trb_pkt_hdr(uint8_t id, uint8_t src,uint8_t dest,uint8_t opcode,uint8_t subopcode,uint8_t *buf,uint16_t Datasize,uint8_t tag);
int updateWriteAddress(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link);
void hydra_submsg_to_host_complete(struct hydra_mbuf *mbuf);
uint32_t hydra_submsg_get_phy_addr(struct hydra_mbuf *rxmbuf);
uint16_t hydra_submsg_get_validity_window(struct hydra_mbuf *rxmbuf);
uint16_t hydra_submsg_get_page_offset(struct hydra_mbuf *rxmbuf);
void hydra_update_state_n_notify(struct hydra_isp_network *isp_network,struct hydra_mbuf *mbuf,
									TRB_STATE cur_state, TRB_STATE prev_state,uint8_t flag,uint8_t defer);
void hydra_update_state_n_notify_tx(struct hydra_isp_network *isp_network,struct hydra_mbuf *mbuf,
									TRB_STATE cur_state, TRB_STATE prev_state,uint8_t flag);
void send_vm_lookup_get_offset_req(struct hydra_mbuf *mbuf, uint8_t ssid, uint8_t handle, uint8_t tag,uint8_t rd_or_wr,uint32_t buffer_offset);
void send_vm_lookup_get_no_offset_req(struct hydra_mbuf *mbuf, uint8_t ssid, uint8_t handle, uint8_t tag,uint8_t rd_or_wr);

struct hydra_mbuf * prepare_trb_packets_tx(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count);
void if_not_already_defered_then_ack(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf);
struct hydra_mbuf* prepare_trb_packets_rx(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count);

//global event required for Tx buffers
os_event_t 				g_submsg_tx_event;
os_event_t 				g_submsg_rx_event;
#if defined(linux)
static DEFINE_MUTEX(submsg_trbmutex);
static unsigned char submsg_trbmutex_rx_flag = 0x0;
#endif
struct hydra_mbuf *g_rx_mbuf=NULL;
/*temporary solution*/
uint8_t g_tag=0;
uint8_t rx_offset=0,rx1_offset=0;

struct defer_mbuf{
	struct os_list_node          node;
	struct hydra_mbuf* mbuf;
};
/*This function checks if this mbuf is in list of deferred mbufs, deffered mbuf are like packets received in middle of some other state machine and
that cannot be processed immediatly. e.g. 9.3 asynchronous pkt received in middle of VMlOOKUP for test Tunnel req*/
int check_if_deferred_mbuf(struct hydra_isp_network *isp_network, struct hydra_mbuf *mbuf)
{
	struct defer_mbuf* lmbuf=NULL;
	struct os_list_node *node;
	struct os_list *deffered_lst;
	int status =1;

	deffered_lst = &isp_network->submsg.deferred_mbuf_list;
	if(deffered_lst) {
		/* call isp_received for the matching isp client */
		for (node = os_list_head(deffered_lst); node != os_list_end(deffered_lst); node = node->next) {
			lmbuf = (struct defer_mbuf*)node;
			if (lmbuf->mbuf == mbuf) {
				os_trace_info("hydra: %s found defered mbuf  ", __func__);
				return 0;
			}
			else
			{
				os_trace_info("hydra: %s defferee pkts 0x%llx found defered mbuf ", __func__,(uint64_t)lmbuf->mbuf);

			}
		}
	}
	else
	{
		os_trace_info("hydra: %s NOT found ", __func__);

	}
	return status;
}

int delete_deferred_mbuf(struct hydra_isp_network *isp_network, struct hydra_mbuf *mbuf)
{
	struct defer_mbuf* lmbuf=NULL;
	struct os_list_node *node;
	struct os_list *deffered_lst;
	int status =1;

	deffered_lst = &isp_network->submsg.deferred_mbuf_list;
	if(deffered_lst) {
		/* call isp_received for the matching isp client */
		for (node = os_list_head(deffered_lst); node != os_list_end(deffered_lst); node = node->next) {
			lmbuf = (struct defer_mbuf*)node;
			if (lmbuf->mbuf == mbuf) {
				os_list_del(&lmbuf->node);
				os_free(lmbuf);
				os_trace_info("hydra: %s delete defered mbuf ", __func__);
				return 0;
			}
		}
	}
	return status;
}

static void hydra_submsg_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network = mbuf->priv;

	hydra_mbuf_reuse(mbuf, isp_network->submsg.to_host_seg_size);

	mbuf->complete = hydra_submsg_to_host_complete;

	hydra_service_enqueue(isp_network->debug_if->dummy,
               isp_network->q_pair, HYDRA_Q_TO_HOST,
               mbuf);
}

bool is_sup_submsg(struct hydra_mbuf *mbuf)
{
	/* this is trb frame , payload starts from byte 5*/
	return ((mbuf->data[5] & 0xf) == 0);/* channel zero is always for supervisory inband frame*/
}

/*hydra_submsg_to_host_complete: called for all to-host mbufs*/
 void hydra_submsg_to_host_complete(struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network = mbuf->priv;
	static int pkt_cnt =0,i=0;
	struct hydra_mbuf* tmpmbuf;

	/* Don't requeue cancelled mbufs */
	if (mbuf->status == HYDRA_MBUF_STATUS_CANCELED) {
		hydra_mbuf_free(mbuf);
		return;
	}
	os_trace_info("hydra: %s Received Pkt %d ", __func__,++pkt_cnt);

	/* If the mbuf failed, reuse it immediately. Otherwise, forward it */
	if (mbuf->status == HYDRA_MBUF_STATUS_OK) {

		/*find how many pkts are present and then break them into single trb packet chunks
		Then rx thread will be simple and looks clean*/
		for(i=0;i<(int)mbuf->length;i+=TRB_PKT_LEN)
		{
			tmpmbuf = hydra_mbuf_alloc(TRB_PKT_LEN);//;
			if(tmpmbuf)
			{
				tmpmbuf->complete = hydra_mbuf_free;
				tmpmbuf->priv = mbuf->priv;
				memcpy(tmpmbuf->data, (mbuf->data+i),TRB_PKT_LEN);
				os_list_add_tail(&isp_network->submsg.trb_rx_q, &tmpmbuf->node);
			}
			else
			{
				os_trace_info("hydra: %s mbuf alloc failed ", __func__);
				break;
			}

		}

		if(i>= (int)mbuf->length)
		{
			/*notify thread that you have queued new request*/
			os_event_raise(&isp_network->submsg.evt_rx_th, 1);/* indicate to thread we received data from TRB*/
		}

	}

	hydra_submsg_requeue_to_host_mbuf(mbuf);
}
struct hydra_submsg_link* search_for_tx_link(trb_tx_mbuf_node* tx_mbuf,struct hydra_isp_network *isp_network)
{
	struct hydra_submsg_link* link=NULL;
	struct os_list_node *node;
	struct os_list    *link_lst;

	link_lst = &isp_network->submsg.hydra_submsg_tx_list;
	if(link_lst) {
		/* call isp_received for the matching isp client */
		for (node = os_list_tail(link_lst); node != os_list_end(link_lst); node = node->next) {
			link = (struct hydra_submsg_link *)node;
			if ((link->dest_addr == tx_mbuf->dst_addr) && (link->src_addr == tx_mbuf->src_addr)&&(link->dest_port == tx_mbuf->dst_port) && (link->src_port == tx_mbuf->src_port)) {
				os_trace_info("hydra: %s found matching link ", __func__);
				return link;
			}
		}
	}
	return link;
}

struct hydra_submsg_link* get_matching_tx_link(uint8_t appid,uint8_t dst_addr,uint8_t dst_port,struct hydra_isp_network *isp_network,uint8_t type)
{
	struct hydra_submsg_link* link=NULL;
	struct os_list_node *node;
	struct os_list    *link_lst;

	link_lst = &isp_network->submsg.hydra_submsg_tx_list;
	if(link_lst) {
		/* call isp_received for the matching isp client */
		for (node = os_list_tail(link_lst); node != os_list_end(link_lst); node = node->next) {
			link = (struct hydra_submsg_link *)node;
			if (/*(link->dest_addr == dst_addr) &&(link->dest_port == dst_port) &&*/(link->link_type == type) &&(link->appid == appid)) {
				return link;
			}
		}
	}
	return link;
}

struct hydra_submsg_link* get_matching_rx_link(uint8_t appid,uint8_t dst_addr,uint8_t dst_port,struct hydra_isp_network *isp_network,uint8_t type)
{
	struct hydra_submsg_link* link=NULL;
	struct os_list_node *node;
	struct os_list    *link_lst;
	//TODO: search for matching link
	link_lst = &isp_network->submsg.hydra_submsg_rx_list;

	if(NULL != link_lst)
	{
		/* call isp_received for the matching isp client */
		for (node = os_list_tail(link_lst);
          node != os_list_end(link_lst);
          node = node->next) {
			link = (struct hydra_submsg_link *)node;

			if (/*(link->dest_addr == dst_addr) &&(link->dest_port == dst_port) &&*/(link->link_type == type) &&(link->appid == appid)) {
				return link;
			}
		}
	}

	return link;
}
/*use_available_chan: unique channel number for Rx links to be assigned by host*/
uint8_t use_available_chan(struct hydra_isp_network *isp_network)
{
	return isp_network->submsg.chan++;
}
struct hydra_submsg_link* create_new_rx_link(struct hydra_mbuf* tx_mbuf, uint8_t dir,uint8_t type)
{
	struct hydra_submsg_link* rxlink=NULL;

	/* Allocate new link */
	rxlink = (struct hydra_submsg_link *)os_alloc(sizeof(struct hydra_submsg_link ));
	if(NULL == rxlink)
	{
		os_trace_err("hydra: %s os_alloc for new link failed", __func__);
		return rxlink;
	}

	/* Save this link in list */
	rxlink->src_addr = DEBUG_SUBSYS;
	rxlink->dest_addr = APPS_SUBSYS;
	rxlink->src_port= 0x0A;
	rxlink->dest_port = 0xA;
	rxlink->dir = dir;
	rxlink->link_type = type;
	rxlink->appid = GetAppID();
	rxlink->isp_net = (struct hydra_isp_network *)tx_mbuf->priv;
	rxlink->link_status=0;
	rxlink->phy_addr = (uint32_t)INVALID_ADDR;

	/*Initialize Vmlookup related*/
	rxlink->tx_addr_index_count=0;
	rxlink->rx_addr_index_count=0;
	rxlink->total_tx_size =0;
	rxlink->total_rx_size =0;
	rxlink->rx_circular_buf_start_index = 0;
	rxlink->rx_circular_buf_end_index = 0;
	rxlink->rx_vmlookup_done_once = 0;

	return rxlink;
}
/*create_new_link: Creates & initializes new link, only used when there is no link existing between src-dest pair*/
struct hydra_submsg_link* create_new_link(trb_tx_mbuf_node* tx_mbuf, uint8_t dir,uint8_t type)
{
	struct hydra_submsg_link* txlink=NULL;

	/* Allocate new link */
	txlink = (struct hydra_submsg_link *)os_alloc(sizeof(struct hydra_submsg_link ));
	if(NULL == txlink)
	{
		os_trace_err("hydra: %s os_alloc for new link failed", __func__);
		return txlink;
	}

	/* Save this link in list */
	txlink->src_addr = tx_mbuf->src_addr;
	txlink->dest_addr = tx_mbuf->dst_addr;
	txlink->src_port= tx_mbuf->src_port;
	txlink->dest_port = tx_mbuf->dst_port;
	txlink->dir = dir;
	txlink->link_type = type;
	txlink->appid = GetAppID();
	txlink->isp_net = tx_mbuf->isp_net;
	txlink->phy_addr = (uint32_t)INVALID_ADDR;

	/*Initialize Vmlookup related*/
	txlink->tx_addr_index_count=0;
	txlink->rx_addr_index_count=0;
	txlink->total_tx_size =0;
	txlink->total_rx_size =0;
	txlink->tx_circular_buf_start_index = 0;
	txlink->tx_circular_buf_end_index = 0;
	txlink->tx_vmlookup_done_once = 0;

	if(SUBMSG_LINK_DIR_RX == dir)
	{
		//TODO: if Rx link then assign unique channel number
		txlink->channel = use_available_chan(txlink->isp_net);
	}
	txlink->link_status=0;

	return txlink;
}
/*add_to_tx_lnk_list: Adds any newly created link to list in top level structure*/
void add_to_tx_lnk_list(struct hydra_isp_network *isp_network,struct hydra_submsg_link* link)
{
	os_list_add_tail(&isp_network->submsg.hydra_submsg_tx_list, &link->node);
}
/*del_from_lnk_list: dels submsg link from list*/
void del_lnk_from_list(struct hydra_isp_network *isp_network,struct hydra_submsg_link* link)
{
	os_list_del(&link->node);
}


/*add_to_rx_lnk_list: Adds any newly created link to list in top level structure*/
void add_to_rx_lnk_list(struct hydra_isp_network *isp_network,struct hydra_submsg_link* link)
{
	os_list_add_tail(&isp_network->submsg.hydra_submsg_rx_list, &link->node);
}

/* This function updates current mode of TRB state machine, we have 2 modes DATA & SUP*/
void set_trb_mode(struct hydra_isp_network *isp_network, TRB_MODE mode)
{
	os_int_status_t istate;
	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	isp_network->submsg.trb_mode =mode;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);
}

/*This function changes state of the TRB state machine, Tx-Rx can know what they can do next*/
void change_trb_state(struct hydra_isp_network *isp_network, TRB_STATE state)
{
	os_int_status_t istate;
	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	isp_network->submsg.trb_state = state;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);
}
/*This function changes state of the TRB state machine, Tx-Rx can know what they can do next*/
void change_trb_prev_state(struct hydra_isp_network *isp_network, TRB_STATE state)
{
	os_int_status_t istate;
	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	isp_network->submsg.trb_state_prev = state;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);
}
/* This function updates current mode of TRB state machine, we have 2 modes DATA & SUP*/
TRB_MODE get_trb_mode(struct hydra_isp_network *isp_network)
{
	os_int_status_t istate;
	TRB_MODE mod;

	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	mod = isp_network->submsg.trb_mode;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);

	return mod;
}

/*This function changes state of the TRB state machine, Tx-Rx can know what they can do next*/
TRB_STATE get_trb_state(struct hydra_isp_network *isp_network)
{
	os_int_status_t istate;
	TRB_STATE st=STATE_INVALID;

	if ( isp_network ) {
	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	st = isp_network->submsg.trb_state;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);
	}

	return st;
}

/*This function changes state of the TRB state machine, Tx-Rx can know what they can do next*/
TRB_STATE get_trb_prev_state(struct hydra_isp_network *isp_network)
{
	os_int_status_t istate;
	TRB_STATE st;

	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	st = isp_network->submsg.trb_state_prev;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);

	return st;
}
struct hydra_mbuf * get_link_estab_mbuf(uint8_t id,uint8_t  dest_addr,uint8_t dest_port,uint8_t type,uint8_t dir,uint8_t channel)
{
	struct hydra_mbuf *mbuf=NULL;
	/* allocate mbuf for outband messages */
	mbuf = hydra_mbuf_alloc(TRB_PKT_LEN);

	if (mbuf == NULL) {
		os_trace_err("hydra: %s mbuf alloc failed", __func__);
			return NULL;
		}
	/*TODO: complete??*/
	mbuf->complete=hydra_mbuf_free;
	TRB_WORD1((&mbuf->data[TRB_PACKET_OFFSET]),id,TRB_OPCODE_EXT/*op*/,DEBUG_SUBSYS,APPS_SUBSYS/*dest_addr*/) ;
	TRB_WORD2((&mbuf->data[TRB_PACKET_OFFSET]),id,EXTENDED_MSG,0);
	/*TODO: submsg header */
	SUBMSG_SET_HDR(mbuf,0/*e*/,SUBMSG_PP_SUPERVISORY,0/*channel*/,SUBMSG_SUP_PAYLOAD_LEN)/* channel 0 for supervisory*/
	SUBMSG_SET_PAYLOAD_CMD(mbuf,TEST_TUNNEL_PORT,channel,type,dir,SUBMSG_SUPER_ESTABLISH_REQ)/*channel will be allocated by subsys if set to 0*/

	SUBMSG_SET_PAYLOAD_BUFF_HANDLE(mbuf, 0)
	SUBMSG_SET_PAYLOAD_BUFF_SIZE(mbuf,0)

#if 0
	printk("In %s() write --->\n",__func__);
	for (i=0; i<16; i++)
		printk("0x%.2x ",*((u8 *)mbuf->data + i));
#endif
	return mbuf;
}


struct hydra_mbuf * get_ext_msg_rsp_mbuf(uint8_t id,uint8_t  dest_addr,uint8_t dest_port,uint8_t msgid,uint8_t tag)
{

	struct hydra_mbuf *mbuf=NULL;
	/* allocate mbuf for inband messages */
	mbuf = hydra_mbuf_alloc(TRB_PKT_LEN);

	if (mbuf == NULL) {
		os_trace_err("hydra: %s mbuf alloc failed", __func__);
			return NULL;
		}
	/*TODO: complete??*/
	mbuf->complete=hydra_mbuf_free;/* we don't want to see any status*/
	TRB_WORD1((mbuf->data+TRB_PACKET_OFFSET),id,TRB_OPCODE_EXT/*op*/,DEBUG_SUBSYS,APPS_SUBSYS/*dest_addr*/)
	TRB_WORD2((mbuf->data+TRB_PACKET_OFFSET),msgid,EXTENDED_MSG_RSP,tag) /*4 bit error status set to zero by default, 0 means successful*/

	return mbuf;
}

uint8_t is_b2_pkt(trb_tx_mbuf_node* tx_mbuf)
{
	return tx_mbuf->pkt_type;
}

bool is_trb_pkt(trb_tx_mbuf_node* tx_mbuf)
{
	return tx_mbuf->pkt_type == TRB;
}

/* establish_link: manages complete state machine until link establishment process is over*/
uint8_t establish_link(struct hydra_submsg_link* link,struct hydra_isp_network *isp_network)
{
	uint8_t	ret=0;
	struct hydra_mbuf *mbuf=NULL;
	trb_tx_mbuf_node *tx_mbuf;
	uint16_t sts=0;

	for(;;)
	{
			/*Wait for tx_busy event and wait with timeout, if times out then report error and process current pkt??*/
			/* if you receive 2 then it is error while waiting for event*/
			//if(get_trb_state(isp_network)!= IDLE)
				sts = os_event_wait_timed(&isp_network->submsg.evt_rx_busy,10000);
			//else
			//	sts = 1;/*in Linux we cannot a thread waiting on event as wake_up needs someone blocked on wait. so set sts to 1 during IDLE*/

			if(sts!=1)
			{
				os_trace_info("hydra: %s Event Timed-out Rx thread still busy cur state-%d, prev state-%d", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network));
				ret = 1;// 1 means error
				return ret;
			}
			else
			{
				if((get_trb_prev_state(isp_network) == IDLE) &&(get_trb_state(isp_network) == IDLE))
				{/* link estb begining*/
					if(link->dir == SUBMSG_LINK_DIR_TX)
						mbuf = get_link_estab_mbuf(link->appid, link->dest_addr, link->dest_port, SUBMSG_LINK_TYPE_OUT_BAND,link->dir,0);
					else
					if(link->dir == SUBMSG_LINK_DIR_RX)
						mbuf = get_link_estab_mbuf(link->appid, link->dest_addr, link->dest_port, SUBMSG_LINK_TYPE_OUT_BAND,link->dir, link->channel);
					else
						os_trace_info("hydra: %s we r here something wrong, dir is not TX/RX", __func__);

					if(NULL == mbuf)
					{
						os_trace_info("mbuf creation for OUTBAND link failed");
						os_trace_info("hydra: %s mbuf creation for OUTBAND link failed", __func__);
						/*TODO: handle error*/
						ret = 1;//error
						break;
					}
					else
					{
							/*update state & enqueue*/
							change_trb_state(isp_network,STATE_EXTD_SUP_MSG);
							link->link_status = STARTED;

							hydra_service_enqueue(isp_network->debug_if->dummy,
									isp_network->q_pair, HYDRA_Q_FROM_HOST,
									mbuf);
							link->link_status = TX_ESTAB_REQ;

							/*notify rx thread that , next 9.4 is expected*/
							os_event_raise(&isp_network->submsg.evt_tx_busy,1);
							continue;/* go wait for next event*/
					}
				}
				else
				if((get_trb_prev_state(isp_network) == STATE_EXTD_MSG_RSP) &&(get_trb_state(isp_network) == STATE_EXTD_SUP_MSG))
				{

					/* We are here means link is established successfully now we need to send 9.4*/
					os_trace_info("hydra: %s Saved Msg ID = %d Tag = %d", __func__,link->msgid,link->tag);

					mbuf = get_ext_msg_rsp_mbuf(link->appid, link->dest_addr, link->dest_port,link->msgid,link->tag);
					if(NULL == mbuf)
					{
						os_trace_err("hydra: %s mbuf creation failed !!!", __func__);
						/*TODO: handle this error condition*/
						ret = 1;
						break;
					}
					else
					{
							struct os_list    *from_host;
							/*update state & enqueue*/
							change_trb_prev_state(isp_network,STATE_EXTD_SUP_MSG);
							change_trb_state(isp_network,STATE_EXTD_MSG_RSP);

							hydra_service_enqueue(isp_network->debug_if->dummy,
									isp_network->q_pair, HYDRA_Q_FROM_HOST,
									mbuf);
							os_trace_info("hydra: %s 9.4 sent", __func__);
							/*Here we check if CFM is enqueued, it should be in the begining, this is the way we pass buffers to tx Queue from Rx queue*/

							from_host = &isp_network->submsg.trb_tx_q;
							tx_mbuf = (trb_tx_mbuf_node*)os_list_head(from_host);
							if(tx_mbuf){
								os_trace_info("hydra: %s tx_mbuf (should match to new_mbuf_node)is %llx", __func__,((uint64_t )tx_mbuf));
								if(is_trb_pkt(tx_mbuf))
								{
									os_trace_info("hydra: %s Sending CFM", __func__);
									change_trb_prev_state(isp_network,STATE_EXTD_MSG_RSP);
									change_trb_state(isp_network,STATE_EXTD_SUP_MSG);

									/*change link status to TX_ESTAB_CFM*/
									if(link->link_status == RX_ESTAB_REQ)
									{

										/*chnage link_status to RX_ESTAB_CFM*/
										link->link_status = RX_ESTAB_CFM;

										/*change state */
										change_trb_prev_state(isp_network,STATE_EXTD_MSG_RSP);
										change_trb_state(isp_network,STATE_EXTD_SUP_MSG);

										/*We have queued TRB in the begining This is CFM pkt*/
										hydra_service_enqueue(isp_network->debug_if->dummy,
										isp_network->q_pair, HYDRA_Q_FROM_HOST,
										tx_mbuf->mbuf);
									}
									else
									{
										os_trace_err("hydra: %s we should not be here bad state!!!", __func__);
										/*TODO: start exiting*/
										ret = 1;
										break;
									}

								}
							}
							else{
								//os_trace_info("Error while Sending CFM %d\n",tx_mbuf->pkt_type);

								if(link->link_status == TX_ESTAB_CFM)
								{
									os_trace_info("hydra: %s 9.4 for tx CFM pkts sent to chip", __func__);
									/*change link status to */
								}
								else
								{
									os_trace_err("hydra: %s we should not be here Bad state machine!!!", __func__);
									/*TODO: start exiting*/
									ret = 1;
									break;
								}
							}



							/*notify rx thread that , next 9.4 is expected, having it here makes sense rx thread
							will not be able to change to IDLE if no trb pkt is received*/
							os_event_raise(&isp_network->submsg.evt_tx_busy,1);

							ret = 0;//0 means success
							os_trace_info("hydra: %s Sent 9.4", __func__);
							//break;/* wait for next event*/
							/*because Rx link request from Chip is expected next , signal rx therad*/

					}
				}
				else
				if((get_trb_prev_state(isp_network) == STATE_EXTD_MSG_RSP) &&(get_trb_state(isp_network) == IDLE))
				{
					if(link->link_status == COMPLETED)
					{
						os_trace_info("hydra: %s LINK establish successful", __func__);
						change_trb_state(isp_network, IDLE);
						change_trb_prev_state(isp_network, IDLE);
						ret = 0;
						break;
					}
					else
					{
						os_trace_err("hydra: %s link estab not completed something wrong !!!", __func__);
						ret = 1;
						break;
					}
				}
				else {
					os_trace_err("hydra: %s bad state exit process", __func__);
					ret = 1;
					break;
				}
		}
	}

	return ret;
}
struct hydra_submsg_link* create_txrx_links(trb_tx_mbuf_node* tx_mbuf,struct hydra_isp_network *isp_network,uint8_t* err_no)
{
	struct hydra_submsg_link* txlink=NULL;
	//struct hydra_mbuf * trb_pkts;
	uint8_t ret=0;

	txlink = create_new_link(tx_mbuf, SUBMSG_LINK_DIR_TX,SUBMSG_LINK_TYPE_OUT_BAND);

	if(NULL == txlink)
	{
		os_trace_err("hydra: %s link object create  failed", __func__);
		*err_no = 1;//link creation failed
		return NULL;
	}

	//TODO:Add this link to list & and save App ID also
	add_to_tx_lnk_list(isp_network,txlink);

	/* Start Link estab process */
	ret = establish_link(txlink,isp_network);
	if(ret)
	{
		os_trace_err("hydra: %s link establish failed src:%d dst:%d", __func__,tx_mbuf->src_addr,tx_mbuf->dst_addr);

		*err_no = 1;//link creation failed
		/*because link establish failed so release link resource*/
		del_lnk_from_list(isp_network,txlink);
		/*free this link*/
		os_free(txlink);

		/*TODO: free tx links here*/
		return NULL;/* return failure*/
	}
	else
	{
		os_trace_info("hydra: %s link establish passed", __func__);
	}


	return txlink;
}
struct hydra_mbuf * prepare_outband_tx_mbuf(trb_tx_mbuf_node* tx_mbuf, struct hydra_submsg_link* link,uint8_t tag)
{
	struct hydra_mbuf * mbuf=NULL;
	struct hydra_mbuf *trbmbuf=NULL;
	uint16_t submsg_hdr=0;

	os_trace_info("hydra: %s", __func__);
	mbuf = tx_mbuf->mbuf;
	/* Allocate total number of TRB pkts req for this mbuf*/
	trbmbuf = hydra_mbuf_alloc(TRB_PKT_LEN);//One trb pkt sz
	if(NULL == trbmbuf)
	{
		os_trace_err("hydra: %s failed to allocate mbuf !!!", __func__);
		return NULL;
	}
	else
	{
		trbmbuf->complete = hydra_mbuf_free;
	}

	Add_trb_pkt_hdr(link->appid, DEBUG_SUBSYS/*link->src*/, APPS_SUBSYS/*link->dst*/,TRB_OPCODE_EXT/*opcode*/ , EXTENDED_MSG/*subopcode*/,trbmbuf->data,0,tag);

	if((mbuf->length-EXTENDED_ISP_HDR_LEN) < 0xFF)
	{
		os_trace_info("hydra: %s packet size < 256 extended bit will not be used", __func__);
		submsg_hdr = SUBMSG_CREATE_PAYLOAD_HEADER((mbuf->length-EXTENDED_ISP_HDR_LEN),link->channel,SUBMSG_PP_ISP_FULL,0 );

		/*Now copy ISP header received from ISP to OUT_BAND message, we always receive ISP full header i.e 4 bytes*/
		trbmbuf->data[TRB_PACKET_OFFSET+4] = 0;//mbuf->data[3];
		trbmbuf->data[TRB_PACKET_OFFSET+5] = 0;//mbuf->data[2];
		trbmbuf->data[TRB_PACKET_OFFSET+6] = mbuf->data[3];//mbuf->data[1];
		trbmbuf->data[TRB_PACKET_OFFSET+7] = mbuf->data[2];//mbuf->data[0];

		/*setting extended size word to zero */
		trbmbuf->data[TRB_PACKET_OFFSET+8] = mbuf->data[1];//0;/*because size is <256*/
		trbmbuf->data[TRB_PACKET_OFFSET+9] = mbuf->data[0];//0;/*because data size is <256*/

		/*update payload header now*/
		trbmbuf->data[TRB_PACKET_OFFSET+10] = ((submsg_hdr&0xFF00)>>8);
		trbmbuf->data[TRB_PACKET_OFFSET+11] = (submsg_hdr&0xFF);


	}
	else
	{
		os_trace_info("hydra: %s packet size gerater than 256 use extended bit", __func__);
		submsg_hdr = SUBMSG_CREATE_PAYLOAD_HEADER((mbuf->length-EXTENDED_ISP_HDR_LEN)&0xFF,link->channel,SUBMSG_PP_ISP_FULL,1 );

		/*Now copy ISP header received from ISP to OUT_BAND message, we always receive ISP full header i.e 4 bytes*/
		trbmbuf->data[TRB_PACKET_OFFSET+4] =mbuf->data[3];
		trbmbuf->data[TRB_PACKET_OFFSET+5] =mbuf->data[2];
		trbmbuf->data[TRB_PACKET_OFFSET+6] =mbuf->data[1];
		trbmbuf->data[TRB_PACKET_OFFSET+7] =mbuf->data[0];

		/*setting extended size word to zero */
		trbmbuf->data[TRB_PACKET_OFFSET+8] = ((mbuf->length-EXTENDED_ISP_HDR_LEN)& 0xFF0000)>>16;//0;/*because size is <256*/
		trbmbuf->data[TRB_PACKET_OFFSET+9] = ((mbuf->length-EXTENDED_ISP_HDR_LEN)& 0xFF00)>>8;//0;/*because data size is <256*/

		/*update payload header now*/
		trbmbuf->data[TRB_PACKET_OFFSET+10] = ((submsg_hdr&0xFF00)>>8);
		trbmbuf->data[TRB_PACKET_OFFSET+11] = (submsg_hdr&0xFF);

	}

	os_trace_info("hydra: %s submsg header %x", __func__,submsg_hdr);


	return trbmbuf;
}
/**/
struct hydra_mbuf * get_vmlookup_offset_req_mbuf(struct hydra_submsg_link* link,uint8_t rd_or_wr,uint32_t offset)
{
	struct hydra_mbuf * mbuf=NULL;

	os_trace_info("hydra: %s ", __func__);
	/* Allocate total number of TRB pkts req for this mbuf*/
	mbuf = hydra_mbuf_alloc(TRB_PKT_LEN);//One trb pkt sz
	if(NULL == mbuf)
	{
		os_trace_err("hydra: %s failed to allocate vmlookup mbuf!!!", __func__);
		return NULL;
	}
	else
	{
		mbuf->complete = hydra_mbuf_free;
	}

	/*TODO:what should be the offset?*/
	send_vm_lookup_get_offset_req(mbuf, ((link->bufferHandle&0xFF00)>>8),(link->bufferHandle&0xFF)/*hanlde*/, 0/*tag*/,rd_or_wr,offset);

	return mbuf;

}
struct hydra_mbuf * get_vmlookup_req_mbuf(struct hydra_submsg_link* link,uint8_t rd_or_wr)
{
	struct hydra_mbuf * mbuf=NULL;
	//struct hydra_mbuf *trbmbuf=NULL;
	//uint16_t submsg_hdr;

	os_trace_info("hydra: %s ", __func__);
	/* Allocate total number of TRB pkts req for this mbuf*/
	mbuf = hydra_mbuf_alloc(TRB_PKT_LEN);//One trb pkt sz
	if(NULL == mbuf)
	{
		os_trace_err("hydra: %s failed to allocate vmlookup mbuf!!!", __func__);
		return NULL;
	}
	else
	{
		mbuf->complete = hydra_mbuf_free;
	}

	send_vm_lookup_get_no_offset_req(mbuf, ((link->bufferHandle&0xFF00)>>8)/*ssid*/,(link->bufferHandle&0xFF)/*hanlde*/, 0/*tag*/,rd_or_wr);


	return mbuf;

}
uint32_t get_rx_available_buf(struct hydra_submsg_link* link)
{
	uint32_t i=0,consumed=0,total=0;
	for(i=link->rx_circular_buf_start_index;i!=link->rx_circular_buf_end_index;(i= (i+1)%MAX_LOOKUP_INDEX))
	{
		total +=link->addr_rx_window[i];
		consumed +=link->rx_consumed[i];
	}

	os_trace_info("hydra: %s rx total %d consumed %d ", __func__,total,  consumed);
	os_trace_info("hydra: %s Available rx buffer=%d", __func__,(total - consumed));
	return (total - consumed);
}
uint32_t get_tx_available_buf(struct hydra_submsg_link* link)
{
	uint32_t i=0,consumed=0,total=0;
	for(i=link->tx_circular_buf_start_index;i!=link->tx_circular_buf_end_index;(i= (i+1)%MAX_LOOKUP_INDEX))
	{
		total +=link->addr_tx_window[i];
		consumed +=link->tx_consumed[i];
	}

	os_trace_info("hydra: %s tx total %d consumed %d ", __func__,total,  consumed);
	os_trace_info("hydra: %s Available tx buffer=%d", __func__,(total - consumed));
	return (total - consumed);
}
void trb_transmit_mbuf(struct hydra_submsg_link* link,trb_tx_mbuf_node* tx_mbuf,struct hydra_isp_network *isp_network,uint8_t *err_no)
{
	struct hydra_mbuf * dbg_wr_mbuf=NULL;
	uint8_t	ret=0;
	struct hydra_mbuf *mbuf;
	uint16_t sts=0;
	uint16_t pkt_cnt=0;
	uint32_t offset=0;
	uint32_t prevend=0;
	//struct hydra_submsg_link *rxlink;

	if(NULL != isp_network && NULL != link && tx_mbuf->mbuf != NULL)
	{
		os_trace_info("hydra: %s mbuf arg GOOD", __func__);
	}
	else
	{
		os_trace_err("hydra: %s mbuf arg NULL", __func__);
		return;
	}


	if((NULL == dbg_wr_mbuf) && (pkt_cnt!=0))
	{
		os_trace_err("hydra: %s failed to create b.1 pkts", __func__);
		*err_no = 1;/*1 means error*/
		return ;
	}

	link->b2_recv_count = 0;/*always reset this var before starting b1-b2 state machine*/

	/*to start with we should have set previous & current state to IDLE*/
	/*in the begining we enter state machine with both idle, at the end cur state will be IDLE and prev state will be 9.4*/


	os_trace_info("hydra: %s ", __func__);
	for(;;)
	{
			os_trace_info("hydra: %s infinite for", __func__);

			/*Wait for tx_busy event and wait with timeout, if times out then report error and process current pkt??*/
			/* if you receive 2 then it is error while waiting for event*/
			if((get_trb_state(isp_network) != IDLE)){
				sts = os_event_wait_timed(&isp_network->submsg.evt_rx_busy,RX_THREAD_TIMEOUT);
				os_trace_info("hydra: %s evt_rx_busy is set", __func__);
			}
			else{
				sts =1;
				os_trace_info("hydra: %s IDLE STATE", __func__);
			}
			if(sts!=1)
			{
				os_trace_err("hydra: %s Event Timed-out Rx thread still busy cur state %x, prev state %x", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network));
				ret = 1;// 1 means error
				*err_no = 1;
				// : added to break this loop after timeout, need to check if its proper
				break;
			}
			else
			{
				if(((get_trb_state(isp_network) == IDLE)&&(get_trb_prev_state(isp_network)== IDLE)) || \
					((get_trb_state(isp_network) == STATE_VMLOOKUP_RSP)) || \
					((get_trb_state(isp_network) == IDLE)&&(get_trb_prev_state(isp_network)== STATE_DBG_RD_RSP)) )
				{/* b.1 begining*/
					if(get_trb_state(isp_network)== IDLE)
					{
						/*1st get physical address if don't have*/
						if(!link->tx_vmlookup_done_once/*tx_addr_index_count*/) /*means we are doing VMLOOKUP for first time*/
						{
							/*allocate mbuf to get VM addr*/
							mbuf = get_vmlookup_req_mbuf(link,1/*for write req*/);

							if(NULL != mbuf)
							{
								os_trace_info("hydra: %s VMLOOKUP REQ", __func__);
								change_trb_state(isp_network,STATE_VMLOOKUP_TX_REQ);
								change_trb_prev_state(isp_network,IDLE);

                             hydra_service_enqueue(isp_network->debug_if->dummy,
										isp_network->q_pair, HYDRA_Q_FROM_HOST,
										mbuf);

								/*notify rx thread that , next series of b.2 are expected*/
								os_event_raise(&isp_network->submsg.evt_tx_busy,1);
								continue;/* again wait for next event*/

							}
							else{
								os_trace_err("hydra: %s Mbuf alloc failed", __func__);
								ret = 1;
								*err_no =1;
								break;
							}

						}
						else {
							if(get_tx_available_buf(link) < tx_mbuf->mbuf->length)
							{
								offset =0;
								if(link->tx_circular_buf_end_index == 0)
									prevend = (MAX_LOOKUP_INDEX-1);
								else
									prevend = link->tx_circular_buf_end_index - 1;
								offset = link->cur_offset_tx[prevend]+link->addr_tx_window[prevend];

								if(offset >= link->BufferSize)
									offset = 0;
								os_trace_info("hydra: %s Get VMLOOKUP offset request offset=%d...TX", __func__,offset);
								mbuf = get_vmlookup_offset_req_mbuf(link,WRITE_REQ, offset);/**/
								if(mbuf){
									hydra_update_state_n_notify_tx(isp_network,mbuf,
											STATE_VMLOOKUP_TX_REQ,IDLE,NOTIFY_RX);
									continue;
								}
								else{
									os_trace_err("hydra: %s Mbuf alloc failed", __func__);
									ret = 1;
									*err_no =1;
									break;
								}
							}
							else{
								os_trace_info("hydra: %s b1 pkts Sending..!!!", __func__);
								/*Now you would have got physical address so you should create trb pkts here*/
								hydra_mbuf_pull(tx_mbuf->mbuf, EXTENDED_ISP_HDR_LEN);
								dbg_wr_mbuf = prepare_trb_packets_tx(tx_mbuf->mbuf,link,(uint8_t)TRB_OPCODE_DEBUG,(uint8_t)DEBUG_WRITE_REQ,&pkt_cnt);
								hydra_mbuf_push(tx_mbuf->mbuf, EXTENDED_ISP_HDR_LEN);

								if(dbg_wr_mbuf)
								{
									hydra_update_state_n_notify_tx(isp_network,dbg_wr_mbuf,
												STATE_DBG_WR_REQ,IDLE,NOTIFY_RX);
									continue;
								}
								else{
									os_trace_err("hydra: %s Mbuf alloc failed", __func__);
									ret = 1;
									*err_no =1;
									break;
								}
							}
						}
					}
					else
					if(get_trb_state(isp_network)==STATE_VMLOOKUP_RSP)
					{

						if(link){

							if(get_trb_prev_state(isp_network)== STATE_VMLOOKUP_TX_REQ)
							{

								if(get_tx_available_buf(link) < tx_mbuf->mbuf->length)
								{
									offset =0;
									if(link->tx_circular_buf_end_index == 0)
										prevend = (MAX_LOOKUP_INDEX-1);
									else
										prevend = link->tx_circular_buf_end_index - 1;
									offset = link->cur_offset_tx[prevend]+link->addr_tx_window[prevend];

									if(offset >= link->BufferSize)
										offset = 0;

									os_trace_info("hydra: %s Get VMLOOKUP offset request offset=%d..TX", __func__,offset);

									mbuf = get_vmlookup_offset_req_mbuf(link,WRITE_REQ,offset);/**/

									if(mbuf){
										hydra_update_state_n_notify_tx(isp_network,mbuf,
												STATE_VMLOOKUP_TX_REQ,STATE_VMLOOKUP_RSP,NOTIFY_RX);
										continue;
									}
									else{
										os_trace_err("hydra: %s Mbuf alloc failed", __func__);
										ret = 1;
										*err_no =1;
										break;
									}
								}
								else
								{
									os_trace_info("hydra: %s b1 pkts Sending..!!!", __func__);
									/*Now you would have got physical address so you should create trb pkts here*/
									hydra_mbuf_pull(tx_mbuf->mbuf, EXTENDED_ISP_HDR_LEN);
									dbg_wr_mbuf = prepare_trb_packets_tx(tx_mbuf->mbuf,link,(uint8_t)TRB_OPCODE_DEBUG,(uint8_t)DEBUG_WRITE_REQ,&pkt_cnt);
									hydra_mbuf_push(tx_mbuf->mbuf, EXTENDED_ISP_HDR_LEN);

									if(dbg_wr_mbuf)
									{
										hydra_update_state_n_notify_tx(isp_network,dbg_wr_mbuf,
													STATE_DBG_WR_REQ,STATE_VMLOOKUP_RSP,NOTIFY_RX);
										continue;
									}
									else{
										os_trace_err("hydra: %s Mbuf alloc failed", __func__);
										ret = 1;
										*err_no =1;
										break;
									}
								}

							}
						}/*rxlink == NULL*/
						else
						{
							os_trace_info("hydra: %s RxLink is not available, bad state!!!", __func__);
							ret = 1;
							*err_no = 1;
							break;
						}
					}
				}
				else
				if((get_trb_prev_state(isp_network) == STATE_DBG_WR_REQ) &&(get_trb_state(isp_network) == STATE_DBG_WR_RSP))
				{
					os_trace_info("hydra: %s Received %d b2 responses, total expecteed 0x%x", __func__,link->b2_recv_count,pkt_cnt);
					if(link->b2_recv_count <= pkt_cnt)
					{
						//pkt_cnt -=link->b2_recv_count;
						if((pkt_cnt - link->b2_recv_count)== 0)
						{
							os_trace_info("hydra: %s b2 responses %d/%d received ", __func__,link->b2_recv_count,pkt_cnt);

							/*because all b.2s are received reset this count to 0*/
							link->b2_recv_count = 0;

							/*outband request to notify remote subsys that you wrote something*/
							mbuf = prepare_outband_tx_mbuf(tx_mbuf, link,((g_tag++)%16));

							if(NULL != mbuf)
							{
								/*update state & enqueue*/
								change_trb_state(isp_network,STATE_EXTD_MSG_REQ);/*9.3*/
								change_trb_prev_state(isp_network,STATE_DBG_WR_RSP);/*b2*/

								/*enqueue it now*/
								hydra_service_enqueue(isp_network->debug_if->dummy,
										isp_network->q_pair, HYDRA_Q_FROM_HOST,
										mbuf);

								/*notify rx thread that , next 9.4 is expected*/
								os_event_raise(&isp_network->submsg.evt_tx_busy,1);
							}
							else
							{
								os_trace_info("hydra: %s mbuf allocation failed", __func__);
								ret =1;
								*err_no = 1;
								return;
							}

							continue;
						}
						else
						{
							os_trace_info("hydra: %s b2 responses %d/%d", __func__,link->b2_recv_count,pkt_cnt);
							os_event_raise(&isp_network->submsg.evt_tx_busy,1);

							continue;
						}

					}
					else{
						os_trace_err("hydra: %s received more then expected packets rcv=%d,expect=%d", __func__,link->b2_recv_count,pkt_cnt);
					}
				}
				else
				if((get_trb_prev_state(isp_network) == STATE_EXTD_MSG_RSP) &&(get_trb_state(isp_network) == IDLE))
				{
					*err_no = 0;
					/*if we are here means we are done with state machine*/
					os_trace_info("hydra: %s b1-b2 State completed", __func__);
					break;/*swithc to IDLE and exit state machine*/
				}
				else
				{
					os_trace_info("hydra: %s i am looping here !!!", __func__);

				}
		}
	}

	return ;
}


#define HYDRA_MAX_RETRY_TX_PKT 3
/*hydra_submsg_tx_thread: Main thread where all from-host mbufs are processed*/
static void hydra_submsg_tx_thread(void *arg)
{
	struct hydra_isp_network *isp_network = arg;
	trb_tx_mbuf_node* tx_mbuf;
	struct os_list    *from_host;
	struct hydra_submsg_link* link;
	uint8_t err_no;
	uint32_t sts = 0, retry_cnt = 0;
	//struct hydra_mbuf *mbuf;

	os_trace_info("%s:%d ", __func__, __LINE__);
	if(NULL == arg) {
		os_trace_err("hydra: %s NULL argument, fail to start!! ", __func__);
		return ;
	}

	/* Initialize with Tx Queue Pointer*/
	from_host = &isp_network->submsg.trb_tx_q;

	for (;; ) {

	os_trace_info("%s:%d ", __func__, __LINE__);
		os_event_wait_interruptible(&isp_network->submsg.evt_tx_th);
		if (os_thread_should_stop(&isp_network->submsg.handle_thd_tx))
			break;
		os_trace_info("hydra: %s Tx Event!! ", __func__);

		while (!os_list_empty(from_host)) {

			os_trace_info("%s:%d ", __func__, __LINE__);
			tx_mbuf = (trb_tx_mbuf_node*)os_list_head(from_host);
			if((link = search_for_tx_link(tx_mbuf,isp_network)) == LINK_NOT_AVAILBALE) {
				os_trace_info("hydra: %s No link found, creating link... ", __func__);
				if((link = create_txrx_links(tx_mbuf,isp_network,&err_no)) != LINK_NOT_AVAILBALE) {
					os_trace_info("hydra: %s link established, now send ISP pkt... ", __func__);
					trb_transmit_mbuf(link,tx_mbuf,isp_network,&err_no);
					if(err_no != TX_SUCESSFUL) {
						os_trace_err("hydra: %s link establish failed, errnum=%d ", __func__,err_no);
						/*failed to create link so exit, return mbuf failed*/
						if(isp_network->debug_if->hif == NULL)
						{
							os_trace_err("hydra: %s debug_if->hif is NULL ", __func__);
						}
						else if(tx_mbuf->mbuf == NULL)
						{
								os_trace_err("hydra: %s mbuf is NULL ", __func__);
						}
						else
						{
							tx_mbuf->mbuf->complete(tx_mbuf->mbuf);
						}

					}
					else{
						os_trace_info("hydra: %s successfully processed mbuf!!", __func__);
						if(isp_network->debug_if->hif == NULL)
						{
							os_trace_err("hydra: %s debug_if->hif is NULL ", __func__);
						}
						else if(tx_mbuf->mbuf == NULL)
						{
								os_trace_err("hydra: %s mbuf is NULL ", __func__);
						}
						else
						{
							tx_mbuf->mbuf->complete(tx_mbuf->mbuf);
						}

					}
				}
				else {
					os_trace_err("hydra: %s Create link failed!! src=0x%x srcP=0x%x dst=0x%x dstP=0x%x ", __func__,tx_mbuf->src_addr,tx_mbuf->src_port,tx_mbuf->dst_addr,tx_mbuf->dst_port);
					os_trace_err("hydra: %s Create link failed!! errnum=0x%x ", __func__,err_no);
					/*failed to create link so exit, return mbuf failed*/

					if(isp_network->debug_if->hif == NULL)
					{
						os_trace_err("hydra: %s debug_if->hif is NULL ", __func__);
					}
					else if(tx_mbuf->mbuf == NULL)
					{
						os_trace_err("hydra: %s mbuf is NULL ", __func__);
					}
					else
					{
						tx_mbuf->mbuf->complete(tx_mbuf->mbuf);
					}
				}
			}
			else {
				os_trace_info("hydra: %s Link available ", __func__);
				if(is_b2_pkt(tx_mbuf)==TRB) {

				}
				else
				{//is_b2_pkt(tx_mbuf) != TRB
					if(get_trb_state(isp_network)!=IDLE)
					{
                   sts = os_event_wait_timed(&isp_network->submsg.evt_rx_busy,10000);
                                         if(sts!=1)
                        {
                                   retry_cnt++;
                                if(HYDRA_MAX_RETRY_TX_PKT == retry_cnt)
                                {
                                        os_trace_info("hydra: %s Event Timed-out Tx thread still busy cur state-%d, prev state-%d retry times = %d", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network),retry_cnt);
                                        os_trace_info("Max retries reached, exit loop");
                                     break;
                                }
                                else
                                {
                                      os_trace_info("hydra: %s Event Timed-out Tx thread still busy cur state-%d, prev state-%d retry times = %d", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network),retry_cnt);


                                      continue;
                                }
                             }
                   else
						{
							retry_cnt = 0;
						}
					}
                         os_trace_info("hydra: %s Link Available cur state-%d, prev state-%d ", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network));

#if defined(linux)
					mutex_lock(&submsg_trbmutex);
#endif
                         os_trace_info("hydra: %s Tx Thread acquired Sub MSg TrB Mutex", __func__);
                         change_trb_state(isp_network,IDLE);
                                   change_trb_prev_state(isp_network,IDLE);

					trb_transmit_mbuf(link,tx_mbuf,isp_network,&err_no);
#if defined(linux)
					mutex_unlock(&submsg_trbmutex);
#endif
					if(err_no != TX_SUCESSFUL) {
						os_trace_err("hydra: %s Tx failed, errnum=%d", __func__,err_no);
						/*mbuf complete with failure*/
						if(isp_network->debug_if->hif == NULL)
						{
							os_trace_err("hydra: %s debug_if->hif is NULL", __func__);
						}
						else if(tx_mbuf->mbuf == NULL)
						{
							os_trace_err("hydra: %s mbuf is NULL", __func__);
						}
						else
						{
							tx_mbuf->mbuf->complete(tx_mbuf->mbuf);
						}

					}
					else {
						os_trace_info("hydra: %s Mbuf Processed Successfully!!", __func__);
						/*successfully processed mbuf complete with successs*/
						if(isp_network->debug_if->hif == NULL)
						{
							os_trace_err("hydra: %s debug_if->hif is NULL", __func__);
						}
						else if(tx_mbuf->mbuf == NULL)
						{
							os_trace_err("hydra: %s mbuf is NULL", __func__);
						}
						else
						{
							tx_mbuf->mbuf->complete(tx_mbuf->mbuf);
						}

					}
				}
			}

			os_list_del(&tx_mbuf->node);
			os_trace_err("hydra: %s loop end", __func__);

		}
		os_trace_info("hydra: %s While loop exit !!!", __func__);
		/*
		hydra_service_enqueue(isp_network->debug_if->dummy, isp_network->q_pair, HYDRA_Q_FROM_HOST,mbuf);*/
	}
}
/*This can decode only TRB packets not every packet*/
TRB_STATE decode_pkt(struct hydra_mbuf *msg)
{
	uint8_t opcode,subopcode;

	opcode = TRB_GET_OPCODE(msg);
	subopcode = TRB_GET_SUBOPCODE(msg);

	switch(opcode)
	{
		case TRB_OPCODE_EXT:
			switch(subopcode)
			{
				case EXTENDED_MSG:
					if((GET_SUBMSG_CHAN(msg) == 0) && !(GET_SUBMSG_PROTOCOL(msg)))
					{
						return STATE_EXTD_SUP_MSG;/*SUP_9.3*/
					}
					else
					{
						return STATE_EXTD_MSG_REQ;/*9.3*/
					}
				case EXTENDED_MSG_RSP:
					return STATE_EXTD_MSG_RSP;/*9.4*/
				default:
					return STATE_INVALID;

			}
		break;
		case TRB_OPCODE_DEBUG:
			switch(subopcode)
			{
				case DEBUG_WRITE_REQ:
					return STATE_DBG_WR_REQ;/*b.1*/
				case DEBUG_WRITE_RSP:
					return STATE_DBG_WR_RSP;/*b.2*/
				case DEBUG_READ_REQ:
					return STATE_DBG_RD_REQ;/*b.3*/
				case DEBUG_READ_RSP:
					return STATE_DBG_RD_RSP;/*b.4*/
				default:
					return STATE_INVALID;
			}
		case OPCODE_VM_LOOKUP_REQUEST:
			os_trace_err("host should not receive this request somthig wrong!!!");
			return STATE_INVALID;
		break;
		case OPCODE_VM_LOOKUP_RESPONSE:
			return STATE_VMLOOKUP_RSP;
		default:
			return STATE_INVALID;
	}
	return STATE_INVALID;
}
int submsg_hdr_E_is_set(struct hydra_mbuf* mbuf)
{
	return ((mbuf->data[TRB_PACKET_OFFSET+10]&0x80)!= 0);
}
void create_isp_hdr(struct hydra_mbuf *isp_pkt,struct hydra_mbuf *mbuf_9_3)
{
	if(submsg_hdr_E_is_set(mbuf_9_3))
	{
		isp_pkt->data[0] = mbuf_9_3->data[TRB_PACKET_OFFSET+7];
		isp_pkt->data[1] = mbuf_9_3->data[6+TRB_PACKET_OFFSET];
		isp_pkt->data[2] = mbuf_9_3->data[5+TRB_PACKET_OFFSET];
		isp_pkt->data[3] = mbuf_9_3->data[TRB_PACKET_OFFSET+4];
	}
	else
	{
		isp_pkt->data[0] = mbuf_9_3->data[TRB_PACKET_OFFSET+9];
		isp_pkt->data[1] = mbuf_9_3->data[TRB_PACKET_OFFSET+8];
		isp_pkt->data[2] = mbuf_9_3->data[TRB_PACKET_OFFSET+7];
		isp_pkt->data[3] = mbuf_9_3->data[TRB_PACKET_OFFSET+6];
	}
	//hydra_mbuf_push(isp_pkt,4);/*4 is full ISP header length*/

}
int Ack_9_3(uint8_t *pkt,struct hydra_isp_network *isp_network,uint8_t dest_addr, uint8_t dest_port)
{
	//uint8_t *data;
	int status=1;
	uint8_t msg_id=0, tag=0;
	struct hydra_mbuf *mbuf=NULL;

	msg_id = (pkt[1+TRB_PACKET_OFFSET]&0xF0)>>4;
	tag = (pkt[2+TRB_PACKET_OFFSET]&0xF);

	os_trace_info("hydra: %s msg_id=%x tag=%x", __func__,msg_id,tag);

	mbuf = get_ext_msg_rsp_mbuf(0xA0,dest_addr ,dest_port ,msg_id,tag);

	if(NULL!=mbuf) {
       /*enqueue it now*/
       hydra_service_enqueue(isp_network->debug_if->dummy,
				isp_network->q_pair, HYDRA_Q_FROM_HOST,
				mbuf);
       status = 0;
	}
	else {
		os_trace_err("hydra: %s mbuf alloc failed for 9.4", __func__);
	}

	return status;

}
void defer_9_3(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	if_not_already_defered_then_ack(isp_network,rxmbuf);
}

void if_not_already_defered_then_ack(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	struct defer_mbuf *pmbuf=NULL;
	struct hydra_submsg_link* link = get_matching_tx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);

	if(check_if_deferred_mbuf(isp_network,rxmbuf)){
		/*logic to send 9.4 just once*/
		if(Ack_9_3(rxmbuf->data,isp_network,link->dest_addr,link->dest_port))
		{
			os_trace_info("hydra: %s 9.3 from chip, failed to send 9.4!!!!!!", __func__);
		}
		else{
			os_trace_info("hydra: %s 9.3 from chip, 9.4 sent", __func__);
			/*comment incrementing offset here because now took caer of processing this mbuf later*/
		}

		pmbuf = (struct defer_mbuf*)os_alloc(sizeof(struct defer_mbuf ));
		pmbuf->mbuf = rxmbuf;
		/*add to deffered mbuf list*/
		os_list_add_tail(&isp_network->submsg.deferred_mbuf_list, &pmbuf->node);
	}
	else
	{
		os_trace_info("hydra: %s 9.3 from chip, do nothing this is deffered mbuf", __func__);

	}
}

static int del_93=0;
int handle_9_3_rx(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	int sts=0;
	//out-of-order mbuf fix
	struct os_list_node *node;
	struct defer_mbuf* lmbuf=NULL;
	struct hydra_mbuf  *trb_read_mbufs,*mbuf;
	uint16_t pkt_cnt=0,offset=0;
	uint32_t prevend=0;

        if(del_93)
        {
           os_list_del(&rxmbuf->node);

           defer_9_3(isp_network,rxmbuf);
           node = os_list_head(&isp_network->submsg.deferred_mbuf_list);

           lmbuf = (struct defer_mbuf*)node;
           rxmbuf = lmbuf->mbuf;

        }
	/*We are here means we received pkt from chip*/
	if((get_trb_state(isp_network) == IDLE)|
	((get_trb_prev_state(isp_network) == STATE_VMLOOKUP_RX_REQ) &&(get_trb_state(isp_network) == STATE_VMLOOKUP_RSP))
     )
	{
		struct hydra_submsg_link* link = get_matching_tx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
		struct hydra_submsg_link* rxlink = get_matching_rx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);

#if defined(linux)
		if (!mutex_trylock(&submsg_trbmutex) && (0 == submsg_trbmutex_rx_flag)) {
			os_trace_info("hydra: %s 9.3 from chip, Tx Thread already acquired Mutex", __func__);
			submsg_trbmutex_rx_flag = 0;
		}
		else {
			submsg_trbmutex_rx_flag = 1;
			os_trace_info("hydra: %s 9.3 from chip, Rx Thread already acquired Mutex", __func__);
		}
#endif

		link->msgid = (rxmbuf->data[1+TRB_PACKET_OFFSET]&0xF0)>>4;
		link->tag = (rxmbuf->data[2+TRB_PACKET_OFFSET]&0xF);
		os_trace_info("hydra: %s 9.3 from chip, MsgID=0x%x, Tag=0x%x", __func__,link->msgid,link->tag);

		/*1st get physical address if don't have*/
		if(!rxlink->rx_vmlookup_done_once/*rx_addr_index_count*/) /*means we are doing VMLOOKUP for first time*/
		{
			/*TODO: defer 9.3*/
			os_trace_info("hydra: %s 9.3 from chip, Defering because we donot have VMLOOKUP for RX", __func__);
			defer_9_3(isp_network,rxmbuf);

			/*allocate mbuf to get VM addr*/
			mbuf = get_vmlookup_req_mbuf(rxlink,0/*for read req*/);

			if(NULL != mbuf)
			{
				os_trace_info("hydra: %s VMLOOKUP REQ", __func__);

				hydra_update_state_n_notify(isp_network,mbuf,
						STATE_VMLOOKUP_RX_REQ, IDLE,NOTIFY_RX,DEFER_PROCESSING/*defer*/);
				//continue;/* again wait for next event*/
				return sts;
			}
			else{
				os_trace_err("hydra: %s Mbuf alloc failed", __func__);
				sts=1;
				//break;
				return sts;
			}
		}
		else{
			if(get_rx_available_buf(rxlink) < (uint32_t)GET_SUBMSG_LEN(rxmbuf))
			{
				/*TODO: defer 9.3*/
				defer_9_3(isp_network,rxmbuf);
				offset =0;
				if(rxlink->rx_circular_buf_end_index == 0)
					prevend = (MAX_LOOKUP_INDEX-1);
				else
					prevend = rxlink->rx_circular_buf_end_index - 1;
				offset = rxlink->cur_offset_rx[prevend]+rxlink->addr_rx_window[prevend];

				if(offset >= rxlink->BufferSize)
					offset = 0;

				os_trace_info("hydra: %s Get VMLOOKUP offset request offset=%d...RX", __func__,offset);
				mbuf = get_vmlookup_offset_req_mbuf(rxlink,READ_REQ, offset);/**/
				if(mbuf){
					hydra_update_state_n_notify(isp_network,mbuf,
							STATE_VMLOOKUP_RX_REQ,get_trb_state(isp_network),NOTIFY_RX,(DEFER_PROCESSING));
					//continue;
					return sts;
				}
				else{
					os_trace_err("hydra: %s Mbuf alloc failed", __func__);
					sts=1;
					//break;
					return sts;
				}
			}
			else{
				/*we are good to go start b.3 & b.4 processing*/
				struct hydra_submsg_link* rxlink = get_matching_rx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
				/*break 9.3 into trb pkts*/
				trb_read_mbufs = prepare_trb_packets_rx(rxmbuf,rxlink,TRB_OPCODE_DEBUG,DEBUG_READ_REQ,&pkt_cnt);
				os_trace_info("hydra: %s 9.3 from chip, total b.3 pkts to be send %d!!!", __func__,pkt_cnt);

				/*create partial mbuf */
				os_trace_info("hydra: %s 9.3 from chip, Chip response ISP packet size 0x%x", __func__,((GET_SUBMSG_LEN(rxmbuf))));
				rxlink->isp_mbuf = (struct hydra_mbuf *)hydra_mbuf_alloc((GET_SUBMSG_LEN(rxmbuf))+4/*4 is full ISP header length*/);//One trb pkt sz
				if(NULL == rxlink->isp_mbuf)
				{
					os_trace_err("hydra: %s 9.3 from chip, Mbuf Alloc failed", __func__);
					/*TODO: exit gracefully*/
					sts =1;
					return sts;
				}
				else
				{
					/**/
					rxlink->isp_mbuf->complete=hydra_mbuf_free;
					rxlink->isp_mbuf->priv = isp_network;
					create_isp_hdr(rxlink->isp_mbuf,rxmbuf);
					rxlink->partial_index = 0;
				}

				if(NULL != trb_read_mbufs)
				{
					/*update per link expected no if responses */
					rxlink->b4_recv_count = (uint8_t)pkt_cnt;

					if_not_already_defered_then_ack(isp_network,rxmbuf);/*defered 9.3s are acked*/
					delete_deferred_mbuf(isp_network,rxmbuf);/*we are done with this buffer remove this from rx queue*/

					hydra_update_state_n_notify(isp_network,trb_read_mbufs,
						STATE_DBG_RD_REQ,  STATE_EXTD_MSG_REQ/*get_trb_prev_state(isp_network)*/,NOTIFY_RX,(DEFER_PROCESSING)/*defer*/);
										//os_list_del(&rxmbuf->node);
				//	continue;
					return sts;

				}
				else{
					sts=1;
				}

			}
		}
	}
	else
	{
		defer_9_3(isp_network,rxmbuf);
		/*Because we consumed event which was not intended for 9.3 re-assert it*/
		os_event_raise(&isp_network->submsg.evt_tx_busy,1);
	}
	return sts;
}

int handle_vmlookup_rsp_rx(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	int sts=0;
	int errnum;
	uint32_t phy_addr=0,prevend=0,i=0;
	uint16_t window=0, offset=0;

	uint8_t appid  = TRB_GET_APPID_FROM_TRB_PKT((rxmbuf->data+i));/*this macro is different from TRB_GET_APPID, former accepts mbuf as parameter*/
	struct hydra_submsg_link* link = get_matching_tx_link(appid,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
	struct hydra_submsg_link* rxlink = get_matching_rx_link(appid,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
	os_trace_info("hydra: %s VMLOOKUP_RSP", __func__);

	if(((get_trb_prev_state(isp_network) == IDLE) &&(get_trb_state(isp_network) == STATE_VMLOOKUP_TX_REQ)) |
	(((get_trb_prev_state(isp_network) == STATE_VMLOOKUP_RSP) &&(get_trb_state(isp_network) == STATE_VMLOOKUP_TX_REQ))))
	{
		if(!link->tx_vmlookup_done_once/*tx_addr_index_count*/)
		{
			vmlookup_check_rsp(rxmbuf,&errnum,&phy_addr,&window,&offset);
			if(!errnum)
			{

				/*we are here means this is first vmlookup*/
				link->end_addr_tx[link->tx_circular_buf_start_index] = phy_addr + offset+window;
				link->total_tx_size+= window;
				link->addr_tx_window[link->tx_circular_buf_start_index] = window;
				link->addr_tx_win_offset[link->tx_circular_buf_start_index] = offset;
				link->tx_vmlookup_done_once=1;
				link->cur_offset_tx[link->tx_circular_buf_start_index]=0;//window+offset;
				link->start_addr_tx[link->tx_circular_buf_start_index] = phy_addr + offset;
				link->tx_consumed[link->tx_circular_buf_start_index] = 0;/*not even byte is used yet*/

				//link->tx_circular_buf_end_index++;
				os_trace_info("hydra: %s VMLOOKUP_RSP, Phy_addr=0x%x, window=0x%x, page offset=0x%x", __func__,phy_addr,window,offset);

			}
			else{
				os_trace_info("hydra: %s VMLOOKUP_RSP error", __func__);
				/*TODO: failed do what now?*/
				sts = 1;
			}
		}
		else
		{
			vmlookup_offset_check_rsp(rxmbuf,&errnum,&phy_addr,&window,&offset);
			if(!errnum)
			{
				/*we are here means this is first vmlookup*/
				if(link->tx_circular_buf_end_index == 0)
					prevend = (MAX_LOOKUP_INDEX-1);
				else
					prevend = link->tx_circular_buf_end_index - 1;

				link->end_addr_tx[link->tx_circular_buf_end_index] = phy_addr + offset+window;
				link->total_tx_size+= window;
				link->addr_tx_window[link->tx_circular_buf_end_index] = window;
				link->addr_tx_win_offset[link->tx_circular_buf_end_index] = offset;
				link->tx_vmlookup_done_once=1;
				/*calculate current buffer offset now*/
				link->cur_offset_tx[link->tx_circular_buf_end_index]=link->cur_offset_tx[prevend]+link->addr_tx_window[prevend];
				if(link->cur_offset_tx[link->tx_circular_buf_end_index]>= link->BufferSize){
					link->cur_offset_tx[link->tx_circular_buf_end_index]=0;
				}
				//link->tx_circular_buf_end_index++;
				link->start_addr_tx[link->tx_circular_buf_end_index] = phy_addr + offset;
				link->tx_consumed[link->tx_circular_buf_end_index] = 0;/*not even byte is used yet*/

				os_trace_info("hydra: %s VMLOOKUP_RSP, Phy_addr=0x%x, window=0x%x, page offset=0x%x", __func__,phy_addr,window,offset);

			}
			else{
				os_trace_info("hydra: %s VMLOOKUP_RSP error", __func__);
				/*TODO: failed do what now?*/
				sts=1;
			}
		}

		/*following is common for both lookup & offset lookup*/
		if(!errnum)
		{
			link->tx_addr_index_count++;
			/*update rx index */
			link->tx_circular_buf_end_index = (link->tx_circular_buf_end_index + 1)%MAX_LOOKUP_INDEX;

			if(link->tx_circular_buf_end_index == link->tx_circular_buf_start_index)
			{
				link->tx_circular_buf_start_index = (link->tx_circular_buf_start_index + 1)%MAX_LOOKUP_INDEX;
			}
			os_trace_info("hydra: %s VMLOOKUP_RSP Tx start_index=%d end_index=%d", __func__,link->tx_circular_buf_start_index,link->tx_circular_buf_end_index);

			hydra_update_state_n_notify(isp_network,NULL/*means nothing to send*/,STATE_VMLOOKUP_RSP,STATE_VMLOOKUP_TX_REQ,NOTIFY_TX,(DEFER_PROCESSING));
			os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/

		}
		else
		{
			os_list_del(&rxmbuf->node);
			sts =1;
		}
	}
	else
	if(((get_trb_prev_state(isp_network) == IDLE/*STATE_EXTD_MSG_REQ*/) &&(get_trb_state(isp_network) == STATE_VMLOOKUP_RX_REQ))|
	((get_trb_prev_state(isp_network) == STATE_VMLOOKUP_RSP) &&(get_trb_state(isp_network) == STATE_VMLOOKUP_RX_REQ)))
	{
		if(!rxlink->rx_vmlookup_done_once/*rx_addr_index_count*/)
		{
			vmlookup_check_rsp(rxmbuf,&errnum,&phy_addr,&window,&offset);
			if(!errnum)
			{
				/*we are here means this is first vmlookup*/
				rxlink->end_addr_rx[rxlink->rx_circular_buf_start_index] = phy_addr + offset+window;
				rxlink->total_rx_size+= window;
				rxlink->addr_rx_window[rxlink->rx_circular_buf_start_index] = window;
				rxlink->addr_rx_win_offset[rxlink->rx_circular_buf_start_index] = offset;
				rxlink->rx_vmlookup_done_once=1;
				rxlink->cur_offset_rx[rxlink->rx_circular_buf_start_index]=0;//window+offset;
				rxlink->start_addr_rx[rxlink->rx_circular_buf_start_index] = phy_addr + offset;
				rxlink->rx_consumed[rxlink->rx_circular_buf_start_index] = 0;/*not even byte is used yet*/

				//link->tx_circular_buf_end_index++;
				os_trace_info("hydra: %s VMLOOKUP_RSP, Phy_addr=0x%x, window=0x%x, page offset=0x%x", __func__,phy_addr,window,offset);
			}
			else{
				os_trace_info("hydra: %s VMLOOKUP_RSP error", __func__);
				/*TODO: failed do what now?*/
				sts=1;
			}
		}
		else
		{
			vmlookup_offset_check_rsp(rxmbuf,&errnum,&phy_addr,&window,&offset);
			if(!errnum)
			{
				/*we are here means this is first vmlookup*/
				if(rxlink->rx_circular_buf_end_index == 0)
					prevend = (MAX_LOOKUP_INDEX-1);
				else
					prevend = rxlink->rx_circular_buf_end_index - 1;

				rxlink->end_addr_rx[rxlink->rx_circular_buf_end_index] = phy_addr + offset+window;
				rxlink->total_rx_size+= window;
				rxlink->addr_rx_window[rxlink->rx_circular_buf_end_index] = window;
				rxlink->addr_rx_win_offset[rxlink->rx_circular_buf_end_index] = offset;
				rxlink->rx_vmlookup_done_once=1;
				/*calculate current buffer offset now*/
				rxlink->cur_offset_rx[rxlink->rx_circular_buf_end_index]=rxlink->cur_offset_rx[prevend]+rxlink->addr_rx_window[prevend];
				if(rxlink->cur_offset_rx[rxlink->rx_circular_buf_end_index]>= rxlink->BufferSize){
					rxlink->cur_offset_rx[rxlink->rx_circular_buf_end_index]=0;
				}
				//link->tx_circular_buf_end_index++;
				rxlink->start_addr_rx[rxlink->rx_circular_buf_end_index] = phy_addr + offset;
				rxlink->rx_consumed[rxlink->rx_circular_buf_end_index] = 0;/*not even byte is used yet*/

				os_trace_info("hydra: %s VMLOOKUP_RSP, Phy_addr=0x%x, window=0x%x, page offset=0x%x", __func__,phy_addr,window,offset);

			}
			else{
				os_trace_info("hydra: %s VMLOOKUP_RSP error", __func__);
				/*TODO: failed do what now?*/
				sts=1;
			}
		}

		/*following is common for both lookup & offset lookup*/
		if(!errnum)
		{
				rxlink->rx_addr_index_count++;
				/*update rx index */
				rxlink->rx_circular_buf_end_index = (rxlink->rx_circular_buf_end_index + 1)%MAX_LOOKUP_INDEX;

				if(rxlink->rx_circular_buf_end_index == rxlink->rx_circular_buf_start_index)
				{
					rxlink->rx_circular_buf_start_index = (rxlink->rx_circular_buf_start_index + 1)%MAX_LOOKUP_INDEX;
				}
				os_trace_info("hydra: %s VMLOOKUP_RSP Rx start_index=%d end_index=%d", __func__,rxlink->rx_circular_buf_start_index,rxlink->rx_circular_buf_end_index);

				hydra_update_state_n_notify(isp_network,NULL/*means nothing to send*/,STATE_VMLOOKUP_RSP,STATE_VMLOOKUP_RX_REQ,NOTIFY_RX,(DEFER_PROCESSING));
				os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/

		}
		else{
			sts=1;
		}

	}
	else
	{
		os_trace_err("hydra: %s VMLOOKUP_RSP, state machine wrong!!!", __func__);
		os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/
		/*TODO: start exit process*/
		sts=1;
	}
	return sts;

}
int handle_b_4(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)

{
	int sts=0,len=0;
	int i=0,j=0,k=0;

	if(((get_trb_prev_state(isp_network) == STATE_EXTD_MSG_RSP/*9.4*/) &&(get_trb_state(isp_network) == STATE_DBG_RD_REQ/*b.3*/))|
	((get_trb_prev_state(isp_network) == STATE_DBG_RD_REQ/*b.3*/) &&(get_trb_state(isp_network) == STATE_DBG_RD_RSP/*b.4*/)) |
	((get_trb_state(isp_network) == STATE_DBG_RD_REQ/*b.3*/) &&(get_trb_prev_state(isp_network) ==  STATE_EXTD_MSG_REQ/*b.4*/)) |
	((get_trb_prev_state(isp_network) == STATE_VMLOOKUP_RSP/*2.*/) &&(get_trb_state(isp_network) == STATE_DBG_RD_REQ/*b.3*/)))
	{
		uint8_t appid  = 0;/*this macro is different from TRB_GET_APPID, former accepts mbuf as parameter*/
		struct hydra_submsg_link* link = NULL;

		os_trace_info("hydra: %s b.4 from chip received", __func__);

		/*we are in the middle of b.3 b.4 state machine*/
		/*traverse through the TRB message received it might have multiple of b.4 responses*/
		/*update no. of responses received*/
		/*get Tx link corresponding to recieved appid & update b2_recv_count*/
		for(i=0;i<(int)rxmbuf->length;i+=TRB_PKT_LEN)
		{
			appid = TRB_GET_APPID_FROM_TRB_PKT((rxmbuf->data+i));/*this macro is different from TRB_GET_APPID, former accepts mbuf as parameter*/
			link = get_matching_rx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
			if (link != NULL)
			{
				/*TODO: check here if it is b4 packet*/

				if(link->b4_recv_count>0)
				{
					link->b4_recv_count--;
					/*copy data to partial mbuf*/
					len	= TRB_GET_B4_LEN((rxmbuf->data+i+TRB_PACKET_OFFSET));
					/*TRB spec says 0-> 1, 1->2, 2->3 & 4->4 bytes*/
					len++;
					os_trace_info("hydra: %s b.4 from chip, received bytes=%d", __func__,len);
					for(k=0,j=8+TRB_PACKET_OFFSET+(len-1);k<len ;k++,j--)
					{
						link->isp_mbuf->data[4+link->partial_index++] =( *(rxmbuf->data+i+j));
						//link->isp_mbuf->length++;
						os_trace_info("hydra: %s b.4 from chip, 0x%x", __func__,( *(rxmbuf->data+i+j)));
					}
				}
				else
				{
					os_trace_err("hydra: %s b.4 from chip, unexpected b4", __func__);
					os_trace_err("hydra: %s b.4 from chip, State machine bad ", __func__);
					sts=1;
				}

			}
			else
			{
					os_trace_err("hydra: %s link is NULLL", __func__);
					sts=1;

			}
		}

		appid = TRB_GET_APPID_FROM_TRB_PKT((rxmbuf->data+i));/*this macro is different from TRB_GET_APPID, former accepts mbuf as parameter*/
		link = get_matching_rx_link(0xA0,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);

		if(0==link->b4_recv_count)
		{
			os_trace_info("hydra: %s b.4 from chip, All b.4 Received!!!! ", __func__);
			change_trb_state(isp_network,IDLE);
			change_trb_prev_state(isp_network,STATE_DBG_RD_RSP);

			/*delete from queue*/
			os_list_del(&rxmbuf->node);
			//hydra_submsg_requeue_to_host_mbuf(rxmbuf);


			/*send ISP pkt to ISP layer*/
			/* notify Tx thread*, we are out of b3-b4 state machine
			*/
			hydra_isp_msg_received(isp_network, link->isp_mbuf);
			/*?? should i reset this mbuf pointer,link->isp_mbuf  to 0??*/

			os_event_raise(&isp_network->submsg.evt_rx_busy,1);

#if defined(linux)
			os_trace_info("hydra: %s send ISP pkt to ISP layer!! submsg_trbmutex_rx_flag = %d", __func__, submsg_trbmutex_rx_flag);
			if (submsg_trbmutex_rx_flag) {
                 submsg_trbmutex_rx_flag = 0;
				mutex_unlock(&submsg_trbmutex);
				os_trace_info("hydra: %s Mutex released Rx", __func__);

			}
#endif

		}
		else
		{
			change_trb_state(isp_network,STATE_DBG_RD_RSP);
			change_trb_prev_state(isp_network,STATE_DBG_RD_REQ);
			/*delete from queue*/
			os_list_del(&rxmbuf->node);

			/*yet to receive some more packets, so trigger rx thread event already*/
			os_event_raise(&isp_network->submsg.evt_tx_busy,1);

		}


		//continue;
		return sts;
	}
	else
	{
		os_list_del(&rxmbuf->node);
		os_trace_info("hydra: %s b4 receievd but bad state!! ", __func__);
		sts=1;

	}


	return sts;
}
int handle_b_2(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	int sts=0;
	uint16_t  b2resp_cnt = 0;
	uint32_t i=0;

	if(((get_trb_prev_state(isp_network) == IDLE) &&(get_trb_state(isp_network) == STATE_DBG_WR_REQ))  \
		|((get_trb_prev_state(isp_network) == STATE_DBG_WR_REQ) &&(get_trb_state(isp_network) == STATE_DBG_WR_RSP))|
		((get_trb_prev_state(isp_network) == STATE_VMLOOKUP_RSP) &&(get_trb_state(isp_network) == STATE_DBG_WR_REQ)))
	{
		os_trace_info("hydra: %s DBG_WR_RSP, We received b.2!!!", __func__);
		/*we are in the middle of b.1 state machine*/
		/*traverse through the TRB message received it might have multiple of b.2 responses*/
		/*update no. of responses received*/
		/*get Tx link corresponding to recieved appid & update b2_recv_count*/
		for(i=0;i<rxmbuf->length;i+=TRB_PKT_LEN)
		{
			//uint8_t appid  = TRB_GET_APPID_FROM_TRB_PKT((rxmbuf->data+i));/*this macro is different from TRB_GET_APPID, former accepts mbuf as parameter*/
			struct hydra_submsg_link* link = get_matching_tx_link(0xA0/*appid*/,0,0,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
			if (link != NULL)
			{
				link->b2_recv_count++;/*reset this to zero when this state machine ends , in tx thread*/
			}
			else
			{
				os_trace_err("hydra: %s DBG_WR_RSP, No matching link found!!!", __func__);
			}
			b2resp_cnt ++;/*first packet we already analyzed*/
		}

		os_trace_info("hydra: %s DBG_WR_RSP, Received total %d b.2 Responses!!!", __func__,b2resp_cnt);
		/*don't update state machine , notify Tx thread*, Tx thread can only update this state machine as
		Tx thread knows if all responses are received*/
		os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/
			/*change state here for Tx to know that complete/partial responses are received*/
		change_trb_state(isp_network,STATE_DBG_WR_RSP);
		change_trb_prev_state(isp_network,STATE_DBG_WR_REQ);

		os_event_raise(&isp_network->submsg.evt_rx_busy,1);/**/

		return sts;//continue;
	}
	else
	{
		os_trace_info("hydra: %s DBG_WR_RSP, BAD STATE MACHINE!!!", __func__);
		sts=1;
	}

	return sts;
}
int handle_9_4(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	int sts=0;

	/*Change state and notify Tx*/
	struct hydra_submsg_link* link = get_matching_tx_link(0xA0,(TRB_GET_DEST_ADDR(rxmbuf)),(SUBMSG_GET_SUP_PORT(rxmbuf)),isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
	os_trace_info("hydra: %s  STATE_EXTD_MSG_RSP", __func__);

	if(link == NULL){
		os_trace_err("hydra: %s 9.4 from chip, No link available to handle this request!!", __func__);
		os_trace_err("hydra: %s 9.4 from chip, May be because of failure tx link is removed", __func__);
		os_list_del(&rxmbuf->node);
		sts=1;
		return sts;
		//continue;
	}

	if((get_trb_prev_state(isp_network) == IDLE) && (get_trb_state(isp_network) == STATE_EXTD_SUP_MSG)/*STATE_EXTD_MSG_REQ*/)
	{
		os_trace_info("hydra: %s 9.4 from chip Received", __func__);
		//change to 9.4 , prev to 9.3
		change_trb_state(isp_network,STATE_EXTD_MSG_RSP);
		change_trb_prev_state(isp_network,STATE_EXTD_SUP_MSG/*STATE_EXTD_MSG_REQ*/);
		/*change link status */
		/* next you should get 9.3 from chip*/
		if ((rxmbuf->length - TRB_PKT_LEN) > 0) {
			/*printk("In %s(), length = %d\n",__func__, rxmbuf->length);*/
			hydra_mbuf_pull(rxmbuf, TRB_PKT_LEN); /*This is wrong*/
		} else
		{
			/* in this scenario i get pkts back to back
            so tx event has to set here only*/
			os_list_del(&rxmbuf->node);
			os_event_raise(&isp_network->submsg.evt_tx_busy,1);

			return sts;
		}
	}
	else
	if((get_trb_prev_state(isp_network) == STATE_EXTD_MSG_RSP) && (get_trb_state(isp_network) == STATE_EXTD_SUP_MSG))
	{	/*change state and link_status also to completion*/
		if(link->link_status == RX_ESTAB_CFM)
		{
			os_trace_info("hydra: %s 9.4 from chip, Link Establish State Machine reached completion", __func__);
			change_trb_state(isp_network, IDLE);
			change_trb_prev_state(isp_network, STATE_EXTD_MSG_RSP);
			link->link_status = COMPLETED;
		}
		os_list_del(&rxmbuf->node);
		os_event_raise(&isp_network->submsg.evt_rx_busy,1);
		//continue;
		return sts;
	}
	else
	if((get_trb_prev_state(isp_network) == STATE_DBG_WR_RSP) && (get_trb_state(isp_network) == STATE_EXTD_MSG_REQ))
	{	/*change state and link_status also to completion*/
		os_trace_info("hydra: %s 9.4 from chip, b1-b2 state machine", __func__);
		/*Change state so that we can exit*/
		change_trb_state(isp_network, IDLE);
		change_trb_prev_state(isp_network, STATE_EXTD_MSG_RSP);
		os_list_del(&rxmbuf->node);
		os_event_raise(&isp_network->submsg.evt_rx_busy,1);
		//continue;
	}


	return sts;
}
int handle_sup_9_3(struct hydra_isp_network *isp_network,struct hydra_mbuf *rxmbuf)
{
	int sts=0;

	if((get_trb_prev_state(isp_network) == STATE_EXTD_SUP_MSG/*STATE_EXTD_MSG_REQ*/) &&(get_trb_state(isp_network) == STATE_EXTD_MSG_RSP))
	{
		os_trace_err("hydra: %s 9.3 SUP from chip, ", __func__);

		/*9.3 can be sup or outband message*/
		if((GET_SUBMSG_CHAN(rxmbuf) == 0 )&& (GET_SUBMSG_PROTOCOL(rxmbuf) == SUBMSG_PP_SUPERVISORY))
		{
			//struct hydra_submsg_link* link = get_matching_tx_link(0xA0,4,0xA,isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
			struct hydra_mbuf *rsp=NULL;
			struct hydra_submsg_link* link;
			if(rxmbuf == NULL)
			{
				os_trace_err("hydra: %s 9.3 SUP from chip, mbuf is NULLL!!!!##$%%%%%%", __func__);

			}
			link = get_matching_tx_link(0xA0,(TRB_GET_DEST_ADDR(rxmbuf)),(SUBMSG_GET_SUP_PORT(rxmbuf)),isp_network,SUBMSG_LINK_TYPE_OUT_BAND);

			if(link == NULL)
			{
				sts=1;
				return sts;
			}


			/*TODO: how to know if link established successfully?..good to have status inside link object*/
			Handle_sup_Submsg(rxmbuf,&rsp);
			if(rsp !=NULL)
			{

				/*response for this pkt expected , this is REQ from chip*/
				/*prepare tx pkt and embed mbuf*/
				trb_tx_mbuf_node* new_mbuf_node;
				new_mbuf_node = (trb_tx_mbuf_node*)os_alloc(sizeof(trb_tx_mbuf_node ));
				os_trace_info("hydra: %s 9.3 SUP from chip, Queue RX_CFM to Tx thread", __func__);

				if(NULL == new_mbuf_node)
				{
					os_trace_err("hydra: %s 9.3 SUP from chip, os_alloc failed", __func__);
					/*TODO: exit gracefully*/
					sts=1;
					return sts;
				}
				new_mbuf_node->mbuf = rsp;
				new_mbuf_node->pkt_type = TRB;
				new_mbuf_node->isp_net=isp_network;

				/* Add node to trb_tx mbuf list, important!! add to head and set status of the pkt as TRB pkt */
				os_trace_info("hydra: %s 9.3 SUP from chip, new_mbuf_node is 0x%llx", __func__,(uint64_t)new_mbuf_node);
				os_list_add_head(&isp_network->submsg.trb_tx_q, &new_mbuf_node->node);
			}

			link->msgid = (rxmbuf->data[1+TRB_PACKET_OFFSET]&0xF0)>>4;
			link->tag = (rxmbuf->data[2+TRB_PACKET_OFFSET]&0xF);
			os_trace_info("hydra: %s 9.3 SUP from chip, MsgID=0x%x tag=0x%x", __func__,link->msgid,link->tag);
			change_trb_state(isp_network,STATE_EXTD_SUP_MSG);
			change_trb_prev_state(isp_network,STATE_EXTD_MSG_RSP);
			/*notify tx thread , next tx thread should send 9.4*/
			os_event_raise(&isp_network->submsg.evt_rx_busy,1);
			os_list_del(&rxmbuf->node);

			//continue;

			}
			else
			{
				os_trace_err("hydra: %s 9.3 SUP from chip, Unexpected packet received, expected=SUP chan=%d", __func__,(GET_SUBMSG_CHAN(rxmbuf)));
				os_trace_err("hydra: %s 9.3 SUP from chip, State machine bad !!!", __func__);
				/*TODO: start exiting*/
				sts=1;

			}
	}
	return sts;
}
static void hydra_submsg_rx_thread(void *arg)
{
	struct hydra_isp_network *isp_network = arg;
	struct os_list    *to_host;
	//TRB_MODE *mode;
	TRB_STATE /**state,*/ rcv_state;
	struct hydra_mbuf *rxmbuf=NULL,*prev_mbuf=NULL;
	//struct hydra_mbuf *isp_pkt_mbuf;
	//os_int_status_t istate;
	uint16_t sts = 0, b2resp_cnt = 0;

	static int count =0;

	//out-of-order mbuf fix
	struct os_list_node *node;
	struct defer_mbuf* lmbuf=NULL;

	os_trace_info("%s:%d ", __func__, __LINE__);
	if(NULL == arg)	{
		os_trace_info("Submsg: rx thread Cannot start arg == NULL");
		return ;
	}
	/* Initialize with Tx Queue Pointer*/
	to_host = &isp_network->submsg.trb_rx_q;

	for (;; ) {

	os_trace_info("%s:%d ", __func__, __LINE__);
		os_event_wait_interruptible(&isp_network->submsg.evt_rx_th);
		if (os_thread_should_stop(&isp_network->submsg.handle_thd_rx))
			break;

	os_trace_info("%s:%d ", __func__, __LINE__);
		b2resp_cnt = 0;/*local var saves b2 responses per mbuf , so you need to reset this before processing next mbuf*/
		prev_mbuf = NULL;/*This pointer is rqeuired to keep track of defered pkts that we re-queue to tail because we are in middle of state machine*/
		while ((!os_list_empty(to_host))||(!os_list_empty(&isp_network->submsg.deferred_mbuf_list))) {
             if(!os_list_empty(to_host))
             {
			rxmbuf = (struct hydra_mbuf *)os_list_head(to_host);
                              del_93 = 1;
                     }

                      else{
                          node = os_list_head(&isp_network->submsg.deferred_mbuf_list);
                          if(node != NULL){
                           lmbuf = (struct defer_mbuf*)node;
                           rxmbuf = lmbuf->mbuf;
                           del_93 = 0;
                       }
                       else{
                               os_trace_info("hydra: %s Deferred Pkt is NULL something wrong", __func__);
                       }
                      }

			os_trace_info("hydra: %s Received packet 0x%llx from Chip", __func__,(uint64_t)rxmbuf);
			if(!prev_mbuf)
				prev_mbuf = rxmbuf;
			else
			{
				if(prev_mbuf == rxmbuf)
				{
					os_trace_info("hydra: %s we just re-queued mbuf and we nothing else to process exit loop & wait for next pkt", __func__);
#if defined(linux)
					msleep(5);//break;
#endif

				}
				else
					prev_mbuf = rxmbuf;
				/*temp to check if this is problem*/
#if defined(linux)
				msleep(1);
#endif
			}
			if(get_trb_state(isp_network)!= IDLE) {
				/*Wait for tx_busy event and wait with timeout, if times out then report error and process current pkt??*/
				sts = os_event_wait_timed(&isp_network->submsg.evt_tx_busy,10000);
			}
			else {
				sts =1;
				os_trace_info("hydra: %s IDLE loop &*&**&*&&&* ", __func__);

			}
			if(sts!=1) {
				os_trace_info("hydra: %s Event Timed-out Tx thread still busy cur state-%d, prev state-%d ", __func__,get_trb_state(isp_network),get_trb_prev_state(isp_network));
				return ;
			}
			else {
				/*get received message type*/
				rcv_state = decode_pkt(rxmbuf);

				switch(rcv_state)
				{
					case IDLE:
						os_trace_err("hydra: %s We should not hit IDLE state here!!!", __func__);
						os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/

						break;
					case STATE_VMLOOKUP_RX_REQ:
					case STATE_VMLOOKUP_TX_REQ:
						os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/
						os_trace_err("hydra: %s Chip should not sent VMLOOKUP_RX/TX_REQ to host, something wrong!!!", __func__);
						break;
					case STATE_DBG_WR_REQ:/*b.1*/
						os_list_del(&rxmbuf->node);/*we are done with this buffer remove this from rx queue*/
						os_trace_err("hydra: %s Chip should not sent DBG_WR_REQ to host, something wrong!!!", __func__);

						break;
					case STATE_VMLOOKUP_RSP:/*2.*/
						{
							if(handle_vmlookup_rsp_rx(isp_network,rxmbuf))
							{
								os_trace_err("hydra: %s VMLOOKUP_RSP failure",__func__);
							}
						}
					break;
					case STATE_DBG_WR_RSP:/*b.2*/
						os_trace_info("hydra: %s  STATE_DBG_WR_RSP", __func__);
						if(handle_b_2(isp_network,rxmbuf)){
							os_trace_err("hydra: %s handle_b_2 failure",__func__);
						}
						break;
					case STATE_EXTD_MSG_REQ:/*9.3*/
						os_trace_info("hydra: %s  STATE_EXTD_MSG_REQ", __func__);
						if(handle_9_3_rx(isp_network, rxmbuf))
						{
							os_trace_err("hydra: %s 9.3 handing error", __func__);
						}

						break;
					case STATE_EXTD_MSG_RSP:/*9.4*/
						{
							if(handle_9_4(isp_network, rxmbuf))
							{
								os_trace_err("hydra: %s handling 9.4 error", __func__);
							}
						}
						break; /*making it pass-through*/
					case STATE_EXTD_SUP_MSG:/*SUP_9.3*/
						os_trace_info("hydra: %s  STATE_EXTD_SUP_MSG", __func__);
						if(handle_sup_9_3(isp_network, rxmbuf)){
							os_trace_err("hydra: %s handling supervisory 9.3 error", __func__);
						}
						break;

					case STATE_DBG_RD_REQ:/*b.3*/
						os_trace_info("hydra: %s  Debug read request", __func__);
						break;
					case STATE_DBG_RD_RSP:/*b.4*/
						os_trace_err("hydra: %s received b.4 %d!", __func__,count++);
						if(handle_b_4(isp_network,rxmbuf)){
							os_trace_err("hydra: %s b.4 handling failure !!!", __func__);
						}

						break;
					case STATE_INVALID:
						os_trace_info("hydra: %s Invalid state received from chip!! ", __func__);
						os_list_del(&rxmbuf->node);
						//hydra_submsg_requeue_to_host_mbuf(rxmbuf);

						break;
				}
				/*check current state machine & if valid packet*/
				/*if not valid pkt print error or process it ??*/
				/*if valid then process it */
				/*assert rx_busy so that tx thread unblocks, that means tx thread should be in loop*/
			}

			//Tx of this mbuf is completed so delete it
			//os_list_del(&rxmbuf->node);

		}
		os_trace_info("hydra: %s Exit While loop, no more pkts queued!! ", __func__);
	}
}
void hydra_update_state_n_notify(struct hydra_isp_network *isp_network,struct hydra_mbuf *mbuf,
									TRB_STATE cur_state, TRB_STATE prev_state,uint8_t flag,uint8_t defer)
{
	change_trb_state(isp_network,cur_state);
	change_trb_prev_state(isp_network,prev_state);

	if(!defer)
	{
		/*delete from queue*/
		os_list_del(&mbuf->node);
	}

	if(mbuf){
		hydra_service_enqueue(isp_network->debug_if->dummy,
		isp_network->q_pair, HYDRA_Q_FROM_HOST,
		mbuf);
	}

	/*yet to receive some more packets, so trigger rx thread event already*/
	if(flag)
		os_event_raise(&isp_network->submsg.evt_tx_busy,1);/*NOTIFY_RX*/
	else
		os_event_raise(&isp_network->submsg.evt_rx_busy,1);/*NOTIFY_TX*/
}

void hydra_update_state_n_notify_tx(struct hydra_isp_network *isp_network,struct hydra_mbuf *mbuf,
									TRB_STATE cur_state, TRB_STATE prev_state,uint8_t flag)
{
	change_trb_state(isp_network,cur_state);
	change_trb_prev_state(isp_network,prev_state);

	hydra_service_enqueue(isp_network->debug_if->dummy,
		isp_network->q_pair, HYDRA_Q_FROM_HOST,
		mbuf);

	/*yet to receive some more packets, so trigger rx thread event already*/
	if(flag)
		os_event_raise(&isp_network->submsg.evt_tx_busy,1);/*NOTIFY_RX*/
	else
		os_event_raise(&isp_network->submsg.evt_rx_busy,1);/*NOTIFY_TX*/
}

/* Setup for Submsg structures*/
int hydra_submsg_setup(struct hydra_isp_network *isp_network)
{
	//struct hydra_submsg *submsg = &isp_network->submsg;
	int                  ret;
	os_int_status_t istate;

	os_list_init(&isp_network->submsg.hydra_submsg_tx_list);
	os_list_init(&isp_network->submsg.hydra_submsg_rx_list);
	os_list_init(&isp_network->submsg.deferred_mbuf_list);

	/*initialize event , 1 event per link */
	os_event_init(&g_submsg_tx_event);
	os_event_init(&g_submsg_rx_event);


	/*initialize Tx & Rx Threads for processing TRB messages*/
	os_spinlock_init(&isp_network->submsg.trb_state_lock);
	os_event_init(&isp_network->submsg.evt_tx_th);/*initialize Event for Tx thread*/
	os_event_init(&isp_network->submsg.evt_rx_th);/*initialize Event for Rx thread*/
	os_event_init(&isp_network->submsg.evt_sync_txrx);/*Initialize Event for Tx-Rx Sync*/
	os_event_init(&isp_network->submsg.evt_tx_busy);
	os_event_init(&isp_network->submsg.evt_rx_busy);
	os_list_init(&isp_network->submsg.trb_tx_q); /* Queue of Tx requests processed in hydra_submsg_tx_thread*/
	os_list_init(&isp_network->submsg.trb_rx_q); /* Queue of Rx request processed in hydra_submsg_rx_thread */
	os_event_raise(&isp_network->submsg.evt_rx_busy,1);

	/*available channel number for Rx link*/
	isp_network->submsg.chan = 1;/*chan 0 rezerved for supervisory msgs*/


	/*Initialize vmlookup related*/

	/* TRB state machine initialize to IDLE*/
	/* should be done before thread starts*/
	os_spinlock_lock_intsave(&isp_network->submsg.trb_state_lock, &istate);
	isp_network->submsg.trb_state = IDLE;
	isp_network->submsg.trb_state_prev = IDLE;
	isp_network->submsg.trb_mode = SUPERVISORY;
	os_spinlock_unlock_intrestore(&isp_network->submsg.trb_state_lock, &istate);

	ret = os_thread_create(&isp_network->submsg.handle_thd_tx, "submsg_tx_thread", (void *)hydra_submsg_tx_thread, (void *)isp_network);
	if(0!=ret)
	{
		os_trace_err("hydra: %s tx thread creation failed", __func__);
		//TODO: cleanup
		os_event_destroy(&isp_network->submsg.evt_tx_th);
		os_event_destroy(&isp_network->submsg.evt_rx_th);
		os_spinlock_destroy(&isp_network->submsg.trb_state_lock);
		return -1;
	}

	ret = os_thread_create(&isp_network->submsg.handle_thd_rx, "submsg_rx_thread", (void *)hydra_submsg_rx_thread, (void *)isp_network);
	if(0!=ret)
	{
		os_trace_err("hydra: %s rx thread creation failed", __func__);

		//TODO: clean up
		//close thread
		os_thread_stop(&isp_network->submsg.handle_thd_tx, NULL);
		os_event_destroy(&isp_network->submsg.evt_tx_th);
		os_event_destroy(&isp_network->submsg.evt_rx_th);
		os_spinlock_destroy(&isp_network->submsg.trb_state_lock);
		return -1;
	}
	isp_network->submsg.channel = 1;//initialize with first available channel no. 0 is reserved for inBand
	isp_network->submsg.to_host_seg_size = 512;
	return 0;
}

int hydra_submsg_shutdown(struct hydra_isp_network *isp_network)
{
	hydra_service_destroy_q_pair(isp_network->service_manager->curator, isp_network->q_pair);
	return 0;
}

struct hydra_submsg_link * get_submsg_link_by_channel(uint8_t src_addr, uint8_t src_port, uint8_t dst_addr, uint8_t dst_port, \
                                                      struct hydra_isp_network *isp_network, uint8_t chan)
{
	struct os_list_node *node;
	struct hydra_submsg_link *submsg_link;
	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_tx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_tx_list);
        node = node->next) {
		submsg_link = (struct hydra_submsg_link *)node;

		if ((submsg_link->dest_addr == dst_addr) && (submsg_link->src_addr == src_addr)&&(submsg_link->channel == chan)) {
			return submsg_link;
		}
	}

	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_rx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_rx_list);
        node = node->next) {
		submsg_link = (struct hydra_submsg_link *)node;

		if ((submsg_link->dest_addr == dst_addr) && (submsg_link->src_addr == src_addr)&&(submsg_link->channel == chan)) {
			return submsg_link;
		}
	}
	return NULL;
}

struct hydra_submsg_link *  check_if_link_active(uint32_t src_addr,uint32_t dest_addr, uint32_t channel, \
                                            uint32_t link_type,struct os_list *hydra_submsg_list)
{
	struct os_list_node *node;
	struct hydra_submsg_link *submsg_link;

	/* call isp_received for the matching isp client */
	for (node = os_list_head(hydra_submsg_list); node != os_list_end(hydra_submsg_list); node = node->next) {
		submsg_link = (struct hydra_submsg_link *)node;

		if ((submsg_link->dest_addr == dest_addr) && (submsg_link->src_addr == src_addr) && (submsg_link->link_type == link_type)) {
			return submsg_link;
		}
	}
	return NULL;
}

struct hydra_submsg_link * get_submsg_link(
	uint8_t				 src_addr,
	uint8_t              src_port,
	uint8_t              dst_addr,
	uint8_t              dst_port, struct hydra_isp_network *isp_network,
	uint8_t				link_type)
{
	struct os_list_node *node;

	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_tx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_tx_list);
        node = node->next) {
		struct hydra_submsg_link *hydra_submsg_lnk = (struct hydra_submsg_link *)node;

		if ((hydra_submsg_lnk->dest_addr == dst_addr) && (hydra_submsg_lnk->src_addr == src_addr)&&(hydra_submsg_lnk->link_type == link_type)) {
			return hydra_submsg_lnk;
		}
	}

	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_rx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_rx_list);
        node = node->next) {
		struct hydra_submsg_link *hydra_submsg_lnk = (struct hydra_submsg_link *)node;

		if ((hydra_submsg_lnk->dest_addr == dst_addr) && (hydra_submsg_lnk->src_addr == src_addr)&&(hydra_submsg_lnk->link_type == link_type)) {
			return hydra_submsg_lnk;
		}
	}

	return NULL;
}

struct hydra_submsg_link * get_submsg_link_tx(
	uint8_t				 src_addr,
	uint8_t              src_port,
	uint8_t              dst_addr,
	uint8_t              dst_port, struct hydra_isp_network *isp_network,
	uint8_t				link_type)
{
	struct os_list_node *node;

	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_tx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_tx_list);
        node = node->next) {
		struct hydra_submsg_link *hydra_submsg_lnk = (struct hydra_submsg_link *)node;

		if ((hydra_submsg_lnk->dest_addr == dst_addr) && (hydra_submsg_lnk->src_addr == src_addr)&&(hydra_submsg_lnk->link_type == link_type)) {
			return hydra_submsg_lnk;
		}
	}
	return NULL;
}

struct hydra_submsg_link * get_submsg_link_rx(
	uint8_t				 src_addr,
	uint8_t              src_port,
	uint8_t              dst_addr,
	uint8_t              dst_port, struct hydra_isp_network *isp_network,
	uint8_t				link_type)
{
	struct os_list_node *node;
	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_network->submsg.hydra_submsg_rx_list);
        node != os_list_end(&isp_network->submsg.hydra_submsg_rx_list);
        node = node->next) {
		struct hydra_submsg_link *hydra_submsg_lnk = (struct hydra_submsg_link *)node;

		if ((hydra_submsg_lnk->dest_addr == dst_addr) && (hydra_submsg_lnk->src_addr == src_addr)&&(hydra_submsg_lnk->link_type == link_type)) {
			return hydra_submsg_lnk;
		}
	}

	return NULL;
}

void add_trb_hdr(		struct hydra_mbuf *mbuf,
	uint8_t              src_addr,
	uint8_t              src_port,
	uint8_t              dst_addr,
	uint8_t              dst_port,
	uint8_t			offset)
{

	uint8_t extended_opcode=0xb;//using debug as of now, 9-extended op, 10-stream, 11-debug
	uint8_t src_msg_block;
	uint8_t dst_msg_block;
	uint8_t opcode_msg;

	src_msg_block = src_port;
	dst_msg_block = dst_port;
	opcode_msg = 3;/*ext subtypes, 3-message 4-message resp
					Debug subtypes, Write - 0, Write req-1, write resp-2, Read req-3, read resp-4
					*/
	hydra_mbuf_push(mbuf, HYDRA_TRB_HEADER_LEN);
	mbuf->data[offset+0] = (extended_opcode &0xf << 4)|(src_addr&0xf);
	mbuf->data[offset+1] = (src_msg_block&0xf<<4)|(dst_addr&0xf);
	mbuf->data[offset+2] = (dst_msg_block&0xf <<4) |(0xf);
	mbuf->data[offset+3] = (opcode_msg&0xf <<4);
}

struct hydra_mbuf * get_link_estab_cfm_mbuf(uint8_t id,uint8_t  dest_addr,uint8_t dest_port,uint8_t type,uint8_t dir,uint8_t tag)
{
	struct hydra_mbuf *mbuf=NULL;

	/* allocate mbuf for outband messages */
	mbuf = hydra_mbuf_alloc(TRB_PKT_LEN);

	if (mbuf == NULL) {
		os_trace_err("hydra: %s mbuf alloc failed", __func__);
			return NULL;
		}
	/*TODO: complete??*/
	mbuf->complete=hydra_mbuf_free;
	TRB_WORD1((&mbuf->data[TRB_PACKET_OFFSET]),id,TRB_OPCODE_EXT/*op*/,DEBUG_SUBSYS,APPS_SUBSYS/*dest_addr*/);
	TRB_WORD2((&mbuf->data[TRB_PACKET_OFFSET]),id,EXTENDED_MSG,tag);
	/*TODO: submsg header */
	SUBMSG_SET_HDR(mbuf,0/*e*/,SUBMSG_PP_SUPERVISORY,0/*channel*/,SUBMSG_SUP_PAYLOAD_LEN)/* channel 0 for supervisory*/;
	SUBMSG_SET_PAYLOAD_CMD(mbuf,TEST_TUNNEL_PORT,1/*Chan*/,type,dir,SUBMSG_SUPER_ESTABLISH_CFM)/*channel will be allocated by subsys if set to 0*/;

	SUBMSG_SET_PAYLOAD_BUFF_HANDLE(mbuf, 0);
	SUBMSG_SET_PAYLOAD_BUFF_SIZE(mbuf,0);

#if 0
	printk("In %s() write --->\n",__func__);
	for (i=0; i<16; i++)
		printk("0x%.2x ",*((u8 *)mbuf->data + i));
#endif
	return mbuf;
}

static void Handle_sup_Submsg(struct hydra_mbuf *mbuf,struct hydra_mbuf **rsp)
{
	struct hydra_submsg_link *Submsglnk=NULL;
	struct hydra_submsg_link* rxlink=NULL;
	uint8_t              src_addr;
	//uint8_t              src_port;
	uint8_t              dst_addr;
	uint8_t              dst_port;
	struct hydra_mbuf *mbuf_rsp;

	struct hydra_isp_network *isp_network = (struct hydra_isp_network *)mbuf->priv;

	src_addr = TRB_GET_SRC_ADDR(mbuf);
	dst_addr = TRB_GET_DEST_ADDR(mbuf);
	dst_port = SUBMSG_GET_SUP_PORT(mbuf);

	switch((SUBMSG_GET_SUP_CMD(mbuf)))
	{
		case SUBMSG_SUPER_ESTABLISH_REQ:
				switch((SUBMSG_GET_SUP_DIR(mbuf)))
				{
					case SUBMSG_LINK_DIR_RX:
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_OUT_BAND)
						{
							/*TODO:*/
						}
						else
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_IN_BAND)
						{
							/*TODO:*/
						}
					break;
					case SUBMSG_LINK_DIR_TX:
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_OUT_BAND)
						{

							/*TODO:*/
							/*We are here means that we received ESTAB_REQ from chip*/
							/*Create new rx link add to queue and update buffer handle, buffer size*/
							uint8_t tag = TRB_GET_TAG(mbuf);
							uint8_t id = TRB_GET_SUBSYS_SRC_ID(mbuf);

							/* now create Rx link */
							Submsglnk = get_matching_tx_link( (TRB_GET_APPID(mbuf)), dst_addr, dst_port, isp_network,SUBMSG_LINK_TYPE_OUT_BAND);


							os_trace_info("hydra: %s Chip requesting for Link", __func__);

							rxlink = create_new_rx_link(mbuf, SUBMSG_LINK_DIR_RX,SUBMSG_LINK_TYPE_OUT_BAND);

							if(NULL == rxlink)
							{
								os_trace_err("hydra: %s link object create  failed", __func__);
								/*TODO: free tx link here*/
								return;
							}
							//update buf handle & BUff size
							rxlink->bufferHandle = SUBMSG_GET_SUP_BUFFER_HANDLE(mbuf);
							rxlink->BufferSize = SUBMSG_GET_SUP_BUFFER_SIZE(mbuf);

							//TODO:Add this link to list & and save App ID also
							add_to_rx_lnk_list(isp_network,rxlink);

							rxlink->appid = 0xA0;//txlink->appid;/* appid common for src, dest, dest_port combination*/

							/*create CFM pkt & queue into tx queue*/
							mbuf_rsp = (struct hydra_mbuf *) get_link_estab_cfm_mbuf(id,dst_addr,dst_port,SUBMSG_LINK_TYPE_OUT_BAND,SUBMSG_LINK_DIR_RX,tag);
							if(NULL!=mbuf_rsp)
							{
								os_trace_info("hydra: %s CFM packet created successfully", __func__);
								(*rsp) = mbuf_rsp;
							}
							else
							{
								os_trace_err("hydra: %s failed to create CFM pkt", __func__);
							}
							/*change tx link status*/
							if(NULL!=Submsglnk)
							{
								if(Submsglnk->link_status == TX_ESTAB_CFM)
									Submsglnk->link_status = RX_ESTAB_REQ;
								else
								{
									os_trace_err("hydra: %s we are here means bad state!!!", __func__);

										/*TODO: Start exit process*/
								}
							}


						}
						else
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_IN_BAND)
						{
							/*TODO:*/
						}
					break;
				}
			break;
		case SUBMSG_SUPER_DISCONNECT_REQ:
			break;
		case SUBMSG_SUPER_ESTABLISH_IND:
		case SUBMSG_SUPER_ESTABLISH_CFM:
				switch((SUBMSG_GET_SUP_DIR(mbuf)))/*These directions are with respect to chip, this fucntion is called during recieve*/
				{
					case SUBMSG_LINK_DIR_TX:
						/*We never get here because we never create rx links*/
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_OUT_BAND)
						{
							Submsglnk = get_matching_rx_link( (TRB_GET_APPID(mbuf)), dst_addr, dst_port, isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
							if(NULL != Submsglnk)
							{
								Submsglnk->bufferHandle = SUBMSG_GET_SUP_BUFFER_HANDLE(mbuf);
								Submsglnk->BufferSize = SUBMSG_GET_SUP_BUFFER_SIZE(mbuf);
							}
							else
							{
								/*TODO: handle error*/
								os_trace_err("hydra: %s no link object in list something wrong!!!", __func__);
							}
						}
						else
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_IN_BAND)
						{
							/*TODO:*/
						}

						break;
					case SUBMSG_LINK_DIR_RX:/*means this is tx link for host, chip responded for tx link request form host*/
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_OUT_BAND)
						{
							Submsglnk = get_matching_tx_link( (TRB_GET_APPID(mbuf)), dst_addr, dst_port, isp_network,SUBMSG_LINK_TYPE_OUT_BAND);
							if(NULL !=Submsglnk)
							{
								Submsglnk->channel = SUBMSG_GET_SUP_CHAN(mbuf);
								Submsglnk->bufferHandle = SUBMSG_GET_SUP_BUFFER_HANDLE(mbuf);
								Submsglnk->BufferSize = SUBMSG_GET_SUP_BUFFER_SIZE(mbuf);
								/*change link status to tx thread to know where we are now in link estab process*/
								if(Submsglnk->link_status == TX_ESTAB_REQ)
									Submsglnk->link_status = TX_ESTAB_CFM;
								else
								{
									os_trace_err("hydra: %s we are here means bad state!!!", __func__);
									/*TODO: Start exit process*/
								}
							}
							else
							{
								/*TODO: handle error*/
								os_trace_err("hydra: %s no link object in list something wrong!!!", __func__);
							}
						}
						else
						if((SUBMSG_GET_SUP_TYPE(mbuf)) == SUBMSG_LINK_TYPE_IN_BAND)
						{
							/*TODO:*/
						}
						break;
				}
		break;

		case SUBMSG_SUPER_DISCONNECT_IND:
			/*TODO:*/
			break;

		case SUBMSG_SUPER_DISCONNECT_CFM:
			/*TODO:*/
			break;
	}
}



int get_available_channel(struct hydra_isp_network *isp_network)
{
	return isp_network->submsg.channel;
}
void update_channel(struct hydra_isp_network *isp_network)
{
	isp_network->submsg.channel++;
}


/*TODO: Move this function to submsg file*/
void hydra_submsg_from_host_send(struct hydra_isp_network *isp_network,
              struct hydra_mbuf *mbuf,struct hydra_isp_client *isp_client,
                uint8_t dst_addr, uint8_t dst_port)
{
	trb_tx_mbuf_node* new_mbuf_node;

	int i=0;
	new_mbuf_node = (trb_tx_mbuf_node*)os_alloc(sizeof(trb_tx_mbuf_node ));

	os_trace_info("%s:%d ", __func__, __LINE__);

	if(!new_mbuf_node) {
		os_trace_info("hydra: %s os_alloc failed", __func__);
		return;
	}

	os_trace_info("hydra: %s mbuf received from host", __func__);
	for(i=0;i<(int)mbuf->length;i++) {
		os_trace_info("hydra: %s %x", __func__,mbuf->data[i]);
	}
	new_mbuf_node->mbuf = mbuf;
	new_mbuf_node->src_addr = isp_client->address;
	new_mbuf_node->src_port = isp_client->port;
	new_mbuf_node->dst_addr=dst_addr;
	new_mbuf_node->dst_port=dst_port;
	new_mbuf_node->isp_net=isp_network;

	/* Add node to trb_tx mbuf list */
	os_list_add_tail(&isp_network->submsg.trb_tx_q, &new_mbuf_node->node);

	/*notify thread that you have queued new request*/
	os_event_raise(&isp_network->submsg.evt_tx_th, 1);/* indicate to thread , who sent ESTABLISH_REQ that IND is received*/
	os_trace_info("%s:%d ", __func__, __LINE__);
}

uint8_t GetAppID(void)
{
	return 0xA0;
}

void Add_trb_pkt_hdr(uint8_t id, uint8_t src,uint8_t dest,uint8_t opcode,uint8_t subopcode,uint8_t *buf,uint16_t Datasize, uint8_t tag)
{
	TRB_WORD1((buf+TRB_PACKET_OFFSET),id,opcode,src,dest);

	if(TRB_OPCODE_DEBUG == opcode) {
		TRB_DBG_WR_WORD2((buf+TRB_PACKET_OFFSET),id,subopcode,Datasize);
	}
	else {
		TRB_WORD2((buf+TRB_PACKET_OFFSET),id,subopcode,/*0*/ tag);
	}
}

int updateWriteAddress(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link)
{
	int i=0;
	uint32_t	handle=0;
	uint16_t Datasize;

	os_trace_info("hydra: %s ", __func__);
/*temporary solution*/
	if(!rx_offset)
		handle = link->phy_addr+rx_offset;//link->page_offset;/*this is address where we read-from/write-to*/
	else
		handle = link->phy_addr+rx_offset+rx1_offset;//link->page_offset;/*this is address where we read-from/write-to*/


	for (i=0;i<(int)mbuf->length; i+=TRB_PKT_LEN) {
		Datasize = ((*(mbuf->data+i+TRB_PACKET_OFFSET+3))&0x0C)>>2;/*Datasize is zero indexed, meaning 0 means 1 byte*/

		TRB_WORD3(handle,(mbuf->data+i+TRB_PACKET_OFFSET))
		TRB_WORD4(handle,(mbuf->data+i+TRB_PACKET_OFFSET))

		handle +=(Datasize+1);/*this is because in trb pkt len = (datasize -1), i.e it is 0 indexed*/
		link->page_offset +=(Datasize+1);
		rx_offset += (Datasize+1);
		os_trace_info("hydra: %s handle =%x, Datasize=%d, offset=%d", __func__,handle,Datasize,rx_offset);
	}

	return 1;
}

struct hydra_mbuf* prepare_trb_packets_rx(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count)
{
	struct hydra_mbuf *trbmbuf=NULL;
	uint16_t	trb_pkt_count=0,i=0,Datasize=0,buffersize=0,offset=0,free_index=0;
	uint32_t	handle=0/*,buf_sz=0*/;
	uint32_t cur_pos=0;

	if(subopcode == DEBUG_READ_REQ) {
		os_trace_info("hydra: %s Debug Read Request", __func__);
		buffersize = GET_SUBMSG_LEN(mbuf);
		trb_pkt_count = buffersize/MAX_PAYLOAD_SIZE;
		if(trb_pkt_count*MAX_PAYLOAD_SIZE < buffersize)
		{
			trb_pkt_count++;
		}
		/*find empty buffer location*/
		free_index =0;
		for(i=link->rx_circular_buf_start_index;i!=link->rx_circular_buf_end_index;i=((i+1)%MAX_LOOKUP_INDEX))
		{
			if(link->rx_consumed[i]<(link->end_addr_rx[i] - link->start_addr_rx[i])){
				free_index = i;
				break;
			}
		}
		os_trace_info("hydra: %s found free index=%d", __func__,free_index);

		handle = link->start_addr_rx[free_index]+link->rx_consumed[free_index];/*this is address where we read-from/write-to*/

		/* Allocate total number of TRB pkts req for this mbuf*/
		trbmbuf = hydra_mbuf_alloc(TRB_PKT_LEN*trb_pkt_count);//One trb pkt sz
		if(NULL == trbmbuf)
		{
			os_trace_err("hydra: %s Mbuf allocation failed", __func__);
			return NULL;
		}

		memset(trbmbuf->data,0,trbmbuf->length);

		for (i=0;i<trb_pkt_count; i++) {
			Datasize = buffersize - i*MAX_PAYLOAD_SIZE;
			Datasize = Datasize>MAX_PAYLOAD_SIZE? MAX_PAYLOAD_SIZE : Datasize;


			Add_trb_pkt_hdr(link->appid, DEBUG_SUBSYS/*link->src*/, APPS_SUBSYS/*link->dst*/,opcode/*TRB_OPCODE_DEBUG*/ , subopcode/*DEBUG_WRITE_REQ*/,(trbmbuf->data+i*TRB_PKT_LEN),Datasize,0);


			TRB_WORD3(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))
			TRB_WORD4(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))

			handle +=Datasize;

			link->rx_consumed[free_index] +=Datasize;

			cur_pos = link->start_addr_rx[free_index] + link->rx_consumed[free_index];
			if(cur_pos >= link->end_addr_rx[free_index])
			{
				os_trace_info("hydra: %s Validity window used up %x-%x, size=%x", __func__,link->start_addr_rx[free_index],link->end_addr_rx[free_index],link->end_addr_rx[free_index] - link->start_addr_rx[free_index]);
				free_index = (free_index+1)%MAX_LOOKUP_INDEX;
				os_trace_info("hydra: %s Using next buffer %x-%x, size=%x", __func__,link->start_addr_rx[free_index],link->end_addr_rx[free_index],link->end_addr_rx[free_index] - link->start_addr_rx[free_index]);
				handle = link->start_addr_rx[free_index];
			}
			os_trace_info("hydra: %s handle =%x, Datasize=%d, offset=%d", __func__,handle,Datasize,offset);
		}
	}

	/* TODO:*/
	if( NULL != trbmbuf)
		trbmbuf->complete = hydra_mbuf_free;

	*count = trb_pkt_count;

	return trbmbuf;/* TODO: pointer to object created in stack not sure about this ??*/
}
struct hydra_mbuf * prepare_trb_packets_tx(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count)
{
	struct hydra_mbuf *trbmbuf=NULL;
	uint16_t	trb_pkt_count=0,i=0,Datasize=0,buffersize=0,offset=0,j=0,free_index=0;
	uint32_t	handle=0/*,buf_sz=0*/;
	uint32_t cur_pos=0;

	if(subopcode == DEBUG_WRITE_REQ)
	{
		trb_pkt_count = mbuf->length/MAX_PAYLOAD_SIZE ;

		if(trb_pkt_count*MAX_PAYLOAD_SIZE < (uint16_t)mbuf->length) {
			trb_pkt_count++;/* Here calculate total mbufs required*/
		}
		os_trace_info("hydra: %s prepare trb packets+no=%d", __func__,trb_pkt_count);

		buffersize =(uint16_t) mbuf->length;

		/*find empty buffer location*/
		free_index =0;
		for(i=link->tx_circular_buf_start_index;i!=link->tx_circular_buf_end_index;i=((i+1)%MAX_LOOKUP_INDEX))
		{
			if(link->tx_consumed[i]<(link->end_addr_tx[i] - link->start_addr_tx[i])){
				free_index = i;
				break;
			}
		}
		os_trace_info("hydra: %s found free index=%d", __func__,free_index);

		/**now initialize handle from starting of empty buffer handle*/
		handle = link->start_addr_tx[free_index]+link->tx_consumed[free_index];/*this is address where we read-from/write-to*/

		/* Allocate total number of TRB pkts req for this mbuf*/
		trbmbuf = hydra_mbuf_alloc(TRB_PKT_LEN*trb_pkt_count);//One trb pkt sz
		if(NULL == trbmbuf)
			return NULL;

		memset(trbmbuf->data,0,trbmbuf->length);

		for (i=0;i<trb_pkt_count; i++) {
			Datasize = buffersize - i*MAX_PAYLOAD_SIZE;
			Datasize = Datasize>MAX_PAYLOAD_SIZE? MAX_PAYLOAD_SIZE : Datasize;

			Add_trb_pkt_hdr(link->appid, DEBUG_SUBSYS/*link->src*/, APPS_SUBSYS/*link->dst*/,opcode/*TRB_OPCODE_DEBUG*/ , subopcode/*DEBUG_WRITE_REQ*/,(trbmbuf->data+i*TRB_PKT_LEN),Datasize,0);

			TRB_WORD3(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))
			TRB_WORD4(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))

			/* now write data */
			for(offset=((i*TRB_PKT_LEN)+8+TRB_PACKET_OFFSET+3),j=0;j<Datasize;offset--,j++) /* 8 is offset of Data in TRB DBG write pkt*/
				trbmbuf->data[offset] = mbuf->data[i*MAX_PAYLOAD_SIZE+j];/*TODO: data in what order ??*/
			handle +=Datasize;
			link->tx_consumed[free_index] +=Datasize;

			cur_pos = link->start_addr_tx[free_index] + link->tx_consumed[free_index];
			os_trace_info("hydra: %s end_addr=0x%x,cur_pos=0x%x", __func__,link->end_addr_tx[free_index],cur_pos);

			if(cur_pos >= link->end_addr_tx[free_index])
			{
				os_trace_info("hydra: %s Validity window used up %x-%x, size=%x", __func__,link->start_addr_tx[free_index],link->end_addr_tx[free_index],link->end_addr_tx[free_index] - link->start_addr_tx[free_index]);
				free_index = (free_index+1)%MAX_LOOKUP_INDEX;
				os_trace_info("hydra: %s Using next buffer %x-%x, size=%x", __func__,link->start_addr_tx[free_index],link->end_addr_tx[free_index],link->end_addr_tx[free_index] - link->start_addr_tx[free_index]);
				handle = link->start_addr_tx[free_index];
			}
			os_trace_info("hydra: %s handle =%x, Datasize=%d, offset=%d", __func__,handle,Datasize,offset);
		}
	}

	/* TODO:*/
	if( NULL != trbmbuf)
		trbmbuf->complete = hydra_mbuf_free;

	*count = trb_pkt_count;

	return trbmbuf;/* TODO: pointer to object created in stack not sure about this ??*/
}

struct hydra_mbuf * prepare_trb_packets(struct hydra_mbuf *mbuf,struct hydra_submsg_link *link,uint8_t opcode,uint8_t subopcode,uint16_t *count)
{
	struct hydra_mbuf *trbmbuf=NULL;
	uint16_t	trb_pkt_count=0,i=0,Datasize=0,buffersize=0,offset=0,j=0;
	uint32_t	handle=0/*,buf_sz=0*/;

	if(subopcode == DEBUG_WRITE_REQ)
	{
		trb_pkt_count = mbuf->length/MAX_PAYLOAD_SIZE ;

		if(trb_pkt_count*MAX_PAYLOAD_SIZE < (uint16_t)mbuf->length) {
			trb_pkt_count++;/* Here calculate total mbufs required*/
		}
		os_trace_info("hydra: %s prepare trb packets+no=%d", __func__,trb_pkt_count);

		buffersize = (uint16_t)mbuf->length;

		handle = link->phy_addr+link->page_offset;/*this is address where we read-from/write-to*/

		/* Allocate total number of TRB pkts req for this mbuf*/
		trbmbuf = hydra_mbuf_alloc(TRB_PKT_LEN*trb_pkt_count);//One trb pkt sz
		if(NULL == trbmbuf)
			return NULL;

		memset(trbmbuf->data,0,trbmbuf->length);

		for (i=0;i<trb_pkt_count; i++) {
			Datasize = buffersize - i*MAX_PAYLOAD_SIZE;
			Datasize = Datasize>MAX_PAYLOAD_SIZE? MAX_PAYLOAD_SIZE : Datasize;

			Add_trb_pkt_hdr(link->appid, DEBUG_SUBSYS/*link->src*/, APPS_SUBSYS/*link->dst*/,opcode/*TRB_OPCODE_DEBUG*/ , subopcode/*DEBUG_WRITE_REQ*/,(trbmbuf->data+i*TRB_PKT_LEN),Datasize,0);

			TRB_WORD3(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))
			TRB_WORD4(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))

			/* now write data */
			for(offset=((i*TRB_PKT_LEN)+8+TRB_PACKET_OFFSET+3),j=0;j<Datasize;offset--,j++) /* 8 is offset of Data in TRB DBG write pkt*/
				trbmbuf->data[offset] = mbuf->data[i*MAX_PAYLOAD_SIZE+j];/*TODO: data in what order ??*/
			handle +=Datasize;
			link->page_offset +=Datasize;/*TODO: check if crossing boundary*/
			os_trace_info("hydra: %s handle =%x, Datasize=%d, offset=%d", __func__,handle,Datasize,offset);
		}
	}
	else if(subopcode == DEBUG_READ_REQ) {
		os_trace_info("hydra: %s Debug Read Request", __func__);
		buffersize = GET_SUBMSG_LEN(mbuf);
		trb_pkt_count = buffersize/MAX_PAYLOAD_SIZE;
		if(trb_pkt_count*MAX_PAYLOAD_SIZE < buffersize)
		{
			trb_pkt_count++;
		}

		handle = link->phy_addr+link->page_offset;/*this is address where we read-from/write-to*/

		/* Allocate total number of TRB pkts req for this mbuf*/
		trbmbuf = hydra_mbuf_alloc(TRB_PKT_LEN*trb_pkt_count);//One trb pkt sz
		if(NULL == trbmbuf)
		{
			os_trace_err("hydra: %s Mbuf allocation failed", __func__);
			return NULL;
		}

		memset(trbmbuf->data,0,trbmbuf->length);

		for (i=0;i<trb_pkt_count; i++) {
			Datasize = buffersize - i*MAX_PAYLOAD_SIZE;
			Datasize = Datasize>MAX_PAYLOAD_SIZE? MAX_PAYLOAD_SIZE : Datasize;


			Add_trb_pkt_hdr(link->appid, DEBUG_SUBSYS/*link->src*/, APPS_SUBSYS/*link->dst*/,opcode/*TRB_OPCODE_DEBUG*/ , subopcode/*DEBUG_WRITE_REQ*/,(trbmbuf->data+i*TRB_PKT_LEN),Datasize,0);


			TRB_WORD3(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))
			TRB_WORD4(handle,(trbmbuf->data+i*TRB_PKT_LEN+TRB_PACKET_OFFSET))

			handle +=Datasize;
			os_trace_info("hydra: %s handle =%x, Datasize=%d, offset=%d", __func__,handle,Datasize,offset);
		}
	}
	/* TODO:*/
	if( NULL != trbmbuf)
		trbmbuf->complete = hydra_mbuf_free;

	*count = trb_pkt_count;

	return trbmbuf;/* TODO: pointer to object created in stack not sure about this ??*/
}
