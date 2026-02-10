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

#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/debugif.h>
#include <hydra/service_driver.h>
#include <hydra/submsg.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "isp.tmh"
#endif

static struct os_list isp_networks;
static struct os_list isp_clients;
static os_mutex_t     isp_mutex;
static bool           file_server_is_present;

//static void hydra_submsg_to_host_complete(struct hydra_mbuf *mbuf);
void hydra_submsg_from_host_send(struct hydra_isp_network *isp_network,
				  struct hydra_mbuf *mbuf,struct hydra_isp_client *isp_client,
			       uint8_t dst_addr, uint8_t dst_port);

void hydra_submsg_to_host_complete(struct hydra_mbuf *mbuf);
int hydra_submsg_setup(struct hydra_isp_network *isp_network);

bool hydra_file_server_is_present(void)
{
	os_trace_dbg("hydra: file_server_is_present? %s", file_server_is_present ? "Yes" : "No");
	return file_server_is_present;
}

void hydra_isp_msg_received(struct hydra_isp_network *isp_network,
			    struct hydra_mbuf        *mbuf)
{
	CsrIspHeader         *isp_header_ptr;
	CsrIspExtendedHeader *isp_extended_header_ptr;

	uint8_t              extended;
	uint8_t              src_addr;
	uint8_t              src_port;
	uint8_t              dst_addr;
	uint8_t              dst_port;

	uint8_t              forwarded = 0;

	struct os_list_node  *node;

	if (mbuf->length < 4) {
		os_trace_err("hydra: received ISP message too short (0x%" PR_SIZET "x" "octets)", mbuf->length);
		return;
	}

	isp_header_ptr = (CsrIspHeader *)&mbuf->data[0];

	extended = ISP_HEADER_E_GET(isp_header_ptr);
	dst_port = ISP_HEADER_DEST_PORT_GET(isp_header_ptr);
	src_addr = ISP_HEADER_SRC_ADDRESS_GET(isp_header_ptr);
	dst_addr = ISP_HEADER_DEST_ADDRESS_GET(isp_header_ptr);

	/* for the first implementation extended will always be 0 */
	if (extended) {
		isp_extended_header_ptr = (CsrIspExtendedHeader *)&mbuf->data[0];
		src_port = ISP_EXTENDED_HEADER_SRC_PORT_GET(isp_extended_header_ptr);
		hydra_mbuf_pull(mbuf, /*2*/ISP_EXTENDED_HEADER_BYTE_SIZE);
	} else
	{
		src_port = ISP_PORT_INVALID;
		hydra_mbuf_pull(mbuf, 2);
	}

	os_mutex_lock(&isp_mutex);

	if (isp_network->removed)
		/* discard ISP packet */
		goto unlock;

	/* call isp_received for the matching isp client */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next) {
		struct hydra_isp_client *isp_client = (struct hydra_isp_client *)node;

		if ((isp_client->address == dst_addr) && (isp_client->port == dst_port)) {
			/* Note extended data like src_port is not passed up */
			isp_client->isp_received(isp_network, isp_client, src_addr, src_port, mbuf);
			forwarded++;
		}
	}
unlock:
	os_mutex_unlock(&isp_mutex);

	if (forwarded == 0)
		os_trace_dbg("ISP LAYER: failed to forward ISP msg from (%d, %d) to (%d, %d)",
			     src_addr, src_port, dst_addr, dst_port);
}

static void hydra_isp_msg_complete_routed(struct hydra_mbuf *mbuf)
{
	hydra_isp_msg_received(mbuf->priv, mbuf);
	hydra_mbuf_free(mbuf);
}
void  hydra_isp_from_host_send(struct hydra_isp_network *isp_network,
			       struct hydra_isp_client *isp_client,
			       uint8_t dst_addr, uint8_t dst_port,
			       struct hydra_mbuf *mbuf)
{

