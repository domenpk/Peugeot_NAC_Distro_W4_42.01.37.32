/*
 * Hydra driver -- File Server.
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

#include <hydra/chip_driver.h>
#include <hydra/service.h>
#include <hydra/service_manager.h>
#include <hydra/isp_client.h>
#include <hydra/file_server.h>
#include <hydra/file.h>

#include <system_prim_8.h>
#include <ftp_prim_8.h>
#include <filename_prim_8.h>

#include <oska/trace.h>
#include <oska/mutex.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "file_server.tmh"
#endif

#define UNUSED(x) ((void)(x))

#define CSR_ISP_MTU_MAX (4096)
#define FILE_CONFIG 0
#define FILE_PATCH   1
#define FILE_LAYER0_YES 1
#define FILE_LAYER0_NO  0
#define FW_SUBDIR_SUFFIX_SZ (128)

#if defined(linux) && defined(__KERNEL__) && defined(HYDRA_ENABLE_FW_SUBDIR)
struct map_t {
	uint8_t chip_ver;
	char    *name;
};

static struct map_t map[] = { { 0x44, "s5n2230" } };

static char *chip_ver_to_name(uint8_t chip_ver)
{
	int i, sz;

	sz = sizeof(map) / sizeof(struct map_t);

	for (i = 0; i < sz; i++)
		if (map[i].chip_ver == chip_ver)
			return map[i].name;

	return NULL;
}
#endif

static struct hydra_file_server *file_server;

static bool hydra_session_compare(struct os_list_node *node, void *arg)
{
	struct hydra_session *ses = (struct hydra_session *)node;
	uint32_t             sid = *(uint32_t *)arg;

	return ses->sid == sid;
}

static bool hydra_file_compare(struct os_list_node *node, void *arg)
{
	struct hydra_file *file = (struct hydra_file *)node;
	uint32_t          fid = *(uint32_t *)arg;

	return file->fid == fid;
}

static void hydra_ftp_from_host_complete(struct hydra_mbuf *mbuf)
{
	hydra_fs_trace("%s", __func__);

	hydra_mbuf_free(mbuf);
}

static struct hydra_mbuf *hydra_create_from_host_ftp_mbuf(uint16_t signal_id,
							  size_t   size)
{
	struct hydra_mbuf *mbuf;
	uint8_t           *addr;

	hydra_fs_trace("%s", __func__);

	mbuf = hydra_mbuf_alloc(size);
	if (mbuf == NULL)
		return NULL;

	memset(mbuf->data, 0, size);

	addr = mbuf->data;
	FTP_HEADER_SIGNAL_ID_SET((CsrFtpHeader *)addr, signal_id);

	mbuf->complete = hydra_ftp_from_host_complete;

	return mbuf;
}

static void handle_ftp_session_create_req(
	struct hydra_file_server *file_server,
	struct hydra_isp_client  *isp_hdl,
	struct hydra_isp_network *network_hdl,
	uint8_t                  *data)
{
	struct hydra_mbuf    *mbuf;
	struct hydra_session *ses;
	uint16_t             class_flags;
	uint8_t              cli_addr, ctrl_port;
	uint8_t              chip_ver, chip_var, chip_rev;
	uint16_t             efuse_hash;
	uint8_t              result = CSR_FTP_RESULT_SUCCESS;

	hydra_fs_trace("%s", __func__);

	class_flags = FTP_CTRL_SESSION_CREATE_REQ_CLASS_FLAGS_GET(data);
	ctrl_port = FTP_CTRL_SESSION_CREATE_REQ_CLIENT_PORT_GET(data);
	cli_addr = FTP_CTRL_SESSION_CREATE_REQ_CLIENT_ADDRESS_GET(data);

	efuse_hash = FTP_CTRL_SESSION_CREATE_REQ_EFUSE_HASH_GET(data);
	chip_ver = FTP_CTRL_SESSION_CREATE_REQ_CHIP_VERSION_GET(data);
	chip_var = FTP_CTRL_SESSION_CREATE_REQ_CHIP_VARIANT_GET(data);
	chip_rev = FTP_CTRL_SESSION_CREATE_REQ_CHIP_REVISION_GET(data);
	os_trace_info("efuse_hash 0x%02x, chip_ver 0x%x, chip_var 0x%x, chip_rev 0x%x",
		      efuse_hash, chip_ver, chip_var, chip_rev);

	ses = os_alloc(sizeof(*ses));
	if (ses == NULL) {
		os_trace_err("%s alloc fail", __func__);
		return;
	}

	mbuf = hydra_create_from_host_ftp_mbuf(
		CSR_FTP_SIGNAL_ID_SESSION_CREATE_CFM,
		FTP_CTRL_SESSION_CREATE_CFM_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("%s alloc fail", __func__);
		os_free(ses);
		return;
	}

	ses->cli_addr = cli_addr;
	ses->ctrl_port = ctrl_port;
	ses->chip_ver = chip_ver;
	ses->chip_var = chip_var;
	ses->chip_rev = chip_rev;
	ses->efuse_hash = efuse_hash;
	ses->sid = ++file_server->last_sid;
	os_list_add_tail(&file_server->sessions, &ses->node);

	if (network_hdl->service_manager->curator->chip->efuse_hash == INVALID_EFUSE_HASH)
		network_hdl->service_manager->curator->chip->efuse_hash = efuse_hash;

	FTP_CTRL_SESSION_CREATE_CFM_PACK(mbuf->data, ses->sid, class_flags,
					 file_server->srv_port,
					 file_server->srv_addr, result);

	hydra_isp_from_host_send(network_hdl, isp_hdl, cli_addr, ctrl_port,
				 mbuf);
}

static void close_opened_files(struct hydra_file_server *file_server,struct hydra_session *ses)
{
    struct os_list_node      *node;
	struct hydra_file        *file;

	for (node = os_list_head(&file_server->files); node != os_list_end(&file_server->files);node = node->next) {
		if( node == NULL ){
			break;
		}
		file = (struct hydra_file *)node;
		if (file->ses == ses){
			os_trace_info("Closing file in session_destroy");
#ifndef HYDRA_FS_MULTILAYER_DISABLE
			/* We did all these operations in memory. Free the memory */
			if(file->type == FILE_PATCH || file->layer0_request == FILE_LAYER0_NO)
				hydra_file_close(file->fh);
			else
		        os_free(file->buf_handle);
