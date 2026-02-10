/*
 * Hydra driver -- packet taps (isp client ops).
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
#include <hydra/queue_pair.h>
#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "ptap_isp_client_ops.tmh"
#endif

enum isp_client_rpc {
	ISP_REGISTER_REQ = 0,
	ISP_REGISTER_RSP,
	ISP_UNREGISTER_REQ,
	ISP_UNREGISTER_RSP,
	ISP_FROM_HOST_SEND_REQ,
	ISP_RECEIVED,
	ISP_NETWORK_ADDED,
	ISP_NETWORK_REMOVED,
};

struct hydra_isp_network_id {
	struct os_list_node      node;
	struct hydra_isp_network *isp_network;
};

struct kernel_user_isp_client {
	struct hydra_isp_client isp_client;
	struct hydra_ptap       *ptap;
	os_mutex_t              mutex;
	struct os_list          networks;
};

static struct hydra_isp_network_id *
hydra_isp_find_network_id_from_network(struct hydra_isp_network *isp_network,
				       struct os_list           *networks)
{
	struct os_list_node         *node;
	struct hydra_isp_network_id *found = NULL;

	/* search network with given id */
	for (node = os_list_head(networks);
	     node != os_list_end(networks);
	     node = node->next) {
		struct hydra_isp_network_id *isp_network_id = (struct hydra_isp_network_id *)node;

		if (isp_network_id->isp_network == isp_network) {
			found = isp_network_id;
			break;
		}
	}

	return found;
}

static struct hydra_isp_network_id *
hydra_isp_find_network_id_from_id(uint16_t       network_id,
				  struct os_list *networks)
{
	struct os_list_node         *node;
	struct hydra_isp_network_id *found = NULL;

	/* search network with given id */
	for (node = os_list_head(networks);
	     node != os_list_end(networks);
	     node = node->next) {
		struct hydra_isp_network_id *isp_network_id = (struct hydra_isp_network_id *)node;

		if (isp_network_id->isp_network->id == network_id) {
			found = isp_network_id;
			break;
		}
	}

	return found;
}