	if (isp_client != NULL && isp_network != NULL){
		if(HYDRA_ISP_SUBMSG_ADDR(isp_client->address)){
			CsrIspExtendedHeader *isp_header_ptr;
			hydra_mbuf_push(mbuf, ISP_EXTENDED_HEADER_BYTE_SIZE);
			isp_header_ptr = (CsrIspExtendedHeader *)&mbuf->data[0];
		    ISP_HEADER_PACK(isp_header_ptr, dst_addr,isp_client->address, dst_port, 1);
			ISP_EXTENDED_HEADER_PACK(isp_header_ptr,isp_header_ptr,isp_client->port);
		}
		if(HYDRA_ISP_HOSTMSG_ADDR(isp_client->address)){
			CsrIspHeader *isp_header_ptr;
			hydra_mbuf_push(mbuf, HYDRA_ISP_HEADER_LEN);
			isp_header_ptr = (CsrIspHeader *)&mbuf->data[0];
			ISP_HEADER_PACK(isp_header_ptr, dst_addr, isp_client->address, dst_port, 0);
		}
	}
	else
		/*This is needed only in windows when device is removed and isp_client is NULL but as
		 * service driver will be in different stack,
		 * it might not have recieved device removal notification.
		 * If we return from here, service start will timeout and exit gracefully.
		 */
		return;
	if (dst_addr > 15) {
		if((dst_addr == 16) && ((dst_port ==ISP_PORT_MAPPING_ENUM_CCP)||(dst_port ==ISP_PORT_MAPPING_ENUM_FTP)
				||(dst_port ==ISP_PORT_MAPPING_ENUM_FTP_DATA))){
				/*Dont sent any data to above address as it is used by driver*/
				return;
		}
		mbuf->priv = isp_network;
		mbuf->complete = hydra_isp_msg_complete_routed;

		hydra_q_enqueue(isp_network->router_q, mbuf);
	}
	else
	{
        if(HYDRA_ISP_HOSTMSG_ADDR(isp_client->address))
		    hydra_hostmsg_from_host_send(isp_network, mbuf);
		if(HYDRA_ISP_SUBMSG_ADDR(isp_client->address))
			hydra_submsg_from_host_send(isp_network, mbuf,isp_client,dst_addr,dst_port);

	}
}

void  hydra_isp_host_ctrl_send(struct hydra_isp_network *isp_network,
			       struct hydra_isp_client *isp_client,
			       uint8_t dst_addr, uint8_t dst_port,
			       struct hydra_mbuf *mbuf)
{
	CsrIspHeader *isp_header_ptr;

	if (isp_client == NULL || dst_addr > 15)
		return;

	hydra_mbuf_push(mbuf, HYDRA_ISP_HEADER_LEN);
	isp_header_ptr = (CsrIspHeader *)&mbuf->data[0];
	ISP_HEADER_PACK(isp_header_ptr, dst_addr, isp_client->address, dst_port, 0);

	hydra_hostmsg_ctrl_send(isp_network, mbuf);
}

int hydra_isp_network_hostmsg_setup(struct hydra_service_manager *service_manager)
{
	struct hydra_isp_network *isp_network;
	struct os_list_node      *node;

	isp_network = os_alloc(sizeof(*isp_network));
	if (isp_network == NULL)
		return -ENOMEM;

	isp_network->service_manager = service_manager;
	isp_network->id = service_manager->curator->sid;
	isp_network->router_q = hydra_q_create_completer(service_manager->curator);
	if (isp_network->router_q == NULL) {
		os_free(isp_network);
		return -ENOMEM;
	}
	service_manager->isp_network = isp_network;

	hydra_hostmsg_setup(isp_network);

	os_mutex_lock(&isp_mutex);

	/* add isp network to isp_networks list */
	os_list_add_tail(&isp_networks, &isp_network->node);
	isp_network->removed = false;

	/* call network_added for every isp client */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next) {
		struct hydra_isp_client *isp_client = (struct hydra_isp_client *)node;
		if(HYDRA_ISP_HOSTMSG_ADDR(isp_client->address))
		    isp_client->isp_network_added(isp_network, isp_client);
	}

	os_mutex_unlock(&isp_mutex);

	return 0;
}

