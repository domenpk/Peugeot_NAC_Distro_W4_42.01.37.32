/*
 * Hydra drivers -- Service manager (chip control protocol).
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
#include <hydra/ccp.h>
#include <hydra/hydra_log.h>
#include <hydra/service.h>
#include <hydra/service_id_check.h>
#include <hydra/secondary_hif.h>
#include <hydra/service_driver.h>
#include <hydra/eeprom_cache.h>
#include <hydra/chip_driver.h>
#include <oska/trace.h>


#ifdef OS_TRACE_INCLUDE_TMH
#include "ccp.tmh"
#endif


static void hydra_service_advertisement_query_req(struct hydra_service_manager *service_manager);


const char *hydra_ccp_subsys_type_to_string(unsigned int subsys_type)
{
	const char *subsys_type_name;

	switch (subsys_type) {
	case CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR:
		subsys_type_name = "SUBSYSTEM_TYPE_CURATOR";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_BT:
		subsys_type_name = "SUBSYSTEM_TYPE_BT";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_WLAN:
		subsys_type_name = "SUBSYSTEM_TYPE_WLAN";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_AUDIO:
		subsys_type_name = "SUBSYSTEM_TYPE_AUDIO";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_GNSS:
		subsys_type_name = "SUBSYSTEM_TYPE_GNSS";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_NFC:
		subsys_type_name = "SUBSYSTEM_TYPE_NFC";
		break;
	case CSR_SYSTEM_SUBSYSTEM_TYPE_JANITOR:
		subsys_type_name = "SUBSYSTEM_TYPE_JANITOR";
		break;
	default:
		subsys_type_name = "UNKNOWN";
	}
	return subsys_type_name;
}

const char *hydra_ccp_level_to_string(unsigned int level)
{
	const char *level_name;

	switch (level) {
	case CCP_EVENT_LEVEL_PANIC:
		level_name = "CCP_EVENT_LEVEL_PANIC";
		break;
	case CCP_EVENT_LEVEL_DEBUG:
		level_name = "CCP_EVENT_LEVEL_DEBUG";
		break;
	case CCP_EVENT_LEVEL_FAULT:
		level_name = "CCP_EVENT_LEVEL_FAULT";
		break;
	case CCP_EVENT_LEVEL_SS_WATCHDOG:
		level_name = "CCP_EVENT_LEVEL_SS_WATCHDOG";
		break;
	case CCP_EVENT_LEVEL_SYMPATHETIC_HALT:
		level_name = "CCP_EVENT_LEVEL_SYMPATHETIC_HALT";
		break;
	case CCP_EVENT_LEVEL_L4:
		level_name = "CCP_EVENT_LEVEL_L4";
		break;
	case CCP_EVENT_LEVEL_L5:
		level_name = "CCP_EVENT_LEVEL_L5";
		break;
	case CCP_EVENT_LEVEL_L6:
		level_name = "CCP_EVENT_LEVEL_L6";
		break;
	case CCP_EVENT_LEVEL_L7:
		level_name = "CCP_EVENT_LEVEL_L7";
		break;
	default:
		level_name = "UNKNOWN";
	}
	return level_name;
}

void handle_ccp_service_advertisement_query_rsp(struct hydra_service_manager *service_manager,
						struct hydra_mbuf            *mbuf)
{
	os_mutex_lock(&service_manager->mutex);

	if (service_manager->state == HYDRA_SM_QUERY_SERVICES_PENDING) {
		struct hydra_service     *service;
		struct hydra_service_ccp *service_ccp;
		uint16_t                 class;
		int                      i;
		int                      n_service_record = (mbuf->length - CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_BYTE_SIZE +
							     CCP_SERVICE_RECORD_HEADER_BYTE_SIZE) /
							    CCP_SERVICE_RECORD_HEADER_BYTE_SIZE;

		uint8_t *srhp = (mbuf->data + CCP_SERVICE_ADVERTISEMENT_QUERY_RSP_BYTE_SIZE -
				 CCP_SERVICE_RECORD_HEADER_BYTE_SIZE);

		uint8_t *srhcp_tmp = srhp;

		if(NULL!= service_manager->curator->chip->eeprom_cache)
			if( ERROR_UNINTIALIZED == service_manager->curator->chip->eeprom_cache->status )
			{
					os_trace_info("hydra: chip->eeprom_cache is uninitialized");

					for (i = 0; i < n_service_record; i++) {
						class = (uint16_t)hydra_ccp_service_record_to_class((CsrCcpServiceRecordHeader *)srhcp_tmp);
						if(HYDRA_SERVICE_CLASS_WLAN == class)
						{
							os_mutex_unlock(&service_manager->mutex);

							eeprom_cache_create_session(mbuf,service_manager->curator->chip);

							return;
						}
						srhcp_tmp += CCP_SERVICE_RECORD_HEADER_BYTE_SIZE;
					}
			}


		for (i = 0; i < n_service_record; i++) {
			class = (uint16_t)hydra_ccp_service_record_to_class((CsrCcpServiceRecordHeader *)srhp);

			hydra_service_ref(service_manager->curator);
			service = hydra_service_create(service_manager->curator, class);
			hydra_service_add(service);

			/* we could call hydra_service_create_and_add() */

			service_ccp = os_alloc(sizeof(*service_ccp));
			if (service_ccp == NULL) {
				os_mutex_unlock(&service_manager->mutex);
				return;
			}

			service_ccp->service = service;

			os_mutex_init(&service_ccp->mutex);
			os_event_init(&service_ccp->evt);
			memcpy(&service_ccp->service_record_header, srhp, sizeof(CsrCcpServiceRecordHeader));
			service->record.provider = CCP_SERVICE_RECORD_HEADER_PROVIDER_GET(&service_ccp->service_record_header);
			service_ccp->state = HYDRA_SERVICE_STOPPED;

			os_list_add_tail(&service_manager->services, &service_ccp->node);

			service->hydra_service_ccp = service_ccp;

			os_trace_info("hydra: S%d: added service with provider %d, class 0x%04x",
				      service->sid, service->record.provider, class);

			srhp += CCP_SERVICE_RECORD_HEADER_BYTE_SIZE;
		}

		service_manager->crashed = 0;
		service_manager->state = HYDRA_SM_INITIALISED;
		os_trace_dbg("hydra: SM state --> HYDRA_SM_INITIALISED");

		/* Send the message to the lower layer indicating initialisation complete */
		hydra_ccp_host_ready_ind(service_manager);
	}
	os_mutex_unlock(&service_manager->mutex);

	os_event_raise(&service_manager->evt, 1);
}