static void forward_isp_received(struct kernel_user_isp_client *ku_isp_client,
				 struct hydra_isp_network *isp_network,
				 uint8_t src_addr, uint8_t src_port,
				 uint8_t *buf, size_t len)
{
	struct hydra_mbuf *mbuf;
	struct hydra_ptap *ptap = ku_isp_client->ptap;
	uint8_t           *data;
	int               total_len = len + 5;

	mbuf = hydra_mbuf_alloc(total_len);
	if (mbuf == NULL) {
		os_trace_err("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = ISP_RECEIVED;

	*data++ = isp_network->id & 0xff;
	*data++ = (isp_network->id >> 8) & 0xff;

	*data++ = src_addr;

	*data++ = src_port;

	memcpy(data, buf, len);

	ptap->send(ptap, mbuf);
}

static void proxy_isp_received(struct hydra_isp_network *isp_network,
			       struct hydra_isp_client *isp_client,
			       uint8_t src_addr, uint8_t src_port,
			       struct hydra_mbuf *mbuf)
{
	struct kernel_user_isp_client *ku_isp_client = (struct kernel_user_isp_client *)isp_client;
	forward_isp_received(ku_isp_client, isp_network, src_addr, src_port, mbuf->data, mbuf->length);
}

static void forward_isp_network_added(struct kernel_user_isp_client *ku_isp_client,
				      struct hydra_isp_network      *isp_network)
{
	struct hydra_mbuf *mbuf;
	struct hydra_ptap *ptap = ku_isp_client->ptap;
	uint8_t           *data;
	int               len = 5;

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = ISP_NETWORK_ADDED;

	*data++ = isp_network->id & 0xff;
	*data++ = (isp_network->id >> 8) & 0xff;
	*data++ = ku_isp_client->isp_client.address;
	*data++ = ku_isp_client->isp_client.port;

	ptap->send(ptap, mbuf);
}

static void proxy_isp_network_added(struct hydra_isp_network *isp_network,
				    struct hydra_isp_client  *isp_client)
{
	struct kernel_user_isp_client *ku_isp_client = (struct kernel_user_isp_client *)isp_client;
	struct hydra_isp_network_id   *isp_network_id;

	os_trace_dbg("%s", __func__);

	isp_network_id = os_alloc(sizeof(*isp_network_id));
	if (isp_network_id == NULL) {
		os_trace_err("ptap: no memory for hydra_isp_network_id");
		return;
	}

	isp_network_id->isp_network = isp_network;

	os_mutex_lock(&ku_isp_client->mutex);
	os_list_add_tail(&ku_isp_client->networks, &isp_network_id->node);
	os_mutex_unlock(&ku_isp_client->mutex);

	forward_isp_network_added(ku_isp_client, isp_network);
}

static void forward_isp_network_removed(struct kernel_user_isp_client *ku_isp_client,
					struct hydra_isp_network      *isp_network)
{
	struct hydra_mbuf *mbuf;
	struct hydra_ptap *ptap = ku_isp_client->ptap;
	uint8_t           *data;
	int               len = 3;

	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		return;
	}

	mbuf->complete = hydra_mbuf_free;
	data = mbuf->data;

	*data++ = ISP_NETWORK_REMOVED;

	*data++ = isp_network->id & 0xff;
	*data++ = (isp_network->id >> 8) & 0xff;

	ptap->send(ptap, mbuf);
}

static void proxy_isp_network_removed(struct hydra_isp_network *isp_network,
				      struct hydra_isp_client  *isp_client)
{
	struct kernel_user_isp_client *ku_isp_client = (struct kernel_user_isp_client *)isp_client;
	struct hydra_isp_network_id   *isp_network_id;

	os_trace_dbg("%s", __func__);

	forward_isp_network_removed(ku_isp_client, isp_network);

	os_mutex_lock(&ku_isp_client->mutex);

	isp_network_id = hydra_isp_find_network_id_from_network(isp_network, &ku_isp_client->networks);
	if(isp_network_id != NULL)
	   os_list_del(&isp_network_id->node);

	os_mutex_unlock(&ku_isp_client->mutex);

	os_free(isp_network_id);
}

static void isp_register_proxy_callbacks(struct hydra_isp_client *isp_client)
{
	isp_client->isp_received = proxy_isp_received;
	isp_client->isp_network_added = proxy_isp_network_added;
	isp_client->isp_network_removed = proxy_isp_network_removed;
}

static void send_rpc_response(struct hydra_ptap *ptap,
			      enum isp_client_rpc rpc_id, int8_t value,
			      struct hydra_isp_client *isp_client)
{
	struct hydra_mbuf *mbuf;
	size_t            len = 2;

	if(rpc_id == ISP_REGISTER_RSP)
		len = 4; /*send address and port assigned*/
	mbuf = hydra_mbuf_alloc(len);
	if (mbuf == NULL) {
		os_trace_err("ptap: no memory for response");
		return;
	}
	mbuf->complete = hydra_mbuf_free;

	mbuf->data[0] = rpc_id;
	mbuf->data[1] = (uint8_t)abs(value);
	if(rpc_id == ISP_REGISTER_RSP){
		mbuf->data[2] = isp_client->address;
		mbuf->data[3] = isp_client->port;
	}
	ptap->send(ptap, mbuf);
}

static void handle_isp_register(struct hydra_ptap *ptap,
				uint8_t           *data)
{
	struct hydra_isp_client       *isp_client;
	struct kernel_user_isp_client *ku_isp_client;
	uint8_t                       ret;

	os_trace_dbg("%s", __func__);

	ku_isp_client = os_alloc(sizeof(*ku_isp_client));
	if (ku_isp_client == NULL) {
		os_trace_err("ptap: no memory for ku_isp_client");
		return;
	}

	ptap->ku_isp_client = ku_isp_client;
	ku_isp_client->ptap = ptap;

	os_list_init(&ku_isp_client->networks);
	os_mutex_init(&ku_isp_client->mutex);

	isp_client = &(ku_isp_client->isp_client);

	/* fill in isp_client */
	isp_client->address = data[0];
	isp_client->port = data[1];
	isp_register_proxy_callbacks(isp_client);

	/* register with the real ISP manager */
	ret = (uint8_t)hydra_isp_register(isp_client);
	/*signed int is type casted to int8 here.
	This ok as error code is not expected to grow to a value which cannot be stored in int8*/
	send_rpc_response(ptap, ISP_REGISTER_RSP, ret,isp_client);
}

static void handle_isp_unregister(struct hydra_ptap *ptap)
{
	struct kernel_user_isp_client *ku_isp_client = ptap->ku_isp_client;

	hydra_isp_unregister(&ku_isp_client->isp_client);

	/* response will terminate user space read thread */
	send_rpc_response(ptap, ISP_UNREGISTER_RSP, 0,&ku_isp_client->isp_client);

	os_mutex_destroy(&ku_isp_client->mutex);
	os_free(ku_isp_client);

	ptap->ku_isp_client = NULL;
}

void handle_mbuf_complete(struct hydra_mbuf * mbuf)
{
   hydra_mbuf_free(mbuf);
}
static void handle_isp_from_host_send(struct hydra_ptap *ptap,
				      uint8_t *data, size_t len)
{
	struct kernel_user_isp_client *ku_isp_client = ptap->ku_isp_client;
	struct hydra_isp_network_id   *isp_network_id;
	struct hydra_mbuf             *mbuf;
	uint16_t                       network_id;
	uint8_t                       dst_addr, dst_port;

	os_trace_dbg("%s", __func__);

	network_id = (data[1] << 8) | data[0];

	os_mutex_lock(&ku_isp_client->mutex);

	isp_network_id = hydra_isp_find_network_id_from_id(network_id, &ku_isp_client->networks);

	if (isp_network_id != NULL) {
		dst_addr = data[2];
		dst_port = data[3];

		mbuf = hydra_mbuf_alloc(len - 4);
		if (mbuf == NULL)
			os_trace_dbg("%s hydra_mbuf_alloc failed", __func__);
		else {
			memcpy(mbuf->data, &data[4], len - 4);
			mbuf->complete = handle_mbuf_complete;
			hydra_isp_from_host_send(isp_network_id->isp_network,
						 &ku_isp_client->isp_client,
						 dst_addr, dst_port, mbuf);
		}
	} else
		os_trace_dbg("%s isp_network_id not found", __func__);

	os_mutex_unlock(&ku_isp_client->mutex);
}

void hydra_isp_force_unregister_client_from_ptap(struct hydra_ptap *ptap)
{
	/* Application might have exited without unregistering cleanly. */
	if (ptap->ku_isp_client)
		handle_isp_unregister(ptap);
}

void hydra_ptap_isp_client_rpc(struct hydra_ptap *ptap,
			       uint8_t rpc_id,
			       uint8_t *buf, size_t len)
{
	switch (rpc_id) {
	case ISP_REGISTER_REQ:
		handle_isp_register(ptap, buf);
		break;
	case ISP_UNREGISTER_REQ:
		handle_isp_unregister(ptap);
		break;
	case ISP_FROM_HOST_SEND_REQ:
		handle_isp_from_host_send(ptap, buf, len);
		break;
	default:
		os_trace_dbg("PTAP ISP CLIENT OPS: wrong ISP message ID");
	}
}