static void hydra_submsg_requeue_to_host_mbuf(struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network = mbuf->priv;

	hydra_mbuf_reuse(mbuf, 512); // TODO:Add macro

	mbuf->complete = hydra_submsg_to_host_complete;

	hydra_service_enqueue(isp_network->debug_if->dummy,
			      isp_network->q_pair, HYDRA_Q_TO_HOST,
			      mbuf);
}
static int hydra_submsg_to_host_mbufs_setup(struct hydra_isp_network *isp_network,
					     uint16_t to_host_count, size_t to_host_size)
{
	struct os_list    to_host;
	struct hydra_mbuf *mbuf;
	int               i;
	int               ret;

	os_list_init(&to_host);

	/* Allocate all the requested to-host mbufs and store then in a
	 * temporary list. */
	for (i = 0; i < to_host_count; i++) {
		mbuf = hydra_mbuf_alloc(to_host_size);
		if (mbuf == NULL) {
			ret = -ENOMEM;
			goto err;
		}
		os_list_add_tail(&to_host, &mbuf->node);
	}

	/* Now enqueue the to-host mbufs. */
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		mbuf->complete = hydra_submsg_to_host_complete;
		mbuf->priv     = isp_network;
		hydra_service_enqueue(isp_network->debug_if->dummy,
				      isp_network->q_pair, HYDRA_Q_TO_HOST,
				      mbuf);
	}

	return 0;

err:
	while (!os_list_empty(&to_host)) {
		mbuf = (struct hydra_mbuf *)os_list_head(&to_host);
		os_list_del(&mbuf->node);
		hydra_mbuf_free(mbuf);
	}
	return ret;
}

int hydra_isp_network_submsg_setup(struct hydra_debug_if *debug_if)
{
    struct hydra_isp_network *isp_network = NULL;
	struct os_list_node      *node;
	struct hydra_service* service = NULL;
	struct hydra_hif* hif;
	int ret;

	/*For debug*/
	hif = debug_if->hif;
	/*End of debug*/
    isp_network = os_alloc(sizeof(*isp_network));
	if (isp_network == NULL)
		return -ENOMEM;
	isp_network->id = debug_if->DeviceSerialNumber;

	os_mutex_lock(&isp_mutex);
	/* TODO:hydra_submsg_setup will be called from here*/
    /*Add network to list of isp networks*/
	hydra_submsg_setup(isp_network);
    os_list_add_tail(&isp_networks, &isp_network->node);
	isp_network->removed = false;
	debug_if->isp_network = isp_network;
	isp_network->debug_if = debug_if;

	/* call network_added for every isp client */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next) {
		struct hydra_isp_client *isp_client = (struct hydra_isp_client *)node;
		if(HYDRA_ISP_SUBMSG_ADDR(isp_client->address))
		    isp_client->isp_network_added(isp_network, isp_client);
	}
    os_mutex_unlock(&isp_mutex);
    ret = hif->setup(debug_if->hif,NULL,NULL,0);
	if(ret <0){
		os_trace_err("hydra_isp_network_submsg_setup: Hif setup failed: %d", ret);
		ret = -ENOMEM;
		goto error;
	}
	service = hydra_service_create(NULL, HYDRA_SERVICE_CLASS_MISC);
	if(service == NULL){
		ret = -ENOMEM;
		goto error;
	}
	service->hif = hif;
	isp_network->router_q = hydra_q_create_completer(service);
	if (isp_network->router_q == NULL) {
		ret = -ENOMEM;
		goto error;
	}
	service->state = CHIP_DRIVER_SERVICE_MAPPED;
	debug_if->dummy = service;
	ret = hydra_service_create_q_pair(service,
					  CONID_DEFAULT, &isp_network->q_pair);
	if (ret < 0) {
		os_trace_err("hydra_isp_network_submsg_setup: create queue pair failed: %d", ret);
		ret = -ENOMEM;
		goto error;
	}
	/*Send down some mbuf for recieve path*/
	ret = hydra_submsg_to_host_mbufs_setup(isp_network,8,1024*2); // TODO:Add macro
	if(ret <0){
		os_trace_err("hydra_isp_network_submsg_setup: mbuf queuing failed: %d", ret);
		ret = -ENOMEM;
		goto error;
	}
   return 0;
error:
	if(service != NULL)
		hydra_service_del(service);
	if(isp_network != NULL)
		os_free(isp_network);
	return ret;
}


