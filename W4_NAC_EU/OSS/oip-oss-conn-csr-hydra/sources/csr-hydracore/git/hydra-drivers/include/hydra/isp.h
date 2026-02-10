/*
 * Hydra driver -- Isp layer.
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

#ifndef HYDRA_ISP_H
#define HYDRA_ISP_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/mbuf.h>
#include <hydra/isp_client.h>
#include <hydra/submsg.h>
#include <isp_prim_8.h>


/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

#define ISP_PORT_INVALID (0xff)
#define HYDRA_ISP_HEADER_LEN (2)

#define HYDRA_ISP_SUBMSG_ADDR(x)  ((x < 31) && (x > 22))
#define HYDRA_ISP_HOSTMSG_ADDR(x) ((x < 23) && (x > 15))

struct hydra_hostmsg {
	uint16_t to_host_seg_size;
	uint16_t from_host_seg_size;
};

struct hydra_submsg {
	uint16_t to_host_seg_size;
	uint16_t from_host_seg_size;
	struct os_list hydra_submsg_tx_list;
	struct os_list hydra_submsg_rx_list;
	struct os_list deferred_mbuf_list;
	//hydra_submsg_link submsg_lnk;
	int channel;

	/*Event to notify Tx Queue*/
	os_event_t 				evt_tx_th;
	os_event_t 				evt_rx_th;


	/* Thread handle for TRB messages*/
	os_thread_t handle_thd_tx;
	os_thread_t handle_thd_rx;

	/*trb state machine */
	TRB_STATE trb_state;
	TRB_MODE	trb_mode;
	TRB_STATE 	trb_state_prev;
	os_spinlock_t trb_state_lock;/* protect access to state machine*/

	/*Tx & Rx thread queues*/
	struct os_list trb_tx_q;
	struct os_list trb_rx_q;
	os_event_t 	   evt_sync_txrx;
	os_event_t		evt_tx_busy;
	os_event_t		evt_rx_busy;

	/*unique chan no.s*/
	uint8_t chan;


};

enum hydra_isp_network_type{
    HYDRA_ISP_HOSTMSG,
	HYDRA_ISP_SUBMSG
};

struct hydra_isp_network {
	struct os_list_node          node;
	uint32_t                     id;
	struct hydra_service_manager *service_manager;
	struct hydra_q_pair          *q_pair;
	struct hydra_q               *router_q;
	struct hydra_hostmsg         hostmsg;
	struct hydra_submsg 		 submsg;
	bool                         removed;
	struct hydra_debug_if        *debug_if;
};

void hydra_isp_msg_received(struct hydra_isp_network *isp_network,
			    struct hydra_mbuf        *mbuf);
int hydra_isp_network_setup(void* network_context,enum hydra_isp_network_type type);
int hydra_isp_network_shutdown(void* network_context,enum hydra_isp_network_type type);

void hydra_isp_module_setup(void);
void hydra_isp_module_shutdown(void);

bool hydra_file_server_is_present(void);
bool hydra_file_server_is_present(void);

void  hydra_isp_host_ctrl_send(struct hydra_isp_network *isp_network,
				    struct hydra_isp_client *isp_client,
				    uint8_t dst_addr, uint8_t dst_port,
				    struct hydra_mbuf *mbuf);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_ISP_H */
