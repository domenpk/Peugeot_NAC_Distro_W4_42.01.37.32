/*
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#ifdef WIN32
#include <windows.h>
#endif

#include <hydra/mbuf.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/ptap.h>
#include <hydra/libptap.h>
#include <hydra/isp_client.h>
#include <hydra/isp_client_service.h>

#include <oska/trace.h>

#define ISP_CLIENT_READ_BUF_SIZE 8192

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

enum isp_user_msg_event{
	ISP_MSG_RECIEVED =1,
	ISP_EXIT_THREAD
};

struct hydra_isp_client_user {
	struct hydra_isp_client *isp_client;
	os_thread_t             read_thread;
	os_thread_t             process_thread;
	bool                    network_removed;
	os_event_t              evt;
	os_event_t              ExitEvent;
	os_event_t              ThreadCleanupEvt;
	os_event_t              msg_evt;
	os_mutex_t              mutex;
	struct os_list          isp_networks;
	hydra_ptap_handle_t     ptap_handle;
	uint8_t                 read_buf[ISP_CLIENT_READ_BUF_SIZE];
	struct os_list          recv_data;
};

struct private_data {
	struct hydra_isp_network *network;
	struct hydra_isp_client *client;
	uint16_t stag;
};

struct hydra_isp_client_user isp_client_user;

static void isp_user_read_thread(void *arg);
static void isp_user_read_process(void *arg);


static struct hydra_isp_network *
hydra_isp_find_network_from_id(uint16_t       network_id,
                struct os_list *networks)
{
	struct os_list_node      *node;
	struct hydra_isp_network *found = NULL;

	/* search network with given id */
	for (node = os_list_head(networks);
        node != os_list_end(networks);
        node = node->next) {
		struct hydra_isp_network *isp_network = (struct hydra_isp_network *)node;

		if (isp_network->id == network_id) {
			found = isp_network;
			break;
		}
	}

	return found;
}

static void build_isp_register(struct hydra_isp_client *isp_client, uint8_t *buf)
{
	*buf++ = PTAP_ISP_CLIENT_RPC & 0xff;
	*buf++ = (PTAP_ISP_CLIENT_RPC >> 8) & 0xff;

	*buf++ = ISP_REGISTER_REQ;

	*buf++ = isp_client->address;

	*buf++ = isp_client->port;
}

static void build_isp_unregister(struct hydra_isp_client *isp_client, uint8_t *buf)
{
	*buf++ = PTAP_ISP_CLIENT_RPC & 0xff;
	*buf++ = (PTAP_ISP_CLIENT_RPC >> 8) & 0xff;

	*buf++ = ISP_UNREGISTER_REQ;

	*buf++ = isp_client->address;

	*buf++ = isp_client->port;
}

static void build_isp_from_host_send(struct hydra_isp_client *isp_client,
                 struct hydra_isp_network *isp_network,
                 uint8_t dst_addr, uint8_t dst_port,
                 uint8_t *buf, struct hydra_mbuf *mbuf)
{
	uint8_t *mbuf_data = mbuf->data;
	size_t  mbuf_len = mbuf->length;
	size_t  i;

	*buf++ = PTAP_ISP_CLIENT_RPC & 0xff;
	*buf++ = (PTAP_ISP_CLIENT_RPC >> 8) & 0xff;

	*buf++ = ISP_FROM_HOST_SEND_REQ;

	*buf++ = isp_network->id & 0xff;
	*buf++ = (isp_network->id >> 8) & 0xff;

	*buf++ = dst_addr;

	*buf++ = dst_port; // optimize this: Can keep rpc buffer in mbuf itself

	for (i = 0; i < mbuf_len; i++)
		*buf++ = *mbuf_data++;
}

