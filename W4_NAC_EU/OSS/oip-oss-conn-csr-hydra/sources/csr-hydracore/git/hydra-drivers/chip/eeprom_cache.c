/*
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
#if defined(linux) || defined(__KERNEL__)

#else
#pragma warning( disable : 4007)
#pragma warning( disable : 4333)
#endif
#include <oska/all.h>
#include <oska/list.h>
#include <hydra/mbuf.h>
#include <hydra/isp_client.h>
#include <hydra/eeprom_cache.h>
#include <hydra/service_manager.h>
#include <hydra/chip_driver.h>
#include <hydra/service.h>
#include <hydra/ccp.h>
#include <system_prim_8.h>
#include "ftp_prim_8.h"
#include "filename_prim_8.h"
#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "eeprom_cache.tmh"
#endif

uint8_t  glob_dst_addr, glob_dst_port, glob_class_flags=8;

uint32_t glob_sid;

uint16_t g_eeprom_config_layer=2, g_eeprom_data_size=0;

#define CSR_FTP_SIGNAL_ID_NONE (0xFFFF)
#define DATA_SIZE (255)



static void hydra_ftp_from_host_complete(struct hydra_mbuf *mbuf)
{
	hydra_mbuf_free(mbuf);
}

static struct hydra_mbuf *hydra_create_from_host_ftp_mbuf(uint16_t signal_id,
                       size_t   size)
{
	struct hydra_mbuf *mbuf;
	uint8_t           *addr;

	mbuf = hydra_mbuf_alloc(size);
	if (mbuf == NULL)
		return NULL;

	memset(mbuf->data, 0, size);

	addr = mbuf->data;

	if (signal_id != CSR_FTP_SIGNAL_ID_NONE)
		FTP_HEADER_SIGNAL_ID_SET((CsrFtpHeader *)addr, signal_id);

	mbuf->complete = hydra_ftp_from_host_complete;

	return mbuf;
}

static void send_session_create_req(struct hydra_isp_network *isp_network,
                struct hydra_isp_client  *isp_client)
{
	struct hydra_mbuf *mbuf;
	uint16_t          ftp_protocol_version = 0;
	uint16_t          efuse_hash = 0;
	uint8_t           chip_revision = 0;
	uint8_t           chip_variant = 0;
	uint8_t           chip_version = 0;


	struct hydra_eeprom_cache * eeprom_cache =(struct hydra_eeprom_cache *) isp_client->client_data;
	eeprom_cache->eeprom_data_size = 0;


	mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_SESSION_CREATE_REQ,
                      FTP_CTRL_SESSION_CREATE_REQ_BYTE_SIZE);

	FTP_CTRL_SESSION_CREATE_REQ_PACK(mbuf->data,
                ftp_protocol_version,
                glob_class_flags,
                isp_client->port,
                isp_client->address,
                efuse_hash,
                chip_revision,
                chip_variant,
                chip_version);


	hydra_isp_from_host_send(isp_network,
             isp_client,
             glob_dst_addr, glob_dst_port,
             mbuf);
}

static void isp_register_callbacks(struct hydra_isp_client *isp_client);
int global_flag=10;
static void handle_ftp_session_create_cfm(struct hydra_isp_network *isp_network,
                 struct hydra_isp_client  *isp_client,
                 uint8_t                  *data)
{
	struct hydra_mbuf *mbuf;
	uint32_t          session_id;
	uint16_t          class_flags;
	uint8_t           server_addr, server_port;
	uint8_t           result;
	uint8_t           *filespec;



	struct hydra_eeprom_cache * eeprom_cache =(struct hydra_eeprom_cache *) isp_client->client_data;


	result = FTP_CTRL_SESSION_CREATE_CFM_RESULT_GET(data);
	session_id = FTP_CTRL_SESSION_CREATE_CFM_SESSION_ID_GET(data);
	class_flags = FTP_CTRL_SESSION_CREATE_CFM_CLASS_FLAGS_GET(data);
	server_port = FTP_CTRL_SESSION_CREATE_CFM_SERVER_PORT_GET(data);
	server_addr = FTP_CTRL_SESSION_CREATE_CFM_SERVER_ADDRESS_GET(data);


	if(!result)
	{


		{
		glob_dst_addr = server_addr;
		glob_dst_port = 1;
		mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_FILE_OPEN_REQ,
                        FTP_CTRL_FILE_OPEN_REQ_BYTE_SIZE);

		filespec = mbuf->data + FTP_CTRL_FILE_OPEN_REQ_FILESPEC_BYTE_OFFSET;

		FILENAME_CONFIG_PACK(filespec, eeprom_cache->eeprom_config_layer, 0x02, CSR_FILENAME_FORMAT_CONFIG);

		FTP_CTRL_FILE_OPEN_REQ_PACK(mbuf->data, session_id, CSR_FTP_OPEN_MODE_OPEN_EXISTING,
						isp_client->port, isp_client->address);

		hydra_isp_from_host_send(isp_network,
                isp_client,
                glob_dst_addr, glob_dst_port,
                mbuf);

		glob_sid = session_id;
		}
	}
	else
	{
			eeprom_cache->status = ERROR_EEPROM_NOT_PRESENT_OR_UNINTIALIZED;
			os_event_raise(&eeprom_cache->evt, 1);	/* Let driver know about error*/
			handle_ccp_service_advertisement_query_rsp(isp_network->service_manager,eeprom_cache->mbuf);
			hydra_mbuf_free(eeprom_cache->mbuf);
	}
}