#else
			hydra_file_close(file->fh);
#endif
			os_list_del(&file->node);
                     os_free(file);
		}
	}
}

static void handle_ftp_session_destroy_req(
	struct hydra_file_server *file_server,
	struct hydra_isp_client  *isp_hdl,
	struct hydra_isp_network *network_hdl,
	uint8_t                  *data)
{
	struct hydra_mbuf    *mbuf;
	struct hydra_session *ses;
	uint32_t             sid;
	uint8_t              result = CSR_FTP_RESULT_SUCCESS;

	hydra_fs_trace("%s", __func__);

	sid = FTP_CTRL_SESSION_DESTROY_REQ_SESSION_ID_GET(data);

	ses = (struct hydra_session *)os_list_find(&file_server->sessions,
						   hydra_session_compare,
						   &sid);
	if (ses == NULL) {
		os_trace_err("No matching session for destroy request");
		return;
	}
	close_opened_files(file_server,ses);

	mbuf = hydra_create_from_host_ftp_mbuf(
		CSR_FTP_SIGNAL_ID_SESSION_DESTROY_CFM,
		FTP_CTRL_SESSION_DESTROY_CFM_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("%s alloc fail", __func__);
		goto done;
	}

	FTP_CTRL_SESSION_DESTROY_CFM_PACK(mbuf->data, sid, result);

	hydra_fs_trace("cli_addr=%d, ctrl_port=%d", ses->cli_addr,
		       ses->ctrl_port);

	hydra_isp_from_host_send(network_hdl, isp_hdl, ses->cli_addr,
				 ses->ctrl_port, mbuf);
done:
	os_list_del(&ses->node);
	os_free(ses);

	if (os_list_empty(&file_server->sessions))
		file_server->last_sid = 0;
}

#ifndef HYDRA_FS_MULTILAYER_DISABLE
/* This function will open maximum possible layers(16) config files for a subsystem, and concatenate all
 * the entries of all the config files into one. The final chunk of all settings will have file header as 0. */