int  hydra_isp_register(struct hydra_isp_client *isp_client)
{
	struct hydra_isp_client_user *isp_cu;
	size_t                       rpc_len = 5;
	uint8_t                      *rpc_buf;
	int                           ret;
	uint16_t                      status = 0;

	if(isp_client == NULL){
		return -EINVAL;
	}
	if((isp_client->isp_network_added == NULL)||(isp_client->isp_received == NULL)
		||(isp_client->isp_network_removed== NULL)){
		return -EINVAL;
	}


	os_trace_dbg("%s\n", __func__);

	isp_cu = os_alloc(sizeof(*isp_cu));
	if (isp_cu == NULL)
		goto fail1;

	isp_cu->isp_client = isp_client;
	isp_client->priv = isp_cu;
	os_list_init(&isp_cu->isp_networks);
	os_mutex_init(&isp_cu->mutex);
	os_list_init(&isp_cu->recv_data);

	isp_cu->ptap_handle = hydra_ptap_open();
	if (isp_cu->ptap_handle == NULL) {
		os_trace_dbg("ERROR: failed to open ptap device");
		goto fail2;
	}

	os_event_init(&isp_cu->evt);
	os_event_init(&isp_cu->ExitEvent);
	os_event_init(&isp_cu->ThreadCleanupEvt);
	os_event_init(&isp_cu->msg_evt);
	isp_cu->network_removed = false;
	os_thread_create(&isp_cu->process_thread, "process", isp_user_read_process, isp_cu);
	os_thread_create(&isp_cu->read_thread, "read", isp_user_read_thread, isp_cu);

	rpc_buf = os_alloc(rpc_len);
	if (rpc_buf != NULL) {
		build_isp_register(isp_client, rpc_buf);
		ret = hydra_ptap_write(isp_cu->ptap_handle, rpc_buf, rpc_len);
		if(ret <0){
			os_trace_dbg("ERROR: hydra_ptap_write returned %d",ret);
		}
		else{
			status = os_event_wait(&isp_cu->evt);
		}
		os_free(rpc_buf);
	}
	else
		goto fail2;

	return -(status -1); /*remove offset*/

fail2:
	os_free(isp_cu);
fail1:
	return -ENOMEM;
}

void  hydra_isp_unregister(struct hydra_isp_client *isp_client)
{
	struct hydra_isp_client_user *isp_cu = (struct hydra_isp_client_user *)isp_client->priv;
	size_t                       rpc_len = 5;
	uint8_t                      *rpc_buf;
	int                          ret =0;
	printf("hydra_isp_unregister called\n");

	if(isp_cu == NULL)
		return;

	rpc_buf = os_alloc(rpc_len);
	if(rpc_buf == NULL)
		return;


	build_isp_unregister(isp_client, rpc_buf);
	ret = hydra_ptap_write(isp_cu->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
		os_trace_dbg("ERROR: hydra_ptap_write returned %d",ret);
        }
	else{

	/* wait before freeing the resources */
       os_event_wait(&isp_cu->ExitEvent);
		printf("hydra_isp_unregister Coming out of wait first time\n");
       os_thread_stop(&isp_cu->read_thread, NULL);
	}
	os_free(rpc_buf);
	os_mutex_destroy(&isp_cu->mutex);
	os_event_wait(&isp_cu->ThreadCleanupEvt);
	printf("hydra_isp_unregister Coming out of wait second time\n");
	os_free(isp_cu);
}

void  hydra_isp_from_host_send(struct hydra_isp_network *isp_network,
                struct hydra_isp_client *isp_client,
                uint8_t dst_addr, uint8_t dst_port,
                struct hydra_mbuf *mbuf)
{
	struct hydra_isp_client_user *isp_cu;
	size_t                       rpc_len;
	uint8_t                      *rpc_buf;
	int                          ret;

	if((isp_network == NULL)||(isp_client == NULL)||(mbuf == NULL))
		return;

	isp_cu = (struct hydra_isp_client_user *)isp_client->priv;
	rpc_len = 7 + mbuf->length;

	rpc_buf = os_alloc(rpc_len);

	build_isp_from_host_send(isp_client, isp_network, dst_addr, dst_port,
             rpc_buf, mbuf);

	ret = hydra_ptap_write(isp_cu->ptap_handle, rpc_buf, rpc_len);
	if(ret <0){
		mbuf->status = HYDRA_MBUF_STATUS_FAILED;
		os_trace_dbg("ERROR: hydra_ptap_write returned %d",ret);
    }
	else{
		mbuf->status = HYDRA_MBUF_STATUS_OK;
	}
	/*This means that mbuf was sent to kernel without error
    Any subsequent error in kernel will be handled there*/
	os_free(rpc_buf);
}

