/*
 * Hydra driver -- Service Manager.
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

#ifndef HYDRA_SERVICE_MANAGER_H
#define HYDRA_SERVICE_MANAGER_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/isp.h>
#include <ccp_prim_8.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif


#define SERVICE_MANAGER_CCP_PORT 16

enum hydra_service_manager_state {
	HYDRA_SM_UNINITIALISED,
	HYDRA_SM_CHIP_INIT_PENDING,
	HYDRA_SM_QUERY_SERVICES_PENDING,
	HYDRA_SM_INITIALISED,
	HYDRA_SM_PAUSED,
};

/**
 * CCP service states.
 */
enum hydra_service_ccp_state {
	HYDRA_SERVICE_STOPPED,
	HYDRA_SERVICE_START_REQUESTED,
	HYDRA_SERVICE_START_PENDING_RECEIVED,
	HYDRA_SERVICE_STARTED,
	HYDRA_SERVICE_STOP_REQUESTED,
};
struct hydra_service_manager_module {
	struct hydra_isp_client isp_client;
};

struct hydra_service_ccp {
	struct os_list_node          node;
	struct hydra_service         *service;
	enum hydra_service_ccp_state state;
	CsrCcpServiceRecordHeader    service_record_header;
	uint16_t                     stag;
	os_mutex_t                   mutex;
	os_event_t                   evt;
};

struct hydra_service_manager {
	enum hydra_service_manager_state state;
	struct hydra_service             *curator;
	struct hydra_isp_network         *isp_network;
	struct hydra_isp_client          *isp_client;
	struct os_list                   services;
	os_mutex_t                       mutex;
	os_event_t                       evt;
	os_thread_t                      sm_thread;
	bool                             sm_thread_running;
	int                              crashed;
};

int hydra_service_manager_module_setup(void);
void hydra_service_manager_module_shutdown(void);
int hydra_service_manager_start(struct hydra_service *curator);
void hydra_service_manager_thread(void *arg);
void hydra_service_manager_stop(struct hydra_service *curator);

int hydra_service_start(struct hydra_service *service);
int hydra_service_stop(struct hydra_service *service);

extern int user_space_file_server;

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_SERVICE_MANAGER_H */