static void *hydra_file_concatenate(uint8_t *file_spec, struct hydra_service *curator, size_t *size,struct hydra_session *ses)
{
	CsrFilenameConfig filename_config;
	void              *fh = NULL;
	uint32_t          i = 0, ret = 0, offset = 0;
	uint8_t           *data = NULL;
	uint32_t		  total_size = 0;
	uint16_t          file_found = 0;
	FILENAME_CONFIG_UNMARSHALL(file_spec, &filename_config);
	for(i=0; i<16; i++){
		filename_config.number = (uint8_t)i;
		fh = hydra_file_config_open(curator, filename_config, size,ses);
		if(fh){
			/* Layer0 file present? Ignore the file and log a warning */
			if (i == 0) {
				os_trace_warn("Config Layer 0 file subsys%d_config%d.hcf present, This file will be ignored!!",
											filename_config.subsystem, filename_config.number);
				hydra_file_close(fh);
				continue;
			}
			total_size += *size;
			hydra_file_close(fh);
			file_found |= (1 << i);
		}
	}
	if (!total_size)
		return NULL;

	data = (uint8_t*)os_alloc(total_size);
	if (!data){
		os_trace_err("hydra file server: not enough memory to merge config files of all layers, aborting setup");
		return NULL;
	}

	for (i = 1; i < 16; i++) {
		if (file_found & (1 << i)) {
			/* Go through 16 config files. If found more than one, strip the file header and merge with the contents
			 * of the first (config0) file*/
			filename_config.number = (uint8_t)i;

			fh = hydra_file_config_open(curator, filename_config, size,ses);

			if (fh) {
				ret = hydra_file_read(fh, (uint16_t)*size, &data[offset]);
				if (ret + offset <= total_size) {
					if (offset != 0 && ret > 8) {
						/* Removing the file header part which is 8 bytes */
						memmove(&data[offset], &data[offset + 8], ret - 8);
						ret = ret - 8;
						offset += ret;
					} else
						/* This is the first file (config0) */
						offset += ret;
				} else
					os_trace_err("hydra file_server: not enough memory to concatenate all config files");
				hydra_file_close(fh);
			}
		}
	}
	/* If we have some data to send, we prefix it with file header 0 */
	data[0] = 0x0;
	data[1] = 0x0;
	data[2] = 0x0;
	data[3] = 0x0;
	data[4] = 0x0;
	data[5] = (uint8_t) filename_config.subsystem;
	data[6] = 0x0;
	data[7] = 0x1;

	*size = offset;

	if (offset == 0) {
		os_free(data);
		data = NULL;
	}

	return (void *)data;
}
#endif