static void handle_ftp_file_open_cfm(struct hydra_isp_network *isp_network,
                 struct hydra_isp_client  *isp_client,
                 uint8_t                  *data)
{
	uint32_t          handle;
	uint32_t          size;
	uint8_t           result;
	uint16_t          mtu;
	uint8_t           srv_port, srv_addr;
	struct hydra_mbuf *mbuf;


    struct hydra_eeprom_cache * eeprom_cache =( struct hydra_eeprom_cache *) isp_client->client_data;

	result = FTP_CTRL_FILE_OPEN_CFM_RESULT_GET(data);
	handle = FTP_CTRL_FILE_OPEN_CFM_HANDLE_GET(data);
	size = FTP_CTRL_FILE_OPEN_CFM_SIZE_GET(data);
	mtu = FTP_CTRL_FILE_OPEN_CFM_MTU_GET(data);
	srv_port = FTP_CTRL_FILE_OPEN_CFM_SERVER_PORT_GET(data);
	srv_addr = FTP_CTRL_FILE_OPEN_CFM_SERVER_ADDRESS_GET(data);

	if(!result)
	{
	mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_FILE_READ_REQ,
                      FTP_CTRL_FILE_READ_REQ_BYTE_SIZE);

	FTP_CTRL_FILE_READ_REQ_PACK(mbuf->data, handle, (uint16_t)DATA_SIZE);

	hydra_isp_from_host_send(isp_network,
             isp_client,
             glob_dst_addr, glob_dst_port,
             mbuf);
	}
	else
	{

		os_trace_err("ERROR: CSR_FTP_FILE_OP_FAILURE!!!\n");
		eeprom_cache->status = ERROR_FILE_MISSING;
		os_event_raise(&eeprom_cache->evt, 1);	/* Let driver know about error*/
		handle_ccp_service_advertisement_query_rsp(isp_network->service_manager,eeprom_cache->mbuf);
		hydra_mbuf_free(eeprom_cache->mbuf);/* release this Mbuf as it originated here and it has no destination , therefore should die here*/
	}
}

static void handle_ftp_file_read_cfm(struct hydra_isp_network *isp_network,
                 struct hydra_isp_client  *isp_client,
                 uint8_t                  *data)
{
	uint32_t          handle;
	uint8_t           result;
	uint16_t          data_len;
	struct hydra_mbuf *mbuf;
	struct hydra_eeprom_cache * eeprom_cache =(struct hydra_eeprom_cache *) isp_client->client_data;

	result = FTP_CTRL_FILE_READ_CFM_RESULT_GET(data);
	handle = FTP_CTRL_FILE_READ_CFM_HANDLE_GET(data);
	data_len = FTP_CTRL_FILE_READ_CFM_DATA_LEN_GET(data);

	if(!result){
		mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_FILE_CLOSE_REQ,
                        FTP_CTRL_FILE_CLOSE_REQ_BYTE_SIZE);

		FTP_CTRL_FILE_CLOSE_REQ_PACK(mbuf->data, handle);

		hydra_isp_from_host_send(isp_network,
                isp_client,
                glob_dst_addr, glob_dst_port,
                mbuf);
	}
	else
	{
		eeprom_cache->status = ERROR_FILE_READ_FAILED;
		os_trace_err("ERROR: %s File Read failure!!!\n",__func__);
		os_event_raise(&eeprom_cache->evt, 1);	/* Let driver know about error*/
		handle_ccp_service_advertisement_query_rsp(eeprom_cache->isp_net->service_manager,eeprom_cache->mbuf);
	}
}