int hydra_isp_network_submsg_shutdown(struct hydra_debug_if *debug_if)
{
    struct os_list_node      *node;
	struct hydra_isp_network *isp_network = debug_if->isp_network;


	if(NULL==isp_network)
	{
		os_trace_err("hydra_isp_network_submsg_shutdown: invalid isp_network");
		return 0;
	}

    debug_if->hif->shutdown(debug_if->hif,NULL);

    os_mutex_lock(&isp_mutex);

	/* call network_removed for every isp client */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next) {
		struct hydra_isp_client *isp_client = (struct hydra_isp_client *)node;

		isp_client->isp_network_removed(isp_network, isp_client);
	}

	/* remove isp network from isp_networks list */
	os_list_del(&isp_network->node);
	isp_network->removed = true;
	os_mutex_unlock(&isp_mutex);
	/*TODO:submsg check & delete non empty lists*/
		/*submsg cleanup */
	/*close threads*/
	os_thread_stop(&isp_network->submsg.handle_thd_tx, &isp_network->submsg.evt_tx_th);
	os_thread_stop(&isp_network->submsg.handle_thd_rx, &isp_network->submsg.evt_rx_th);
	os_event_raise(&isp_network->submsg.evt_rx_busy,1);
	os_event_raise(&isp_network->submsg.evt_tx_busy,1);
	/* remove submsg structures*/
	os_event_destroy(&isp_network->submsg.evt_tx_th);
	os_event_destroy(&isp_network->submsg.evt_rx_th);
	os_spinlock_destroy(&isp_network->submsg.trb_state_lock);

	/* TODO:Hydra_submsg_shutdown should be called here*/
	hydra_service_destroy_q_pair(debug_if->dummy, isp_network->q_pair);
	hydra_q_flush(isp_network->router_q);
	hydra_q_unref(isp_network->router_q);
	os_free(debug_if->isp_network);
	debug_if->isp_network = NULL;
	return 0;
}

int hydra_isp_network_hostmsg_shutdown(struct hydra_service_manager *service_manager)
{
	struct hydra_isp_network *isp_network = service_manager->isp_network;
	struct os_list_node      *node;


	if(NULL==isp_network)
	{
		os_trace_err("hydra_isp_network_hostmsg_shutdown: invalid isp_network");
		return 0;
	}

	os_mutex_lock(&isp_mutex);

	/* call network_removed for every isp client */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next) {
		struct hydra_isp_client *isp_client = (struct hydra_isp_client *)node;

		isp_client->isp_network_removed(isp_network, isp_client);
	}

	/* remove isp network from isp_networks list */
	os_list_del(&isp_network->node);
	isp_network->removed = true;

	os_mutex_unlock(&isp_mutex);

	hydra_q_flush(isp_network->router_q);

	hydra_hostmsg_shutdown(isp_network);

	hydra_q_unref(isp_network->router_q);
	os_free(service_manager->isp_network);
	service_manager->isp_network = NULL;

	return 0;
}
int hydra_isp_network_setup(void* network_context,enum hydra_isp_network_type type)
{
    switch(type){
		case HYDRA_ISP_HOSTMSG:
			return hydra_isp_network_hostmsg_setup((struct hydra_service_manager *)network_context);
		case HYDRA_ISP_SUBMSG:
			return hydra_isp_network_submsg_setup((struct hydra_debug_if *)network_context);
    }
	return 0;// This is to avoid warning
}
int hydra_isp_network_shutdown(void* network_context,enum hydra_isp_network_type type)
{
    switch(type){
		case HYDRA_ISP_HOSTMSG:
			return hydra_isp_network_hostmsg_shutdown((struct hydra_service_manager *)network_context);
		case HYDRA_ISP_SUBMSG:
			return hydra_isp_network_submsg_shutdown((struct hydra_debug_if *)network_context);
    }
	return 0;// This is to avoid warning
}
uint8_t hydra_isp_get_address(enum hydra_isp_network_type type)
{
   uint8_t addr = 0;
   uint8_t max_addr = 0;
   int local_addr = 0;
   struct hydra_isp_client *client;
   struct os_list_node *node;

   switch (type){
      case HYDRA_ISP_HOSTMSG:
		addr = 17;  // TODO:#define these values
		max_addr = 23;
		break;
	case HYDRA_ISP_SUBMSG:
		addr = 24;
		max_addr = 31;
      }
    while(addr < max_addr){
		node = os_list_head(&isp_clients);
		local_addr = addr;
		while (node != os_list_end(&isp_clients)) {
			client = (struct hydra_isp_client*)node;
			if (client->address == addr) {
				node = os_list_end(&isp_clients); // terminate the loop as this addr is taken
				addr++;
			}
			else
				node = node->next;
		}
		if(local_addr == addr)
			return addr;
	}
	return 0; // no free address
}
bool hydra_isp_is_addr_port_taken(uint8_t addr,uint8_t port)
{
    struct os_list_node *node;
	struct hydra_isp_client *client;
	/*Always return false if addr is 16
	  We want multiple clients to open same add and port for 16*/
	if(addr == 16){
		return FALSE;
	}
	node = os_list_head(&isp_clients);
	while (node != os_list_end(&isp_clients)) {
		client = (struct hydra_isp_client *)node;
		if ((client->address == addr)&&(client->port == port)) {
			return TRUE;
		}
		else
			node = node->next;
	}
	return FALSE;
}