static void handle_isp_register_rsp(struct hydra_isp_client_user *isp_cu,
                struct hydra_mbuf* mbuf)
{
	uint8_t status = 0;
	status = mbuf->data[1];
	if(status == 0){ /*Success*/
		isp_cu->isp_client->address = mbuf->data[2];
		isp_cu->isp_client->port = mbuf->data[3];
	}
	/*Offset status by one so that we dont have to signal 0 event*/
	os_event_raise(&isp_cu->evt, status+1);
}

static void handle_isp_unregister_rsp(struct hydra_isp_client_user *isp_cu,
                  uint8_t *data, size_t len)
{
	printf("handle_isp_unregister_rsp\n");
	os_event_raise(&isp_cu->ExitEvent, 1);
}

static void handle_isp_received(struct hydra_isp_client_user *isp_cu,
				struct hydra_mbuf *mbuf)
{
	struct hydra_isp_network *isp_network;
	uint16_t                 network_id;
	uint8_t                  src_addr, src_port;

	network_id = (mbuf->data[2] << 8) | mbuf->data[1];
	src_addr = mbuf->data[3];
	src_port = mbuf->data[4];
	hydra_mbuf_pull( mbuf, 5);

	os_mutex_lock(&isp_cu->mutex);
	isp_network = hydra_isp_find_network_from_id(network_id, &isp_cu->isp_networks);
	os_mutex_unlock(&isp_cu->mutex);

	isp_cu->isp_client->isp_received(isp_network, isp_cu->isp_client,
                src_addr, src_port, mbuf);
}

static void handle_isp_network_added(struct hydra_isp_client_user *isp_cu,
                 uint8_t *data, size_t len)
{
	struct hydra_isp_network *isp_network;

	isp_network = os_alloc(sizeof(*isp_network));
	if (isp_network == NULL)
		return;

	isp_network->id = (data[1] << 8) | data[0];
	isp_cu->isp_client->address = data[2];
        isp_cu->isp_client->port = data[3];

	os_mutex_lock(&isp_cu->mutex);
	os_list_add_tail(&isp_cu->isp_networks, &isp_network->node);
	os_mutex_unlock(&isp_cu->mutex);

	isp_cu->isp_client->isp_network_added(isp_network, isp_cu->isp_client);
}

static void handle_isp_network_removed(struct hydra_isp_client_user *isp_cu,
                   uint8_t *data, size_t len)
{
	struct hydra_isp_network *isp_network;
	uint16_t                 network_id;

	network_id = (data[1] << 8) | data[0];

	os_mutex_lock(&isp_cu->mutex);
	isp_cu->network_removed = true;
	isp_network = hydra_isp_find_network_from_id(network_id, &isp_cu->isp_networks);
	if(isp_network != NULL)
         os_list_del(&isp_network->node);
	os_mutex_unlock(&isp_cu->mutex);

	isp_cu->isp_client->isp_network_removed(isp_network, isp_cu->isp_client);

	os_free(isp_network);
}
static void isp_user_drain_recv_data(struct os_list *recv_data)
{
    struct os_list_node  *node;
	static int del_cnt = 0;
	if(os_list_empty(recv_data))
		return;
	for (node = os_list_head(recv_data);
        node != os_list_end(recv_data); ) {
          struct hydra_mbuf *mbuf =  (struct hydra_mbuf*)node;
			node = node->next;
			os_list_del(&mbuf->node);
			printf("Deleting mbuf and count is %d\n",++del_cnt);
			if(mbuf->buf)
             hydra_mbuf_free(mbuf);

	}
}