static void handle_ftp_file_close_cfm(struct hydra_isp_network *isp_network,
                  struct hydra_isp_client  *isp_client,
                  uint8_t                  *data)
{
	struct hydra_mbuf *mbuf;
	uint32_t          handle;
	uint8_t           result;

	result = FTP_CTRL_FILE_OPEN_CFM_RESULT_GET(data);
	handle = FTP_CTRL_FILE_OPEN_CFM_HANDLE_GET(data);


	mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_SESSION_DESTROY_REQ,
                      FTP_CTRL_SESSION_DESTROY_REQ_BYTE_SIZE);

	FTP_CTRL_SESSION_DESTROY_REQ_PACK(mbuf->data, glob_sid);

	hydra_isp_from_host_send(isp_network,
             isp_client,
             glob_dst_addr, glob_dst_port,
             mbuf);
}

static void handle_ftp_session_destroy_cfm(struct hydra_isp_network *isp_network,
                  struct hydra_isp_client  *isp_client,
                  uint8_t                  *data)
{
	uint32_t session_id;
	uint8_t  result;


	struct hydra_eeprom_cache * eeprom_cache =( struct hydra_eeprom_cache *) isp_client->client_data;


	result = FTP_CTRL_SESSION_DESTROY_CFM_RESULT_GET(data);
	session_id = FTP_CTRL_SESSION_DESTROY_CFM_SESSION_ID_GET(data);


	os_event_raise(&eeprom_cache->evt, 1);	/* Let driver know about error*/

	handle_ccp_service_advertisement_query_rsp(isp_network->service_manager,eeprom_cache->mbuf);
	hydra_mbuf_free(eeprom_cache->mbuf);/* release this Mbuf as it originated here and it has no destination , therefore should die here*/

}

static void proxy_isp_received(struct hydra_isp_network *isp_network,
                struct hydra_isp_client *isp_client,
                uint8_t src_addr, uint8_t src_port,
                struct hydra_mbuf *mbuf)
{
	uint16_t signal_id = FTP_HEADER_SIGNAL_ID_GET((CsrFtpHeader *)mbuf->data);


	struct hydra_eeprom_cache * eeprom_cache =(struct hydra_eeprom_cache *) isp_client->client_data;


	switch (signal_id) {
	case CSR_FTP_SIGNAL_ID_SESSION_CREATE_CFM:
		handle_ftp_session_create_cfm(isp_network, isp_client, mbuf->data);
		break;
	case CSR_FTP_SIGNAL_ID_FILE_OPEN_CFM:
		handle_ftp_file_open_cfm(isp_network, isp_client, mbuf->data);
		break;
	case CSR_FTP_SIGNAL_ID_FILE_READ_CFM:
		handle_ftp_file_read_cfm(isp_network, isp_client, mbuf->data);
		break;
	case CSR_FTP_SIGNAL_ID_FILE_CLOSE_CFM:
		handle_ftp_file_close_cfm(isp_network, isp_client, mbuf->data);
		break;
	case CSR_FTP_SIGNAL_ID_SESSION_DESTROY_CFM:
		handle_ftp_session_destroy_cfm(isp_network, isp_client, mbuf->data);
		break;
	default:
		{
			size_t i;

			for (i = 0; i < mbuf->length; i++)
			{
				eeprom_cache->eeprom_cached_data[eeprom_cache->eeprom_data_size++] = mbuf->data[i];
			}
			/*update status indicating the eeprom_cached_data contains valid data*/
			eeprom_cache->status = ERROR_SUCCESS;
			break;
		}
	}
}

int global_session_created=1;

static void proxy_isp_network_added(struct hydra_isp_network *isp_network,
                struct hydra_isp_client  *isp_client)
{
	struct hydra_eeprom_cache *eeprom_cache= isp_client->client_data;
    eeprom_cache->isp_net = isp_network;

}