void handle_ccp_chip_init_rsp(struct hydra_service_manager *service_manager,
			      struct hydra_mbuf            *mbuf)
{
	OS_UNUSED_PARAMETER(mbuf);
	if (service_manager->state == HYDRA_SM_CHIP_INIT_PENDING) {
		service_manager->state = HYDRA_SM_QUERY_SERVICES_PENDING;
		os_trace_dbg("hydra: SM state --> HYDRA_SM_QUERY_SERVICES_PENDING");
		hydra_service_advertisement_query_req(service_manager);
	}
}

static void add_acked_transport_ies(struct hydra_service_ccp *service_ccp)
{
	uint8_t ies[6];

	ies[0] = 4;
	ies[1] = HYDRA_SERVICE_RECORD_IE_HOST_TRANSPORT;
	ies[2] = 1;
	ies[3] = 0;
	ies[4] = CCP_SERVICE_RECORD_HEADER_PROVIDER_GET(&service_ccp->service_record_header);
	ies[5] = 0;

	hydra_service_record_add_ies(service_ccp->service, ies, 6);
}

void handle_ccp_service_start_pending_rsp(struct hydra_service_manager *service_manager,
					  struct hydra_mbuf            *mbuf)
{
	struct os_list_node       *node;
	struct hydra_service_ccp  *service_ccp = NULL;
	CsrCcpServiceRecordHeader service_record_header;
	bool                      found = false;

	CCP_SERVICE_START_PENDING_RSP_SRH_GET(mbuf->data, &service_record_header);

	os_mutex_lock(&service_manager->mutex);

	for (node = os_list_head(&service_manager->services);
	     node != os_list_end(&service_manager->services);
	     node = node->next) {
		service_ccp = (struct hydra_service_ccp *)node;

		if (!memcmp(&service_record_header,
			    &service_ccp->service_record_header,
			    sizeof(service_record_header))) {
			found = true;
			break;
		}
	}

	os_mutex_unlock(&service_manager->mutex);

	/* remove client from isp_clients list */
	if (!found) {
		os_trace_err("hydra: %s no service for the given service record header", __func__);
		return;
	}

	if (service_ccp->state == HYDRA_SERVICE_START_REQUESTED) {
		service_ccp->stag = CCP_SERVICE_START_PENDING_RSP_STAG_GET(mbuf->data);
		memcpy(&service_ccp->service_record_header,
		       &service_record_header,
		       sizeof(service_record_header));

		/* build up fake host info IEs */
		add_acked_transport_ies(service_ccp);

		service_ccp->state = HYDRA_SERVICE_START_PENDING_RECEIVED;
		os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_START_PENDING_RECEIVED",
			     service_ccp->service->sid);
	} else {
		os_trace_warn("hydra: S%d: wrong state (%d) for ccp_start_pending_rsp",
			      service_ccp->service->sid, service_ccp->state);
		return;
	}
}

void hydra_ccp_parse_ie(struct hydra_service_manager *service_manager,
			struct hydra_service         *service,
			struct hydra_mbuf            *mbuf,
			uint32_t                     offset)
{
	uint16_t hif_type = 0;
	uint8_t  *iep = mbuf->data + offset;
	uint16_t record_len = 0;
	OS_UNUSED_PARAMETER(service_manager);

	if (service == NULL) {
		os_trace_dbg("hydra: HOST IE: No service present");
		return;
	}

	os_trace_dbg("hydra: HOST IE: service class = 0x%x", service->class);

	switch (*(iep + 1)) {
	case CSR_CCP_IE_ID_HOST_TRANSPORT_OPTION:
		hif_type = *(iep + 2);
		record_len = CCP_HOST_TRANSPORT_OPTION_BYTE_SIZE + CCP_HOST_TRANSPORT_OPTION_IE_HEADER_BYTE_SIZE;
		os_trace_info("hydra: HOST IE: S%d reported transport is = 0x%x", service->sid, hif_type);

		hydra_service_record_add_ies(service, iep, record_len);
		break;
	default:
		os_trace_dbg("hydra: HOST IE: S%d ID 0x%x unknown or not implemented", service->sid, *(iep + 1));
		break;
	}
}