static void isp_user_read_process(void *arg)
{
   struct hydra_isp_client_user  *isp_cu = arg;
      uint8_t                      sig_id;
	size_t                       len;
	uint8_t                      *buf = NULL;//&(isp_cu->read_buf[1]);
	struct hydra_mbuf            *mbuf;
	uint16_t                     evt_id;

   printf("isp_user_read_process started \n");
   for(;;){
      if (os_thread_should_stop(&isp_cu->process_thread)){
			printf("os_thread_should_stop in Process thread  \n");
			hydra_ptap_close(isp_cu->ptap_handle);
			break;
      }
         evt_id = os_event_wait(&isp_cu->msg_evt);
      if(evt_id == ISP_EXIT_THREAD){
            printf("recieved  ISP_EXIT_THREAD\n");
			hydra_ptap_close(isp_cu->ptap_handle);
         break;
      }
      if(os_list_empty(&isp_cu->recv_data)){
            continue;
      }
     do{
         os_mutex_lock(&isp_cu->mutex);
         mbuf = (struct hydra_mbuf*)os_list_head(&isp_cu->recv_data);
		os_list_del(&mbuf->node);
         os_mutex_unlock(&isp_cu->mutex);
         if((mbuf == NULL)||mbuf->length==0){
			printf("length is 0 or mbuf is null\n");
               continue;
         }
         len = mbuf->length;

         sig_id = mbuf->data[0];
         buf = &mbuf->data[1];
		if (len == 0)
			break;
		len--;
		switch (sig_id) {
		case ISP_REGISTER_RSP:
			handle_isp_register_rsp(isp_cu,mbuf);
			break;
		case ISP_UNREGISTER_RSP:
			handle_isp_unregister_rsp(isp_cu, buf, len);
			break;
		case ISP_RECEIVED:
			handle_isp_received(isp_cu, mbuf);

			break;
		case ISP_NETWORK_ADDED:
			handle_isp_network_added(isp_cu, buf, len);
			break;
		case ISP_NETWORK_REMOVED:
			handle_isp_network_removed(isp_cu, buf, len);
			break;
		}

		hydra_mbuf_free(mbuf);
        }while(!os_list_empty(&isp_cu->recv_data));
      }
	printf("Exiting process trhead \n");
   isp_user_drain_recv_data(&isp_cu->recv_data);
   os_event_raise(&isp_cu->ThreadCleanupEvt, 1);
}

static void isp_user_read_thread(void *arg)
{
	struct hydra_isp_client_user *isp_cu = arg;
	size_t                       len = ISP_CLIENT_READ_BUF_SIZE;
	int                          ret =0;
	struct hydra_mbuf            *mbuf = NULL;
	uint8_t                      sig_id;
	int dont_read = 0;
	printf("Read thread started \n");
	for (;; ) {

		if (os_thread_should_stop(&isp_cu->read_thread)){
			printf("recieved os thread stop in read thread\n");
			os_event_raise(&isp_cu->msg_evt,ISP_EXIT_THREAD );
			os_thread_stop(&isp_cu->process_thread, NULL);
			break;
		}
		if(!dont_read){
			mbuf = hydra_mbuf_alloc(ISP_CLIENT_READ_BUF_SIZE);
			if(mbuf == NULL){
				break;
			}
			len = ISP_CLIENT_READ_BUF_SIZE;

			ret = hydra_ptap_read(isp_cu->ptap_handle, mbuf->data, &len);
			if(ret <0){
				hydra_mbuf_free(mbuf);
				continue;
			}
			sig_id = mbuf->data[0];
			mbuf->length = len;
			mbuf->complete = hydra_mbuf_free;
			os_mutex_lock(&isp_cu->mutex);
			os_list_add_tail(&isp_cu->recv_data,&mbuf->node);
			os_mutex_unlock(&isp_cu->mutex);
			os_event_raise(&isp_cu->msg_evt,ISP_MSG_RECIEVED );
			if(ISP_UNREGISTER_RSP == sig_id){
				printf("Read thread found Unreg_rsp\n");
				dont_read = 1;
			}
		}
	}
	printf("Exiting read thread\n");
}

/* Handle CCP responses */
static void ccp_received(struct hydra_isp_network *isp_network,
			struct hydra_isp_client *isp_client,
			uint8_t src_addr, uint8_t src_port,
			struct hydra_mbuf *mbuf)
{
	/* Get our subservice record */
	struct hydra_isp_subservice_record *subservice =
		(struct hydra_isp_subservice_record *)(isp_client->client_data);