int  hydra_isp_register(struct hydra_isp_client *isp_client)
{
	struct os_list_node *node;

	os_mutex_lock(&isp_mutex);

	if ((isp_client->address == 16) && (isp_client->port == 1))
		file_server_is_present = true;

	switch(isp_client->address){
		case ISP_ADDR_WILDCARD:
			isp_client->address = hydra_isp_get_address(HYDRA_ISP_HOSTMSG);
			break;
		case ISP_SUBMSG_ADDR_WILDCARD:
			isp_client->address = hydra_isp_get_address(HYDRA_ISP_SUBMSG);
			isp_client->port = 10;
			break;
		default:
			if(hydra_isp_is_addr_port_taken(isp_client->address,isp_client->port)){
				os_mutex_unlock(&isp_mutex);
				return -EINVAL;
			}
			break;
	}
	if(isp_client->address == 0){
		os_mutex_unlock(&isp_mutex);
		return -EINVAL;
	}
	/* add client to isp_clients list */
	os_list_add_tail(&isp_clients, &isp_client->node);

	/* call isp_client->network_added for every isp network */
	for (node = os_list_head(&isp_networks);
	     node != os_list_end(&isp_networks);
	     node = node->next) {
		struct hydra_isp_network *isp_network = (struct hydra_isp_network *)node;
		if((isp_network->service_manager && HYDRA_ISP_HOSTMSG_ADDR(isp_client->address))
			||(isp_client->address == SERVICE_MANAGER_CCP_PORT))
		    isp_client->isp_network_added(isp_network, isp_client);
		if(isp_network->debug_if&& HYDRA_ISP_SUBMSG_ADDR(isp_client->address))
			isp_client->isp_network_added(isp_network, isp_client);
	}
	os_mutex_unlock(&isp_mutex);

	return 0;
}

void  hydra_isp_unregister(struct hydra_isp_client *isp_client)
{
	struct os_list_node *node;
	bool                found = false;

	os_mutex_lock(&isp_mutex);

	if ((isp_client->address == 16) && (isp_client->port == 1))
		file_server_is_present = false;

	/* search to be sure isp client is in the list */
	for (node = os_list_head(&isp_clients);
	     node != os_list_end(&isp_clients);
	     node = node->next)

		if (isp_client == (struct hydra_isp_client *)node)
			found = true;

	/* remove client from isp_clients list */
	if (found)
		os_list_del(&isp_client->node);
	else
		goto unlock;

	/* call isp_client->network_removed for every isp network */
	for (node = os_list_head(&isp_networks);
	     node != os_list_end(&isp_networks);
	     node = node->next) {
		struct hydra_isp_network *isp_network = (struct hydra_isp_network *)node;

		isp_client->isp_network_removed(isp_network, isp_client);
	}

unlock:
	os_mutex_unlock(&isp_mutex);
}

void hydra_isp_module_setup(void)
{
	os_list_init(&isp_networks);
	os_list_init(&isp_clients);
	os_mutex_init(&isp_mutex);
}

void hydra_isp_module_shutdown(void)
{
	os_mutex_destroy(&isp_mutex);
}