static void hydra_ccp_from_host_complete(struct hydra_mbuf *mbuf)
{
	hydra_mbuf_free(mbuf);
}
static struct hydra_mbuf *hydra_create_from_host_ccp_mbuf(uint16_t signal_id,
							  size_t   size)
{
	struct hydra_mbuf *mbuf;
	uint8_t           *addr;

	mbuf = hydra_mbuf_alloc(size);
	if (mbuf == NULL) {
		os_trace_err("hydra: hydra_mbuf_alloc failed");
		return mbuf;
	}

	addr = mbuf->data;
	CCP_HEADER_SIGNAL_ID_SET((CsrCcpHeader *)addr,
				 signal_id);

	mbuf->complete = hydra_ccp_from_host_complete;

	return mbuf;
}

/*This is not called as of now. It will be called from linux proc interface functions*/
void hydra_ccp_get_firmware_ver(struct hydra_service_manager *service_manager,
				struct hydra_service_ccp     *service_ccp)
{
	struct hydra_service   *service = service_ccp->service;
	CsrSystemSubsystemType subsys_type;
	struct hydra_mbuf      *mbuf;

	if (service != NULL) {
		mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_REQ,
						       sizeof(CsrCcpSubsystemVersionReq));
		if (mbuf == NULL) {
			os_trace_err("hydra_ccp:In %s, hydra_mbuf_alloc failed", __func__);
			return;
		}
		subsys_type = service->subsys_type;
		if (subsys_type == (CsrSystemSubsystemType)0xFFFF) {
			os_trace_err("hydra_ccp:In %s, Subsystem type not found", __func__);
			hydra_mbuf_free(mbuf);
			return;
		}
		CCP_SUBSYSTEM_VERSION_REQ_PACK(mbuf->data, subsys_type);
		hydra_isp_from_host_send(service_manager->isp_network,
					 service_manager->isp_client,
					 0, 0, mbuf);
	}
}

void handle_ccp_service_start_cfm(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf)
{
	struct os_list_node      *node;
	struct hydra_service_ccp *service_ccp = NULL;
	uint16_t                 stag;
	bool                     found = false;

	stag = CCP_SERVICE_START_CFM_STAG_GET(mbuf->data);

	os_mutex_lock(&service_manager->mutex);

	for (node = os_list_head(&service_manager->services);
	     node != os_list_end(&service_manager->services);
	     node = node->next) {
		service_ccp = (struct hydra_service_ccp *)node;

		if (service_ccp->stag == stag) {
			found = true;
			break;
		}
	}

	os_mutex_unlock(&service_manager->mutex);

	if (!found) {
		os_trace_err("%s no service for the given stag", __func__);
		return;
	}
	/*Check if we got any IE*/
	if (mbuf->length > (CCP_SERVICE_START_CFM_BYTE_SIZE + CCP_SERVICE_START_CFM_STAG_BYTE_OFFSET))
		hydra_ccp_parse_ie(service_manager, service_ccp->service, mbuf, CCP_SERVICE_START_CFM_BYTE_SIZE);

	if (service_ccp->state == HYDRA_SERVICE_START_PENDING_RECEIVED) {
		service_ccp->state = HYDRA_SERVICE_STARTED;
		os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_STARTED",
			     service_ccp->service->sid);
		os_event_raise(&service_ccp->evt, 1);
	} else
		os_trace_err("hydra: S%d: %s received from a wrong state (%d)",
			service_ccp->service->sid, __func__, service_ccp->state);
}

void handle_ccp_service_start_failure_cfm(struct hydra_service_manager *service_manager,
					  struct hydra_mbuf            *mbuf)
{
	struct os_list_node      *node;
	struct hydra_service_ccp *service_ccp = NULL;
	uint16_t                 stag;
	bool                     found = false;
	CsrCcpServiceReason	 reason;

	stag = CCP_SERVICE_START_FAILURE_CFM_STAG_GET(mbuf->data);
	reason = CCP_SERVICE_START_FAILURE_CFM_STATUS_GET(mbuf->data);
	os_trace_err("%s stag 0x%04x, reason %d", __func__, stag, reason);

	os_mutex_lock(&service_manager->mutex);

	for (node = os_list_head(&service_manager->services);
	     node != os_list_end(&service_manager->services);
	     node = node->next) {
		service_ccp = (struct hydra_service_ccp *)node;

		if (stag && service_ccp->stag == stag) {
			found = true;
			break;
		}
	}

	os_mutex_unlock(&service_manager->mutex);

	if (!found) {
		os_trace_err("%s no service for the given stag", __func__);
		return;
	}

	if (service_ccp->state == HYDRA_SERVICE_START_PENDING_RECEIVED ||
	    service_ccp->state == HYDRA_SERVICE_START_REQUESTED) {
		service_ccp->state = HYDRA_SERVICE_STOPPED;
		os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_STOPPED (failure)",
			     service_ccp->service->sid);
		os_event_raise(&service_ccp->evt, 1);
	} else
		os_trace_err("hydra: S%d: %s received from a wrong state (%d)",
			service_ccp->service->sid, __func__, service_ccp->state);
}

void handle_ccp_service_stop_failure_cfm(struct hydra_service_manager *service_manager,
					 struct hydra_mbuf            *mbuf)
{
	struct os_list_node      *node;
	struct hydra_service_ccp *service_ccp = NULL;
	uint16_t                 stag;
	bool                     found = false;
	CsrCcpServiceReason	 reason;

	stag = CCP_SERVICE_STOP_FAILURE_CFM_STAG_GET(mbuf->data);
	reason = CCP_SERVICE_STOP_FAILURE_CFM_STATUS_GET(mbuf->data);
	os_trace_err("%s stag 0x%04x, reason %d", __func__, stag, reason);

	os_mutex_lock(&service_manager->mutex);