	/* Get our private data */
	struct private_data *private_data =
		(struct private_data *)(subservice->private_data);

	if (!private_data) {
		os_trace_dbg("ccp_received() after unregister?");
		return;
	}

	if (src_addr != ISP_ADDR_CURATOR) {
		os_trace_dbg("ccp_received(addr=%d)", src_addr);
		return;
	}
	/* Tragic that src_port doesn't work, so we can't tell if this is CCP */

	if (mbuf->length == 0) {
		os_trace_dbg("ccp_received(mbuf->length=0)");
		return;
	}

	switch (mbuf->data[0]) {
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_RSP:
		/* Return version info */
		if (subservice->version)
			subservice->version(CCP_SUBSYSTEM_VERSION_RSP_HW_VERSION_GET(mbuf->data),
				CCP_SUBSYSTEM_VERSION_RSP_FW_ROM_VERSION_GET(mbuf->data),
				CCP_SUBSYSTEM_VERSION_RSP_PATCHED_FW_VERSION_GET(mbuf->data),
				(const char *)(CCP_SUBSYSTEM_VERSION_RSP_ID_STRING_BYTE_OFFSET
					+ mbuf->data));
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_START_PENDING_RSP:
		/* Read service provider */
		private_data->stag = CCP_SERVICE_START_PENDING_RSP_STAG_GET(mbuf->data);
		subservice->addr = (IspAddr)(mbuf->data[4] & 0x1F);
		break;

	case CSR_CCP_SIGNAL_ID_SERVICE_START_CFM:
		/* Set network & client - allows hydra_isp_subservice_stop() */
		private_data->network = isp_network;
		private_data->client = isp_client;

		/* Started ok */
		if (subservice->status)
			subservice->status(subservice, true,
					CSR_CCP_SERVICE_REASON_SUCCESS);
		/* Version required? */
		if (subservice->version) {
			/* down curator i ccp subsystem_version_req wlan 0 */
			mbuf = hydra_mbuf_alloc(4);
			mbuf->data[0] = CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_REQ;
			mbuf->data[1] = 0x00;
			mbuf->data[2] = (uint8_t)subservice->type;
			mbuf->data[3] = 0x00;

			isp_client->isp_received = ccp_received;
			hydra_isp_from_host_send(isp_network,
             isp_client,
             ISP_ADDR_CURATOR,
             isp_client->port,
             mbuf);
			hydra_mbuf_free(mbuf);
		}
		break;

	case CSR_CCP_SIGNAL_ID_SERVICE_START_FAILURE_CFM:
		/* Start failed */
		if (subservice->status)
			subservice->status(subservice, false,
					CCP_SERVICE_START_FAILURE_CFM_STATUS_GET(mbuf->data));
		/* Close network */
		hydra_isp_unregister(isp_client);
		break;

	case CSR_CCP_SIGNAL_ID_SERVICE_STOP_CFM:
		/* Clear network & client - prevents subservice_stop() */
		private_data->network = NULL;
		private_data->client = NULL;

		/* Stopped ok */
		if (subservice->status)
			subservice->status(subservice, false,
					CSR_CCP_SERVICE_REASON_SUCCESS);
		/* Close network */
		os_trace_dbg("hydra_isp_unregister()\n");
		hydra_isp_unregister(isp_client);
		break;

	case CSR_CCP_SIGNAL_ID_SERVICE_STOP_FAILURE_CFM:
		/* Stop failed */
		if (subservice->status)
			subservice->status(subservice, true,
					CCP_SERVICE_STOP_FAILURE_CFM_STATUS_GET(mbuf->data));
		break;

	default:
		os_trace_dbg("ccp_received(signal=%d)\n", mbuf->data[0]);
		break;
	}
}

/* CCP network up */
static void ccp_network_added(struct hydra_isp_network *isp_network,
			struct hydra_isp_client *isp_client)
{
	struct hydra_mbuf *mbuf;

	/* Get our subservice record */
	struct hydra_isp_subservice_record *subservice =
		(struct hydra_isp_subservice_record *)(isp_client->client_data);