static void handle_ftp_file_open_req(struct hydra_file_server *file_server,
				     struct hydra_isp_client  *isp_hdl,
				     struct hydra_isp_network *network_hdl,
				     uint8_t                  *data)
{
	struct hydra_service_manager *service_manager =
		network_hdl->service_manager;
	struct hydra_service         *curator = service_manager->curator;
	struct hydra_mbuf            *mbuf;
	struct hydra_session         *ses;
	struct hydra_file            *file = NULL;
	void                         *fh = NULL;
	uint32_t                     sid, fid = 0;
	size_t                       size = 0;
	uint8_t                      data_port;
	uint8_t                      result;
	uint8_t                      filename_fmt;
	uint32_t                     type = 0;
	CsrFilenameConfig            filename_config;
	uint8_t                      *file_spec = data +
						  FTP_CTRL_FILE_OPEN_REQ_FILESPEC_BYTE_OFFSET;

	hydra_fs_trace("%s", __func__);

	sid = FTP_CTRL_FILE_OPEN_REQ_SESSION_ID_GET(data);
	data_port = FTP_CTRL_FILE_OPEN_REQ_CLIENT_PORT_GET(data);

	ses = (struct hydra_session *)os_list_find(&file_server->sessions,
						   hydra_session_compare,
						   &sid);
	if (ses == NULL) {
		os_trace_err("No matching session for open request");
		return;
	}

	/*
	 * Work around for WLAN_SYS ROM problem (B-114266). It sends
	 * the control port rather than the client data port. In this
	 * case fallback to default data port.
	 */
	if (data_port == ses->ctrl_port) {
		os_trace_warn(
			"Warning: Requested data port %d clash with control port. Data port fallbacks to %d",
			data_port, ISP_PORT_MAPPING_ENUM_FTP_DATA);
		data_port = ISP_PORT_MAPPING_ENUM_FTP_DATA;
	}

	/* Determine file name from file spec */
	filename_fmt = FILENAME_PATCH_FORMAT_GET(file_spec);
	if (filename_fmt == CSR_FILENAME_FORMAT_PATCH) {
		CsrFilenamePatch filename_patch;
		FILENAME_PATCH_UNMARSHALL(file_spec, &filename_patch);

		/*
		 * If this is a patch request from Curator set the fw subdir
		 * name to use in subsequent file requests.
		 */
#if defined(linux) && defined(__KERNEL__) && defined(HYDRA_ENABLE_FW_SUBDIR)
		if (filename_patch.subsystem == CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR) {
			char *name, *chipname;

			chipname = chip_ver_to_name(ses->chip_ver);
			if (chipname == NULL) {
				os_trace_err("No matching name for chip_ver 0x%02X", ses->chip_ver);
				return;
			}

			name = os_alloc(strlen(chipname) + FW_SUBDIR_SUFFIX_SZ + 1);
			if (!name)
				return;
			sprintf(name, "%s_%1d%1d%04X", chipname,
				ses->chip_rev, ses->chip_var,
				filename_patch.fw_version);

			hydra_service_set_fw_subdir(curator, name);
			os_free(name);
		}
#endif
		fh = hydra_file_patch_open(curator, filename_patch, &size,ses);
		type = FILE_PATCH;
	}

	if (filename_fmt == CSR_FILENAME_FORMAT_CONFIG) {
		FILENAME_CONFIG_UNMARSHALL(file_spec, &filename_config);
#ifndef HYDRA_FS_MULTILAYER_DISABLE
		/* Perform the file concatination/merging in memory */
	if (filename_config.number == 0)
		fh = hydra_file_concatenate(file_spec, curator, &size, ses);
	else
		fh = hydra_file_config_open(curator, filename_config, &size,ses);
#else
		fh = hydra_file_config_open(curator, filename_config, &size,ses);
#endif
		type = FILE_CONFIG;
	}

	if (fh != NULL) {
		file = os_alloc(sizeof(*file));
		if (file == NULL)
			result = CSR_FTP_FILE_OP_FAILURE;
		else {
			file->fh = fh;
			fid = ++file_server->last_fid;
			file->fid = fid;
			file->size = (int16_t)size;
			file->ses = ses;
			file->data_port = data_port;
			file->type = type;
              file->buf_handle = file->fh;
			if (filename_config.number == 0 && type == FILE_CONFIG)
				file->layer0_request = FILE_LAYER0_YES;
			else
				file->layer0_request = FILE_LAYER0_NO;
			os_list_add_tail(&file_server->files, &file->node);
			result = CSR_FTP_RESULT_SUCCESS;
		}
	} else
		result = CSR_FTP_FILE_OP_FAILURE;

	mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_FILE_OPEN_CFM,
					       FTP_CTRL_FILE_OPEN_CFM_BYTE_SIZE);
	if (mbuf == NULL) {
		os_free(file);
		os_free(fh);
		os_trace_err("%s alloc fail", __func__);
		return;
	}

	FTP_CTRL_FILE_OPEN_CFM_PACK(mbuf->data, result, fid, size,
				    CSR_ISP_MTU_MAX,
				    file_server->srv_port,
				    file_server->srv_addr);

	hydra_isp_from_host_send(network_hdl, isp_hdl, ses->cli_addr,
				 ses->ctrl_port, mbuf);
}