	for (node = os_list_head(&service_manager->services);
	     node != os_list_end(&service_manager->services);
	     node = node->next) {
		service_ccp = (struct hydra_service_ccp *)node;

		if (stag && service_ccp->stag == stag) {
			found = true;
			break;
		}
	}

	os_mutex_unlock(&service_manager->mutex);

	if (!found) {
		os_trace_err("%s no service for the given stag", __func__);
		return;
	}

	if (service_ccp->state == HYDRA_SERVICE_STOP_REQUESTED)
		os_event_raise(&service_ccp->evt, 1);
	else
		os_trace_err("hydra: S%d: %s received from a wrong state (%d)",
			service_ccp->service->sid, __func__, service_ccp->state);
}


void hydra_ccp_send_crash_clear_req(struct hydra_service_manager *service_manager, uint16_t subsystem_id)
{
	struct hydra_mbuf *mbuf;

	os_trace_dbg("hydra: %s %d", __func__, service_manager->crashed);

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASH_CLEAR_REQ,
					       sizeof(CsrCcpSubsystemCrashClearReq));
	if (mbuf == NULL)
		return;
	CCP_SUBSYSTEM_CRASH_CLEAR_REQ_PACK(mbuf->data, subsystem_id);

	/*sending CCP_SUBSYSTEM_RECOVERED_IND to curator*/
	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);

	/* Un-pause the service manager, allowing reset again */
	os_mutex_lock(&service_manager->mutex);
#ifdef HYDRA_AUTOMATIC_COREDUMP
	if (--service_manager->crashed < 0) {
		service_manager->crashed = 0;
		os_trace_err("hydra: %s -ve crashed count", __func__);
	}
#endif
	if (service_manager->crashed == 0 && service_manager->state == HYDRA_SM_PAUSED) {
		service_manager->state = HYDRA_SM_INITIALISED;
		os_trace_dbg("hydra: SM state --> HYDRA_SM_INITIALISED");
	}
	os_mutex_unlock(&service_manager->mutex);
}

static void hydra_format_version_string(char *dst, size_t dst_len, const uint8_t *src, const size_t src_len)
{
	/* Deal with firmware version strings not being null terminated */
	size_t num;

	dst_len--;
	num = (dst_len < src_len) ? dst_len : src_len;
	memcpy(dst, src, num);
	*(dst + num) = '\0';
}


/*subsystem names. The offset is according to defines in system_prim_8.h*/
static const char *const subsys_name[] = {
	"Curator", "BT", "WLAN", "Audio", "GNSS", "NFC", "Janitor", "APP"
};

static void handle_ccp_subsystem_ver(struct hydra_service_info *service_info, struct hydra_service_info_arg *service_info_arg)
{
	struct hydra_service *service;

	os_trace_info("Subsystem = %s : HW Ver = %d (0x%x): FW ROM Ver = %d : FW patch Ver = %d : ID_STRING = %s",
		      subsys_name[service_info_arg->subsys_type],
		      service_info->hw_ver,
		      service_info->hw_ver,
		      service_info->fw_rom_ver,
		      service_info->fw_patch_ver,
		      service_info->ver_str);
	service = hydra_service_find_by_subsys_type(service_info_arg);
	if (service)
		service->service_info = *service_info;
}

void handle_ccp_subsystem_ver_rsp(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf)
{
	struct hydra_service_info_arg service_info_arg;
	struct hydra_service_info     service_info;
	uint8_t                       *id_string = mbuf->data + CCP_SUBSYSTEM_VERSION_RSP_ID_STRING_BYTE_OFFSET;

	service_info.hw_ver = CCP_SUBSYSTEM_VERSION_RSP_HW_VERSION_GET(mbuf->data);
	service_info.fw_rom_ver = CCP_SUBSYSTEM_VERSION_RSP_FW_ROM_VERSION_GET(mbuf->data);
	service_info.fw_patch_ver = CCP_SUBSYSTEM_VERSION_RSP_PATCHED_FW_VERSION_GET(mbuf->data);
	service_info_arg.subsys_type = CCP_SUBSYSTEM_VERSION_RSP_SUBSYSTEM_GET(mbuf->data);
	hydra_format_version_string(service_info.ver_str,
				    sizeof(service_info.ver_str),
				    id_string,
				    mbuf->length - CCP_SUBSYSTEM_VERSION_RSP_ID_STRING_BYTE_OFFSET);
	service_info.populated = TRUE;
	service_info_arg.service_manager = service_manager;
	handle_ccp_subsystem_ver(&service_info, &service_info_arg);
}

void handle_ccp_subsystem_ver_ind(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf)
{
	struct hydra_service_info_arg service_info_arg;
	struct hydra_service_info     service_info;
	uint8_t                       *id_string = mbuf->data + CCP_SUBSYSTEM_VERSION_IND_ID_STRING_BYTE_OFFSET;

	service_info.hw_ver = CCP_SUBSYSTEM_VERSION_IND_HW_VERSION_GET(mbuf->data);
	service_info.fw_rom_ver = CCP_SUBSYSTEM_VERSION_IND_FW_ROM_VERSION_GET(mbuf->data);
	service_info.fw_patch_ver = CCP_SUBSYSTEM_VERSION_IND_PATCHED_FW_VERSION_GET(mbuf->data);
	service_info_arg.subsys_type = CCP_SUBSYSTEM_VERSION_IND_SUBSYSTEM_GET(mbuf->data);
	hydra_format_version_string(service_info.ver_str,
				    sizeof(service_info.ver_str),
				    id_string,
				    mbuf->length - CCP_SUBSYSTEM_VERSION_IND_ID_STRING_BYTE_OFFSET);
	service_info.populated = TRUE;
	service_info_arg.service_manager = service_manager;
	handle_ccp_subsystem_ver(&service_info, &service_info_arg);
}