void eeprom_cache_create_session(struct hydra_mbuf  *mbuf, struct hydra_chip *chip)
{
	struct hydra_eeprom_cache *eeprom_cache = chip->eeprom_cache;

	eeprom_cache->mbuf = hydra_mbuf_alloc(mbuf->length);
	if (eeprom_cache->mbuf == NULL) {
		os_trace_err("%s mbuf alloc fail", __func__);
		eeprom_cache->status = ERROR_GENERIC;
		os_event_raise(&eeprom_cache->evt, 1);	/* Let driver know about error*/
		handle_ccp_service_advertisement_query_rsp(eeprom_cache->isp_net->service_manager,mbuf);
		return;
	}
	memcpy(eeprom_cache->mbuf->data, mbuf->data, mbuf->length);
	eeprom_cache->mbuf->length = mbuf->length;

	send_session_create_req(eeprom_cache->isp_net, &eeprom_cache->isp_hdl);
}

static void proxy_isp_network_removed(struct hydra_isp_network *isp_network,
                  struct hydra_isp_client  *isp_client)
{
}

static void isp_register_callbacks(struct hydra_isp_client *isp_client)
{

	isp_client->isp_received = proxy_isp_received;
	isp_client->isp_network_added = proxy_isp_network_added;
	isp_client->isp_network_removed = proxy_isp_network_removed;
}

int read_eeprom(struct hydra_chip *chip)
{
	struct hydra_isp_client *isp_client;
	int                     ret;
	int	eeprom_config_layer;

	glob_dst_addr = 0;//curator
	glob_dst_port = 1;//ftp port
	glob_class_flags = CSR_FTP_SERVER_LOCAL;//LOCAL filesystem


	if(chip->eeprom_cache == NULL){
		chip->eeprom_cache = os_alloc(sizeof(struct hydra_eeprom_cache));
		if (chip->eeprom_cache == NULL)
			return -ENOMEM;

		isp_client = &chip->eeprom_cache->isp_ftp_data;
		isp_register_callbacks(isp_client);
		isp_client->address = ISP_ADDR_WILDCARD;/* Let ISP decide what addres to use*/
		isp_client->port = 2;/*1st register isp client for FTP DATA */
		isp_client->client_data = chip->eeprom_cache;

		ret = hydra_isp_register(isp_client);/* Register for FTP_DATA */
		if (ret < 0) {
			os_free(chip->eeprom_cache);
			chip->eeprom_cache = NULL;
			os_trace_err("hydra_isp_register failed\n");
			return 0;
		}


		/* now register ftp control port*/
		isp_client = &chip->eeprom_cache->isp_hdl;
		isp_register_callbacks(isp_client);
		isp_client->address = (&chip->eeprom_cache->isp_ftp_data)->address;/* Use allocated address for FTP_DATA*/
		isp_client->port = 1;/* Now register isp client for FTP control packets*/
		isp_client->client_data = chip->eeprom_cache;/* this is repeat not required*/

		/*Event to notify API we are ready with DATA*/
		os_event_init(&chip->eeprom_cache->evt);
		chip->eeprom_cache->status = ERROR_UNINTIALIZED;/* Status says we were never here before in Advertise_Query_RSP*/

		eeprom_config_layer = hydra_chip_read_configkey(EEPROM_CACHING_FILE_LAYER);
		/* Check if user has new Layer value set using Moodule Params(Modprobe Hydra_core ConfigLayer=X)*/
		if(eeprom_config_layer == INVALID_CONFIG_KEY)
			chip->eeprom_cache->eeprom_config_layer = 2;/* This is Default Layer to be used as per WiFi team*/
		else
			chip->eeprom_cache->eeprom_config_layer = (uint16_t)eeprom_config_layer;

		os_trace_info("Eeprom Cache for WLAN:eeprom_config_layer is %d",chip->eeprom_cache->eeprom_config_layer);

		/* Reset Data Size each time you register*/
		chip->eeprom_cache->eeprom_data_size = 0;

		/*Allocate 2K buffer for Cached Data */
		chip->eeprom_cache->eeprom_cached_data = os_alloc(sizeof(uint8_t)*MAX_CACHE_BUFFER_SIZE);
		if (chip->eeprom_cache->eeprom_cached_data == NULL) {
			os_trace_err("%s Cache buffer alloc fail", __func__);
			os_free(chip->eeprom_cache);
			chip->eeprom_cache = NULL;
			return -ENOMEM;
		}

		ret = hydra_isp_register(isp_client);
		if (ret < 0) {
			isp_client = &chip->eeprom_cache->isp_ftp_data;
			hydra_isp_unregister(isp_client);
			os_free(chip->eeprom_cache->eeprom_cached_data);
			os_free(chip->eeprom_cache);
			chip->eeprom_cache = NULL;
			chip->eeprom_cache->eeprom_cached_data = NULL;
			os_trace_err("Hydra_isp_register failed \n");
			return 0;
		}

	}
	return 0;
}