static void handle_ftp_file_close_req(struct hydra_file_server *file_server,
				      struct hydra_isp_client  *isp_hdl,
				      struct hydra_isp_network *network_hdl,
				      uint8_t                  *data)
{
	struct hydra_mbuf *mbuf;
	struct hydra_file *file;
	uint8_t           cli_addr, ctrl_port;
	uint32_t          fid;
	uint8_t           result = CSR_FTP_RESULT_SUCCESS;
	struct hydra_service *curator = network_hdl->service_manager->curator;
	struct hydra_service *wlan = NULL;

	hydra_fs_trace("%s", __func__);

	fid = FTP_CTRL_FILE_CLOSE_REQ_HANDLE_GET(data);

	file = (struct hydra_file *)os_list_find(&file_server->files,
						 hydra_file_compare, &fid);
	if (file == NULL) {
		os_trace_err("No matching file for close request");
		return;
	}
	/*Ptest: if we get file close, and if we are doing ptest download,
	  signal application as service start succeded. It is app's responsiblity to
	  poll on pt_alive and find out when the service is started.
	  This will be removed once/if ptest starts talking hydra protocol*/
	if(curator && curator->chip->is_ptest) {
		os_trace_warn("Ptest download completed");
		wlan = hydra_service_find_by_class(curator,HYDRA_SERVICE_CLASS_WLAN);
		if(wlan)
		    os_event_raise(&wlan->hydra_service_ccp->evt, 1);
		/*else wait for 20 seconds. either way ptest firmware should have downloaded at his time.*/
	}

	cli_addr = file->ses->cli_addr;
	ctrl_port = file->ses->ctrl_port;
#ifndef HYDRA_FS_MULTILAYER_DISABLE
	/* We did all these operations in memory. Free the memory */
	if(file->type == FILE_PATCH || file->layer0_request == FILE_LAYER0_NO)
		hydra_file_close(file->fh);
	else
        os_free(file->buf_handle);
#else
	hydra_file_close(file->fh);
#endif
	os_list_del(&file->node);
	os_free(file);

	if (os_list_empty(&file_server->files))
		file_server->last_fid = 0;

	mbuf = hydra_create_from_host_ftp_mbuf(
		CSR_FTP_SIGNAL_ID_FILE_CLOSE_CFM,
		FTP_CTRL_FILE_CLOSE_CFM_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("%s alloc fail", __func__);
		return;
	}

	FTP_CTRL_FILE_CLOSE_CFM_PACK(mbuf->data, result, fid);

	hydra_isp_from_host_send(network_hdl, isp_hdl, cli_addr, ctrl_port,
				 mbuf);
}

static void handle_ftp_file_read_req(struct hydra_file_server *file_server,
				     struct hydra_isp_client  *isp_hdl,
				     struct hydra_isp_network *network_hdl,
				     uint8_t                  *data)
{
	struct hydra_mbuf *mbuf, *mbuf_data;
	struct hydra_file *file;
	uint8_t           cli_addr, ctrl_port;
	uint32_t          fid;
	uint16_t          len;
	int16_t           ret;
	uint8_t           result = CSR_FTP_RESULT_SUCCESS;

	hydra_fs_trace("%s", __func__);

	fid = FTP_CTRL_FILE_READ_REQ_HANDLE_GET(data);
	len = FTP_CTRL_FILE_READ_REQ_BYTES_TO_READ_GET(data);

	file = (struct hydra_file *)os_list_find(&file_server->files,
						 hydra_file_compare, &fid);
	if (file == NULL) {
		os_trace_err("No matching file for read request");
		return;
	}

	cli_addr = file->ses->cli_addr;
	ctrl_port = file->ses->ctrl_port;

	mbuf_data = hydra_mbuf_alloc(len);
	if (mbuf_data == NULL) {
		os_trace_err("hydra: %s alloc fail", __func__);
		len = 0;
		result = CSR_FTP_FILE_OP_FAILURE;
		goto done;
	}

	memset(mbuf_data->data, 0, len);
	mbuf_data->complete = hydra_mbuf_free;
#ifndef HYDRA_FS_MULTILAYER_DISABLE
	/* We have all the required stuff as a chunk in "data" */
	if (file->type == FILE_PATCH || file->layer0_request == FILE_LAYER0_NO )
		ret = hydra_file_read(file->fh, len, mbuf_data->data);
	else {
		memcpy(mbuf_data->data, file->fh, len);
        file->fh = (uint8_t*)file->fh + len;
		ret = len;
	}
#else
	ret = hydra_file_read(file->fh, len, mbuf_data->data);
#endif

#if 0
	os_trace_info("ret=%d", ret);
	{
		int i;
		for (i = 0; i < len; i++)
			os_trace_info(" 0x%02x", mbuf_data->data[i]);
	}
#endif

	if (ret > 0)
		hydra_isp_from_host_send(network_hdl, isp_hdl, cli_addr,
					 file->data_port, mbuf_data);
	else {
		os_trace_err("hydra_file_read failed (%d)", ret);

		hydra_mbuf_free(mbuf_data);
		mbuf_data = NULL;
		len = 0;
		result = CSR_FTP_FILE_OP_FAILURE;
	}
done:
	mbuf = hydra_create_from_host_ftp_mbuf(CSR_FTP_SIGNAL_ID_FILE_READ_CFM,
					       FTP_CTRL_FILE_READ_CFM_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("hydra: %s alloc fail", __func__);
		hydra_mbuf_free(mbuf_data);
		return;
	}

	FTP_CTRL_FILE_READ_CFM_PACK(mbuf->data, result, file->fid, len);

	hydra_isp_from_host_send(network_hdl, isp_hdl, cli_addr, ctrl_port,
				 mbuf);
}