void hydra_service_notify_if_subsys_and_curator_matches(struct os_list_node *node, void *arg)
{
	struct hydra_service          *service = (struct hydra_service *)node;
	struct hydra_service_notifier *chip_subsys = arg;

	/* Notify corresponding service drivers of the subsystem crash */
	if (chip_subsys->service_manager->curator == service->curator &&
	    chip_subsys->subsys_id == service->record.provider) {
		service->service_manager = chip_subsys->service_manager;
		hydra_service_notify_event(service, chip_subsys->event_id);
	}
}

void handle_ccp_crash_notification(struct hydra_service_manager *service_manager,
				   struct hydra_mbuf            *mbuf)
{
	struct hydra_service_notifier subsys;

	subsys.service_manager = service_manager;
	subsys.subsys_id = CCP_SUBSYSTEM_CRASHED_IND_SUBSYSTEM_GET(mbuf->data);
	subsys.event_id = HYDRA_SERVICE_EVENT_CRASH;

	os_trace_err("hydra: handle_ccp_crash_notification for SubsystemID 0x%x", subsys.subsys_id);

	hydra_service_for_each(hydra_service_notify_if_subsys_and_curator_matches, &subsys);
}

void hydra_send_event_to_service_driver(struct hydra_service_manager *service_manager,
					uint16_t subsys_id, enum hydra_service_event_type event)
{
	struct hydra_service_notifier subsys;

	subsys.service_manager = service_manager;
	subsys.subsys_id = subsys_id;
	subsys.event_id = event;

	os_trace_info("hydra: hydra_send_event_to_service_driver SubsystemID 0x%x, event = %d",
		      subsys.subsys_id, subsys.event_id);

	hydra_service_for_each(hydra_service_notify_if_subsys_and_curator_matches, &subsys);
}

void handle_ccp_host_event(struct hydra_service_manager *service_manager,
			   struct hydra_mbuf            *mbuf)
{
	CsrSystemSubsystemType        subsys_type;
	struct hydra_service_info_arg service_info_arg;
	struct hydra_service          *service;
	uint32_t                      level;
	uint32_t                      id;
	uint32_t                      CPU;
	uint32_t                      occur;
	uint32_t                      times;
	size_t                        host_event_report_arg_length;
	uint8_t                       host_event_report_arg[HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX];

	host_event_report_arg_length = mbuf->length - CCP_HOST_EVENT_REPORT_ARG_BYTE_OFFSET;
	host_event_report_arg_length = host_event_report_arg_length > HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX ?
				HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX :
				host_event_report_arg_length;

	memset(host_event_report_arg, 0, HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX);
	memcpy(host_event_report_arg, mbuf->data + CCP_HOST_EVENT_REPORT_ARG_BYTE_OFFSET, host_event_report_arg_length);

	subsys_type = CCP_HOST_EVENT_REPORT_SUBSYSTEM_GET(mbuf->data); /* Subsystem Type, NOT ID! */
	level = CCP_HOST_EVENT_REPORT_LEVEL_GET(mbuf->data);
	id = CCP_HOST_EVENT_REPORT_ID_GET(mbuf->data);
	CPU = CCP_HOST_EVENT_REPORT_CPU_GET(mbuf->data);
	occur = CCP_HOST_EVENT_REPORT_OCCURRENCES_GET(mbuf->data);
	times = CCP_HOST_EVENT_REPORT_TIMESTAMP_GET(mbuf->data);

	switch (CCP_HOST_EVENT_REPORT_LEVEL_GET(mbuf->data)) {
	case CCP_EVENT_LEVEL_PANIC:
		os_trace_err("hydra: Host Event: [SubsystemType = 0x%x (%s)]:[Level = 0x%x (%s)]:[ID = 0x%x]:[CPU = 0x%x]:[Occurrences = 0x%x]:[Timestamp = 0x%x]",
			subsys_type,
			hydra_ccp_subsys_type_to_string(subsys_type),
			level,
			hydra_ccp_level_to_string(level),
			id,
			CPU,
			occur,
			times);

		os_trace_err("hydra: HOST_EVENT_REPORT_ARG = 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
			host_event_report_arg[0],
			host_event_report_arg[1],
			host_event_report_arg[2],
			host_event_report_arg[3],
			host_event_report_arg[4],
			host_event_report_arg[5],
			host_event_report_arg[6],
			host_event_report_arg[7],
			host_event_report_arg[8],
			host_event_report_arg[9],
			host_event_report_arg[10],
			host_event_report_arg[11],
			host_event_report_arg[12],
			host_event_report_arg[13],
			host_event_report_arg[14],
			host_event_report_arg[15]);
		break;
	case CCP_EVENT_LEVEL_FAULT:
	default:
		os_trace_warn("hydra: Host Event: [SubsystemType = 0x%x (%s)]:[Level = 0x%x (%s)]:[ID = 0x%x]:[CPU = 0x%x]:[Occurrences = 0x%x]:[Timestamp = 0x%x]",
			subsys_type,
			hydra_ccp_subsys_type_to_string(subsys_type),
			level,
			hydra_ccp_level_to_string(level),
			id,
			CPU,
			occur,
			times);

		os_trace_warn("hydra: HOST_EVENT_REPORT_ARG = 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
			host_event_report_arg[0],
			host_event_report_arg[1],
			host_event_report_arg[2],
			host_event_report_arg[3],
			host_event_report_arg[4],
			host_event_report_arg[5],
			host_event_report_arg[6],
			host_event_report_arg[7],
			host_event_report_arg[8],
			host_event_report_arg[9],
			host_event_report_arg[10],
			host_event_report_arg[11],
			host_event_report_arg[12],
			host_event_report_arg[13],
			host_event_report_arg[14],
			host_event_report_arg[15]);
		break;
	}