	/* Tell CCP to start subservice */
	/*
	% sapconnect curator loopback
	% display b
	% down curator i ccp service_start_req any 1 wlan 0 0 0
	15:38:37.447 > pdu (18 bytes):
	00 00 00 FF FF FF 00 00 03 01 00 02 19 00 3F 08 ..............?.
	00 00                                           ..
	*/
	mbuf = hydra_mbuf_alloc(6);
	mbuf->data[0] = CSR_CCP_SIGNAL_ID_SERVICE_START_REQ;
	mbuf->data[1] = 0x00;
	mbuf->data[2] = CCP_SERVICE_PROVIDER_ANY
			| (uint8_t)(subservice->index << 5);
	mbuf->data[3] = (uint8_t)(subservice->type << 2);
	mbuf->data[4] = 0x00;
	mbuf->data[5] = 0x00;

	isp_client->isp_received = ccp_received;
	hydra_isp_from_host_send(isp_network,
				isp_client,
				ISP_ADDR_CURATOR, isp_client->port,
				mbuf);

	hydra_mbuf_free(mbuf);
}

/* CCP network down */
static void ccp_network_removed(struct hydra_isp_network *isp_network,
				struct hydra_isp_client *isp_client)
{
	/* Get our subservice record */
	struct hydra_isp_subservice_record *subservice =
		(struct hydra_isp_subservice_record *)(isp_client->client_data);

	/* Release our private data */
	free(subservice->private_data);
	subservice->private_data = NULL;

	/* Tell our client that we're closed now */
	if (subservice->release)
		subservice->release(subservice);
}

bool hydra_isp_subservice_start(struct hydra_isp_subservice_record *subservice)
{
	int rc;

	struct private_data *private_data;
	struct hydra_isp_client *ccp;

	/* Allocate and fill-in our private data */
	private_data = malloc(sizeof(*private_data));
	if (private_data != NULL) {
		memset(private_data, 0, sizeof(*private_data));

		/* Allocate and fill-in a CCP client */
		ccp = malloc(sizeof(*ccp));
		if (ccp != NULL) {
			memset(ccp, 0, sizeof(*ccp));

			ccp->address = ISP_ADDR_WILDCARD;
			ccp->port = ISP_PORT_MAPPING_ENUM_CCP;
			ccp->isp_network_added = ccp_network_added;
			ccp->isp_network_removed = ccp_network_removed;
			ccp->client_data = subservice;

			/* Register CCP client */
			subservice->private_data = private_data;
			rc = hydra_isp_register(ccp);
			if (rc == 0)
				return true;

			/* Something went wrong... */
			os_trace_dbg("hydra_isp_register() returned %d", rc);
			free(ccp);
		}
		free(private_data);
	}
	return false;
}

bool hydra_isp_subservice_stop(struct hydra_isp_subservice_record *subservice)
{
	/* Get our private data */
	struct private_data *private_data =
		(struct private_data *)(subservice->private_data);

	/* Tell CCP to stop subservice */
	struct hydra_mbuf *mbuf = hydra_mbuf_alloc(8);

	/* Check we started ok */
	if (!mbuf || !private_data || !private_data->network || !private_data->client)
	{
		if(mbuf)
			hydra_mbuf_free(mbuf);
		return false;
	}

	/*
	% sapconnect curator loopback
	% display b
	% down curator i ccp service_stop_req 0x1234 0 0
	10:14:55.045 > pdu (20 bytes):
	00 00 00 FF FF FF 00 00 03 01 00 02 29 00 34 12 ............).4.
	00 00 00 00                                     ....
	*/
	mbuf->data[0] = CSR_CCP_SIGNAL_ID_SERVICE_STOP_REQ;
	mbuf->data[1] = 0x00;
	CCP_SERVICE_STOP_REQ_STAG_SET(mbuf->data, private_data->stag);
	mbuf->data[4] = 0x00;
	mbuf->data[5] = 0x00;
	mbuf->data[6] = 0x00;
	mbuf->data[7] = 0x00;

	hydra_isp_from_host_send(private_data->network,
				private_data->client,
				ISP_ADDR_CURATOR, private_data->client->port,
				mbuf);

	hydra_mbuf_free(mbuf);

	return true;
}