static void handle_file_server_requests(struct hydra_file_server *file_server,
					struct os_list           *requests)
{
	hydra_fs_trace("%s", __func__);

	for (;; ) {
		struct hydra_file_request *req = NULL;
		struct hydra_mbuf         *mbuf = NULL;
		uint16_t                  signal_id;

		os_mutex_lock(&file_server->requests_mutex);

		if (!os_list_empty(requests)) {
			req = (struct hydra_file_request *)os_list_head(
				requests);
			os_list_del(&req->node);
			os_mutex_unlock(&file_server->requests_mutex);

			mbuf = req->mbuf;
			signal_id = FTP_HEADER_SIGNAL_ID_GET(
				(CsrFtpHeader *)mbuf->data);

			/* for now we just need to handle few requests */
			switch (signal_id) {
			case CSR_FTP_SIGNAL_ID_SESSION_CREATE_REQ:
				handle_ftp_session_create_req(file_server,
							      req->isp_hdl,
							      req->network_hdl,
							      mbuf->data);
				break;
			case CSR_FTP_SIGNAL_ID_SESSION_DESTROY_REQ:
				handle_ftp_session_destroy_req(file_server,
							       req->isp_hdl,
							       req->network_hdl,
							       mbuf->data);
				break;
			case CSR_FTP_SIGNAL_ID_FILE_OPEN_REQ:
				handle_ftp_file_open_req(file_server,
							 req->isp_hdl,
							 req->network_hdl,
							 mbuf->data);
				break;
			case CSR_FTP_SIGNAL_ID_FILE_CLOSE_REQ:
				handle_ftp_file_close_req(file_server,
							  req->isp_hdl,
							  req->network_hdl,
							  mbuf->data);
				break;
			case CSR_FTP_SIGNAL_ID_FILE_READ_REQ:
				handle_ftp_file_read_req(file_server,
							 req->isp_hdl,
							 req->network_hdl,
							 mbuf->data);
				break;
			default:
				os_trace_err(
					"hydra: unsupported FTP signal 0x%04x",
					signal_id);
				break;
			}

			hydra_mbuf_free(mbuf);
			os_free(req);
		} else {
			os_mutex_unlock(&file_server->requests_mutex);
			break;
		}
	}
}

static void hydra_file_server_thread(void *arg)
{
	struct hydra_file_server *file_server = arg;

	for (;; ) {
		os_event_wait_interruptible(&file_server->event);
		if (os_thread_should_stop(&file_server->thread))
			break;
		handle_file_server_requests(file_server,
					    &file_server->requests);
	}
}

static void hydra_file_server_isp_received(
	struct hydra_isp_network *isp_network,
	struct hydra_isp_client *isp_client,
	uint8_t src_addr, uint8_t src_port,
	struct hydra_mbuf *mbuf)
{
	struct hydra_file_server  *file_server = isp_client->client_data;
	struct hydra_file_request *req;

	UNUSED(src_addr);
	UNUSED(src_port);

	hydra_fs_trace("%s", __func__);