/**
 * Read the cachecd data from eeprom.
 *
 * This api reads the cached data from eeprom for wifi subsystem.
 *
 * @param service		service object to passed by service driver, returned by hydra
 * @param CachedData(IN)	The buffer in which the data need to be read
                        (or NULL if the size of the buffer needs to be known,
				in that case, buffersize is updated with
				the size of the cached buffer ).
 * @param buffersize(IN/OUT)	Pointer to the buffersize.
 *
 * @param layer(IN)		The layer for which the cached data is being read.
 *
 * @return 			ERROR_SUCCESS
 *				ERROR_EEPROM_NOT_PRESENT_OR_UNINTIALIZED
 *				ERROR_FILE_MISSING
 *				ERROR_INVALID_BUFFER
 *				ERROR_INVALID_LAYER
 *				ERROR_GENERIC
 *
 */

 int hydra_service_cache_eeprom( struct hydra_service *service, uint8_t *CachedData, uint16_t *buffersize, uint16_t layer)
{
	uint16_t i=0;
	static struct hydra_eeprom_cache * eeprom_cache;

	if(NULL != service)
		eeprom_cache =( struct hydra_eeprom_cache *) service->chip->eeprom_cache;
	else
	{
		return ERROR_INVALID_SERVICE;
	}

	if ((eeprom_cache->status == ERROR_UNINTIALIZED)&&(os_event_wait_timed(&eeprom_cache->evt, EEPROM_CACHING_TIMEOUT_MS) == 0))
	{
		os_trace_err("hydra: %s has timed out", __func__);
		return ERROR_GENERIC;
	}
	else
	{
		if((eeprom_cache->status == ERROR_EEPROM_NOT_PRESENT_OR_UNINTIALIZED)||(eeprom_cache->status == ERROR_FILE_MISSING))
			return eeprom_cache->status;

	/*Validate parameters*/
	if(NULL == buffersize)
		return ERROR_INVALID_BUFFER;

	if( eeprom_cache->eeprom_config_layer != layer )
		return ERROR_INVALID_LAYER;

	if(NULL == CachedData)
	{
		if (layer == eeprom_cache->eeprom_config_layer)
		{
			if(NULL!=buffersize)
				*buffersize = eeprom_cache->eeprom_data_size;
			return ERROR_INVALID_BUFFER; /* ERROR_INVALID_BUFFER = 1*/
		}

		return ERROR_INVALID_LAYER;/* ERROR_INVALID_LAYER = 2*/
	}

	if(*buffersize >= eeprom_cache->eeprom_data_size)
	{
		for(i=0;i<eeprom_cache->eeprom_data_size;i++)
		*(CachedData + i) = (uint8_t)eeprom_cache->eeprom_cached_data[i];

		*buffersize = eeprom_cache->eeprom_data_size;
	}
	else
	{
		return ERROR_BUF_SIZE_INSUFFICIENT;
	}

	}
	return ERROR_SUCCESS;
}

void hydra_service_cache_eeprom_module_shutdown(struct hydra_chip *chip)
{
	struct hydra_isp_client *isp_hdl;


	if(NULL != chip->eeprom_cache)
	{
		isp_hdl = &chip->eeprom_cache->isp_hdl;
		hydra_isp_unregister(isp_hdl);
		isp_hdl = &chip->eeprom_cache->isp_ftp_data;
		hydra_isp_unregister(isp_hdl);
		os_free(chip->eeprom_cache->eeprom_cached_data);
		os_free(chip->eeprom_cache);
		chip->eeprom_cache = NULL;
	}
}