	service_info_arg.subsys_type = subsys_type;
	service_info_arg.service_manager = service_manager;
	service = hydra_service_find_by_subsys_type(&service_info_arg);
	if (service) {
		memcpy(service->host_event_report_arg, host_event_report_arg, HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX);
		service->host_event_report_arg_length = host_event_report_arg_length;
		service->host_event_report_populated = TRUE;
		service->level = level;
		service->id = id;
		service->CPU = CPU;
		service->occur = occur;
		service->times = times;
	}
	hydra_chip_log_system_error(service_manager->curator->hif->chip->extra_drv_data, subsys_type, level, id, CPU, occur, times);
}

void handle_ccp_service_stop_cfm(struct hydra_service_manager *service_manager,
				 struct hydra_mbuf            *mbuf)
{
	struct os_list_node      *node;
	struct hydra_service_ccp *service_ccp = NULL;
	uint16_t                 stag;
	bool                     found = false;

	stag = CCP_SERVICE_STOP_CFM_STAG_GET(mbuf->data);

	os_mutex_lock(&service_manager->mutex);

	for (node = os_list_head(&service_manager->services);
	     node != os_list_end(&service_manager->services);
	     node = node->next) {
		service_ccp = (struct hydra_service_ccp *)node;

		if (service_ccp->stag == stag) {
			found = true;
			break;
		}
	}

	os_mutex_unlock(&service_manager->mutex);

	if (!found) {
		os_trace_err("%s no service for the given stag", __func__);
		return;
	}

	if (service_ccp->state == HYDRA_SERVICE_STOP_REQUESTED) {
		service_ccp->state = HYDRA_SERVICE_STOPPED;
		os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_STOPPED",
			     service_ccp->service->sid);
		os_event_raise(&service_ccp->evt, 1);
	} else
		os_trace_err("hydra: S%d: %s received from a wrong state (%d)",
			service_ccp->service->sid, __func__, service_ccp->state);
}

void handle_ccp_subsystem_sleep_rsp(struct hydra_service_manager *service_manager, uint16_t signal_id)
{
	struct hydra_chip *chip = service_manager->curator->chip;

	os_event_raise(&chip->power_event, signal_id);
}


void hydra_chip_init_req(struct hydra_service_manager *service_manager)
{
	struct hydra_mbuf *mbuf;

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_CHIP_INIT_REQ,
					       CCP_CHIP_INIT_REQ_BYTE_SIZE);

	service_manager->state = HYDRA_SM_CHIP_INIT_PENDING;
	os_trace_dbg("hydra: SM state --> HYDRA_SM_CHIP_INIT_PENDING");
	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
}

static void hydra_service_advertisement_query_req(struct hydra_service_manager *service_manager)
{
	struct hydra_mbuf *mbuf;
	uint8_t           *addr;

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_QUERY_REQ,
					       CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_BYTE_SIZE +
					       CCP_SERVICE_RECORD_HEADER_BYTE_SIZE);

	addr = mbuf->data;

	CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_PACK(addr, 0, 0);

	CCP_SERVICE_RECORD_HEADER_PACK((CsrCcpServiceRecordHeader *)(addr + CCP_SERVICE_ADVERTISEMENT_QUERY_REQ_SRH_ARRAY_BYTE_OFFSET),
				       CCP_SERVICE_PROVIDER_ANY, CCP_SERVICE_INDEX_ANY,
				       CCP_SERVICE_CLASS_ANY, 0, 0, 1, 0, 0);

	service_manager->state = HYDRA_SM_QUERY_SERVICES_PENDING;

	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
}

void hydra_service_start_req(struct hydra_service *service)
{
	struct hydra_service_manager *service_manager = service->curator->service_manager;
	struct hydra_service_ccp     *service_ccp = service->hydra_service_ccp;
	struct hydra_mbuf            *mbuf;
	uint8_t                      *addr;

	if (service_manager == NULL) {
		os_trace_err("hydra: service_manager is NULL");
		return;
	}

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SERVICE_START_REQ,
					       CCP_SERVICE_START_REQ_BYTE_SIZE);
	if ((mbuf == NULL) || (mbuf->data == NULL)) {
		os_trace_err("hydra: failed to start the service");
		if(NULL != mbuf)
			hydra_mbuf_free(mbuf);
		return;
	}

	addr = mbuf->data;

	CCP_SERVICE_START_REQ_PACK(addr, (CsrCcpServiceRecordHeader *)&service_ccp->service_record_header);

	service_ccp->state = HYDRA_SERVICE_START_REQUESTED;
	os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_START_REQUESTED",
		     service_ccp->service->sid);

	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
}

void hydra_service_stop_req(struct hydra_service *service)
{
	struct hydra_service_manager *service_manager = service->curator->service_manager;
	struct hydra_service_ccp     *service_ccp = service->hydra_service_ccp;
	struct hydra_mbuf            *mbuf;
	uint8_t                      *addr;

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SERVICE_STOP_REQ,
					       CCP_SERVICE_STOP_REQ_BYTE_SIZE);
	if (mbuf == NULL)
		return;

	addr = mbuf->data;

	CCP_SERVICE_STOP_REQ_PACK(addr, service_ccp->stag, 0, 0);

	service_ccp->state = HYDRA_SERVICE_STOP_REQUESTED;
	os_trace_dbg("hydra: S%d: state --> HYDRA_SERVICE_STOP_REQUESTED",
		     service_ccp->service->sid);

	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
}

