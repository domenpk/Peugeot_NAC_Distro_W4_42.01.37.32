/*
 * Hydra driver -- CCP layer.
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

#ifndef HYDRA_CCP_H
#define HYDRA_CCP_H

#include <oska/all.h>
#include <oska/list.h>
#include <hydra/service_manager.h>
#include <hydra/service_driver.h>
#include <hydra/mbuf.h>

#include <system_prim_8.h>

#include <ccp_prim_8.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

#define hydra_ccp_service_record_to_class(rec) ((CCP_SERVICE_RECORD_HEADER_SERVICE_INDEX_GET(rec)) \
						| (CCP_SERVICE_RECORD_HEADER_SERVICE_CLASS_GET(rec) << 8))


void handle_ccp_service_advertisement_query_rsp(struct hydra_service_manager *service_manager,
						struct hydra_mbuf            *mbuf);

void handle_ccp_chip_init_rsp(struct hydra_service_manager *service_manager,
			      struct hydra_mbuf            *mbuf);

void handle_ccp_service_start_pending_rsp(struct hydra_service_manager *service_manager,
					  struct hydra_mbuf            *mbuf);

void handle_ccp_service_start_cfm(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf);

void handle_ccp_service_start_failure_cfm(struct hydra_service_manager *service_manager,
					  struct hydra_mbuf            *mbuf);

void handle_ccp_service_stop_cfm(struct hydra_service_manager *service_manager,
				 struct hydra_mbuf            *mbuf);

void handle_ccp_service_stop_failure_cfm(struct hydra_service_manager *service_manager,
					 struct hydra_mbuf            *mbuf);

void hydra_chip_init_req(struct hydra_service_manager *service_manager);

void hydra_service_start_req(struct hydra_service *service);

void hydra_service_stop_req(struct hydra_service *service);
void handle_ccp_host_event(struct hydra_service_manager *service_manager,
			   struct hydra_mbuf            *mbuf);
void handle_ccp_crash_notification(struct hydra_service_manager *service_manager,
				   struct hydra_mbuf            *mbuf);
void handle_ccp_crash_recovery(struct hydra_service_manager *service_manager,
			       struct hydra_mbuf            *mbuf);

void handle_ccp_subsystem_ver_ind(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf);
void handle_ccp_subsystem_ver_rsp(struct hydra_service_manager *service_manager,
				  struct hydra_mbuf            *mbuf);
void handle_ccp_subsystem_sleep_rsp(struct hydra_service_manager *service_manager,
				    uint16_t                     signal_id);

void hydra_ccp_send_crash_clear_req(struct hydra_service_manager *service_manager,
				    uint16_t                     subsystem_id);
void handle_ccp_service_terminated_req(struct hydra_service_manager *service_manager,
				       struct hydra_mbuf            *mbuf);
void handle_ccp_subsystem_crashed_waiting_ind(struct hydra_service_manager *service_manager,
					      struct hydra_mbuf            *mbuf);
void handle_ccp_service_subsystem_recovered_ind(struct hydra_service_manager *service_manager,
						struct hydra_mbuf            *mbuf);

const char *hydra_ccp_level_to_string(unsigned int level);
const char *hydra_ccp_subsys_type_to_string(unsigned int subsys_type);

int hydra_ccp_host_reset_req(struct hydra_service_manager *service_manager);
int hydra_ccp_host_ready_ind(struct hydra_service_manager *service_manager);

void hydra_send_event_to_service_driver(struct hydra_service_manager *service_manager,
				uint16_t subsys_id, enum hydra_service_event_type event);

#ifdef HYDRA_AUTOMATIC_COREDUMP
struct hydra_service_notifier;
int hydra_coredump_helper(void);
void hydra_coredump_schedule_work(struct hydra_service_notifier *subsys, uint8_t flags);
#endif
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_CCP_H */