	if (isp_client != &file_server->isp_hdl) {
		os_trace_err("Unknown isp client");
		return;
	}

	req = os_alloc(sizeof(*req));
	if (req == NULL) {
		os_trace_err("%s alloc fail", __func__);
		return;
	}

	req->isp_hdl = isp_client;
	req->network_hdl = isp_network;
	req->mbuf = hydra_mbuf_alloc(mbuf->length);
	if (req->mbuf == NULL) {
		os_trace_err("%s mbuf alloc fail", __func__);
		os_free(req);
		return;
	}
	memcpy(req->mbuf->data, mbuf->data, mbuf->length);

	os_mutex_lock(&file_server->requests_mutex);
	os_list_add_tail(&file_server->requests, &req->node);
	os_event_raise(&file_server->event, 1);
	os_mutex_unlock(&file_server->requests_mutex);
}

static void hydra_file_server_isp_network_added(
	struct hydra_isp_network *isp_network,
	struct hydra_isp_client  *isp_client)
{
	UNUSED(isp_network);
	UNUSED(isp_client);

	hydra_fs_trace("%s", __func__);
}

static void hydra_file_server_isp_network_removed(
	struct hydra_isp_network *isp_network,
	struct hydra_isp_client  *isp_client)
{
	UNUSED(isp_network);
	UNUSED(isp_client);

	hydra_fs_trace("%s", __func__);
}

int hydra_file_server_module_setup(void)
{
	struct hydra_isp_client *isp_hdl;
	int                     ret;

	os_trace_info("%s", __func__);

	file_server = os_alloc(sizeof(*file_server));
	if (file_server == NULL)
		return -ENOMEM;

	file_server->srv_addr = 16;
	file_server->srv_port = 1;

	os_list_init(&file_server->requests);
	os_event_init(&file_server->event);
	os_mutex_init(&file_server->requests_mutex);

	os_list_init(&file_server->sessions);
	os_list_init(&file_server->files);
	file_server->last_sid = 0;
	file_server->last_fid = 0;

	isp_hdl = &file_server->isp_hdl;
	isp_hdl->address = file_server->srv_addr;
	isp_hdl->port    = file_server->srv_port;
	isp_hdl->isp_received = hydra_file_server_isp_received;
	isp_hdl->isp_network_added = hydra_file_server_isp_network_added;
	isp_hdl->isp_network_removed = hydra_file_server_isp_network_removed;
	isp_hdl->client_data = file_server;

	hydra_isp_register(isp_hdl);

	ret = os_thread_create(&file_server->thread, "file_server_thread",
				 (void *)hydra_file_server_thread,
				 (void *)file_server);
	if (ret < 0) {
		os_trace_err("file_server thread create failed (%d)", ret);
		hydra_isp_unregister(isp_hdl);
		os_free(file_server);
	}

	return ret;
}

static void hydra_file_server_cleanup(void)
{
	os_trace_info("%s", __func__);

	/* Close any open files */
	while (!os_list_empty(&file_server->files)) {
		struct hydra_file *file = (struct hydra_file *)os_list_head(&file_server->files);

		#ifndef HYDRA_FS_MULTILAYER_DISABLE
			if (file->type == FILE_PATCH ||
					file->layer0_request == FILE_LAYER0_NO)
				hydra_file_close(file->fh);
			else
				os_free(file->buf_handle);
		#else
			hydra_file_close(file->fh);
		#endif

		os_list_del(&file->node);
		os_free(file);
	}

	/* Destroy any open sessions */
	while (!os_list_empty(&file_server->sessions)) {
		struct hydra_session *ses = (struct hydra_session *)os_list_head(&file_server->sessions);

		os_trace_info("Destroying open session sid=0x%x", ses->sid);
		os_list_del(&ses->node);
		os_free(ses);
	}
}

void hydra_file_server_module_shutdown(void)
{
	struct hydra_isp_client *isp_hdl;

	os_trace_info("%s", __func__);

	isp_hdl = &file_server->isp_hdl;
	os_mutex_destroy(&file_server->requests_mutex);
	hydra_isp_unregister(isp_hdl);
	os_thread_stop(&file_server->thread, &file_server->event);
	hydra_file_server_cleanup();
	os_free(file_server);
}