int hydra_ccp_host_reset_req(struct hydra_service_manager *service_manager)
{
	struct hydra_mbuf *mbuf = NULL;
	int               r = 0;

	if (!service_manager)
		return -EINVAL;

	os_trace_err("hydra: %s requests reset", __func__);

	os_mutex_lock(&service_manager->mutex);

	if (service_manager->state != HYDRA_SM_INITIALISED) {
		r = -EINVAL;
		goto ret;
	}

	/* Mark the service manager as uninitialised to prevent further
	 * reset attempts. If reset requests are generated by other services
	 * then we will not send another reset until services are enumerated.
	 */
	service_manager->state = HYDRA_SM_UNINITIALISED;

	/* We send an empty HOSTMSG to the Curator destination,
	 * this will cause the HIF I/O handler to reset, but won't get
	 * written to the chip.
	 */
	mbuf = hydra_mbuf_alloc(0);
	if (mbuf == NULL) {
		os_trace_err("hydra: %s mbuf allocation failed", __func__);
		r = -1;
		goto ret;
	}

	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
ret:
	os_mutex_unlock(&service_manager->mutex);
	os_trace_err("hydra: %s ret %d", __func__, r);
	return r;
}

int hydra_ccp_host_ready_ind(struct hydra_service_manager *service_manager)
{
	/* Service manager mutex should be held already */

	struct hydra_mbuf *mbuf = NULL;
	int               r = 0;

	if (!service_manager)
		return -EINVAL;

	os_trace_dbg("hydra: %s ready", __func__);

	if (service_manager->state != HYDRA_SM_INITIALISED) {
		r = -EINVAL;
		goto ret;
	}

	/* We send an empty HOSTMSG to the Curator destination,
	 * with HYDRA_HOSTMSG_CTRL header. This will not be written
	 * to the chip, but allows the lower layers to be informed
	 * that chip initialisation has completed.
	 */
	mbuf = hydra_mbuf_alloc(0);
	if (mbuf == NULL) {
		os_trace_err("hydra: %s mbuf allocation failed", __func__);
		r = -1;
		goto ret;
	}

	hydra_isp_host_ctrl_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
ret:
	return r;
}

int hydra_ccp_send_sleep_req(struct hydra_chip *chip)
{
	struct hydra_mbuf            *mbuf = NULL;
	uint8_t                      *addr;
	uint16_t                     bitmask = 0xffff;

	struct hydra_service_manager *service_manager = chip->service_manager;

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_REQ,
					       CCP_HOST_WAKE_SLEEP_REQ_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("hydra_power: mbuf allocation failed");
		return -1;
	}
	addr = mbuf->data;
	/*FIX ME: Change the bit mask after reading from device properties
	 *        As of now it will be FF so that it enables all subsystems for host wake up*/

	CCP_HOST_WAKE_SLEEP_REQ_CAN_WAKE_SET(addr, bitmask);

	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
	return 0;
}

void hydra_ccp_send_service_terminated_rsp(struct hydra_service_manager *service_manager, uint16_t stag)
{
	struct hydra_mbuf *mbuf;

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_SERVICE_TERMINATED_RSP,
					       sizeof(CsrCcpServiceTerminatedRsp));
	if (mbuf == NULL)
		return;

	CCP_SERVICE_TERMINATED_RSP_PACK(mbuf->data, stag);

	os_trace_dbg("hydra: %s, stag = %d", __func__, stag);

	/*sending CCP_SERVICE_TERMINATED_RSP to curator*/
	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
}

void handle_ccp_service_terminated_req(struct hydra_service_manager *service_manager,
				       struct hydra_mbuf            *mbuf)
{
	uint16_t            stag;
	CsrCcpServiceReason status;

	stag = CCP_SERVICE_TERMINATED_REQ_STAG_GET(mbuf->data);
	status = CCP_SERVICE_TERMINATED_REQ_STATUS_GET(mbuf->data);

	os_trace_dbg("hydra: %s, stag = %d, status = %d", __func__, stag, status);

	hydra_ccp_send_service_terminated_rsp(service_manager, stag);
}

void handle_ccp_subsystem_crashed_waiting_ind(struct hydra_service_manager *service_manager,
					      struct hydra_mbuf            *mbuf)
{
	struct hydra_service_notifier subsys;

	subsys.service_manager = service_manager;
	subsys.subsys_id = CCP_SUBSYSTEM_CRASHED_WAITING_IND_SUBSYSTEM_GET(mbuf->data);
	subsys.event_id = HYDRA_SERVICE_EVENT_CRASHED_WAITING_IND;

	os_trace_err("hydra: %s, SubsytemID = %x", __func__, subsys.subsys_id);
	hydra_service_for_each(hydra_service_notify_if_subsys_and_curator_matches, &subsys);

#ifdef HYDRA_AUTOMATIC_COREDUMP
	/* Pause the service manager during coredump, preventing reset */
	os_mutex_lock(&service_manager->mutex);
	service_manager->crashed++;
	if (service_manager->state == HYDRA_SM_INITIALISED) {
		service_manager->state = HYDRA_SM_PAUSED;
		os_trace_dbg("hydra: SM state --> HYDRA_SM_PAUSED");
	}

	/* Allow multiple subsystem crashes to enqueue coredump requests */
	if (service_manager->state == HYDRA_SM_INITIALISED || service_manager->state == HYDRA_SM_PAUSED) {
		os_mutex_unlock(&service_manager->mutex);
		hydra_coredump_schedule_work(&subsys, 0);
	} else {
		/* Not going to coredump, clear the crash */
		os_trace_info("hydra: %s, Sending crash clear request, subsys_id = %d",  __func__, subsys.subsys_id);
		os_mutex_unlock(&service_manager->mutex); /* hydra_ccp_send_crash_clear_req claims */
		hydra_ccp_send_crash_clear_req(service_manager, subsys.subsys_id);
	}
#else
	os_trace_info("hydra: %s, Automatic coredump collection is not enabled! ",  __func__);
	if (!hydra_chip_read_configkey(HYDRA_CRASH_RECOVERY)) {
		os_trace_info("hydra: %s, Sending crash clear request, subsys_id = %d",  __func__, subsys.subsys_id);
		hydra_ccp_send_crash_clear_req(service_manager, subsys.subsys_id);
	} else {
		os_trace_info("hydra: %s, crash recovery is disabled.",  __func__);
	}
#endif
}

void handle_ccp_service_subsystem_recovered_ind(struct hydra_service_manager *service_manager,
						struct hydra_mbuf            *mbuf)
{
	struct hydra_service_notifier subsys;

	subsys.service_manager = service_manager;
	subsys.subsys_id = CCP_SUBSYSTEM_RECOVERED_IND_SUBSYSTEM_GET(mbuf->data);
	subsys.event_id = HYDRA_SERVICE_EVENT_SUBSYS_RECOVERED_IND;

	os_trace_info("hydra: %s, SubsytemID = %x", __func__, subsys.subsys_id);

	hydra_service_for_each(hydra_service_notify_if_subsys_and_curator_matches, &subsys);
}

void hydra_service_suspend_or_resume(struct os_list_node *node, void *arg)
{
	struct hydra_service          *service = (struct hydra_service *)node;
	struct hydra_service_notifier *chip_subsys = arg;

	if (chip_subsys->event_id == HYDRA_SERVICE_EVENT_SUSPEND && service->driver && service->driver->suspend)
		service->driver->suspend(service);
	else if (chip_subsys->event_id == HYDRA_SERVICE_EVENT_RESUME && service->driver && service->driver->resume)
		service->driver->resume(service);
}
int hydra_chip_suspend(struct hydra_chip *chip)
{
	enum hydra_power_state        state;
	int                           err = -1;
	uint16_t                      status = 0;
	struct hydra_service_notifier subsys;

	subsys.service_manager = chip->service_manager;
	subsys.event_id = HYDRA_SERVICE_EVENT_SUSPEND;

	if (chip->power_state != CHIP_POWER_STATE_WORKING) {
		os_trace_err("hydra_power: Wrong chip power state %d", chip->power_state);
		return err;
	}

	hydra_service_for_each(hydra_service_suspend_or_resume, &subsys);

	/* clear down any stale power event from a previous timeout */
	(void)os_event_wait_timed(&chip->power_event, 0);

	/*send sleep_req*/
	os_mutex_lock(&chip->mutex);
	chip->power_state = CHIP_POWER_STATE_SUSPENDING;
	os_mutex_unlock(&chip->mutex);
	if (hydra_ccp_send_sleep_req(chip))
		return err;

	/*wait for sleep_ack or nak*/
	status = os_event_wait_timed(&chip->power_event, 1000);
	switch (status) {
	case CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_ACK_RSP:
		state = CHIP_POWER_STATE_SUSPENDED;
		err = 0;
		break;
	case CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_NAK_RSP:
		state = CHIP_POWER_STATE_WORKING;
		os_trace_info("hydra_power: Recieved NAK from chip for sleep_req");
		break;
	default:
		state = CHIP_POWER_STATE_SUSPENDED;
		err = 0;
		os_trace_err("hydra_power: Power event timed out");
		break;
	}
	os_mutex_lock(&chip->mutex);
	chip->power_state = state;
	os_mutex_unlock(&chip->mutex);
	return err;
}

int hydra_chip_resume(struct hydra_chip *chip)
{
	struct hydra_mbuf             *mbuf = NULL;
	struct hydra_service_manager  *service_manager = chip->service_manager;
	struct hydra_service_notifier subsys;

	subsys.service_manager = chip->service_manager;
	subsys.event_id = HYDRA_SERVICE_EVENT_RESUME;

	hydra_service_for_each(hydra_service_suspend_or_resume, &subsys);

	/* In case of SLEEP_NAK hydra_chip_resume will be called in STATE_WORKING */
	if (chip->power_state == CHIP_POWER_STATE_WORKING)
		return 0;

	if (chip->power_state != CHIP_POWER_STATE_SUSPENDED) {
		os_trace_err("hydra_power: Wrong chip power state %d", chip->power_state);
		return -1;
	}
	os_mutex_lock(&chip->mutex);
	chip->power_state = CHIP_POWER_STATE_WORKING;
	os_mutex_unlock(&chip->mutex);

	mbuf = hydra_create_from_host_ccp_mbuf(CSR_CCP_SIGNAL_ID_HOST_WAKE_AWAKE_IND,
					       CCP_HOST_WAKE_AWAKE_IND_BYTE_SIZE);
	if (mbuf == NULL) {
		os_trace_err("hydra_power: mbuf allocation failed");
		return -1;
	}
	hydra_isp_from_host_send(service_manager->isp_network,
				 service_manager->isp_client,
				 0, 0, mbuf);
	return 0;
}
