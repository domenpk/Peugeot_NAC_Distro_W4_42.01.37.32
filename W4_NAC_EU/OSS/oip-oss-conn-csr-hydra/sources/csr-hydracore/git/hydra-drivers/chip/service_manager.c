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
#include <hydra/chip_driver.h>
#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>

#include <oska/trace.h>
#include <hydra/ccp.h>
#include <hydra/file_server.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "service_manager.tmh"
#endif

#define SERVICE_MANAGER_CCP_TIMEOUT_MS (6000)
#define SERVICE_MANAGER_CCP_SERVICE_START_TIMEOUT_MS (20000) /* RSR patches can take ~6s */

struct hydra_service_manager_module service_manager_module;

static void hydra_sm_isp_received(struct hydra_isp_network *isp_network,
				  struct hydra_isp_client *isp_client,
				  uint8_t src_addr, uint8_t src_port,
				  struct hydra_mbuf *mbuf)
{
	struct hydra_service_manager *service_manager = isp_network->service_manager;
	uint16_t signal_id = CCP_HEADER_SIGNAL_ID_GET((CsrCcpHeader *)mbuf->data);
	OS_UNUSED_PARAMETER(isp_client);
	OS_UNUSED_PARAMETER(src_addr);
	OS_UNUSED_PARAMETER(src_port);

	switch (signal_id) {
	case CSR_CCP_SIGNAL_ID_CHIP_INIT_RSP:
		handle_ccp_chip_init_rsp(service_manager,
					 mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_ADVERTISEMENT_QUERY_RSP:
		handle_ccp_service_advertisement_query_rsp(service_manager,
							   mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_START_PENDING_RSP:
		handle_ccp_service_start_pending_rsp(service_manager,
						     mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_START_CFM:
		handle_ccp_service_start_cfm(service_manager,
					     mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_START_FAILURE_CFM:
		handle_ccp_service_start_failure_cfm(service_manager,
						     mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_STOP_CFM:
		handle_ccp_service_stop_cfm(service_manager,
					    mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_STOP_FAILURE_CFM:
		handle_ccp_service_stop_failure_cfm(service_manager,
						    mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_HOST_EVENT_REPORT:
		handle_ccp_host_event(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASHED_IND:
		handle_ccp_crash_notification(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_CRASHED_WAITING_IND:
		handle_ccp_subsystem_crashed_waiting_ind(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_IND:
		handle_ccp_subsystem_ver_ind(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_VERSION_RSP:
		handle_ccp_subsystem_ver_rsp(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_ACK_RSP:
	case CSR_CCP_SIGNAL_ID_HOST_WAKE_SLEEP_NAK_RSP:
		handle_ccp_subsystem_sleep_rsp(service_manager, signal_id);
		break;
	case CSR_CCP_SIGNAL_ID_SERVICE_TERMINATED_REQ:
		handle_ccp_service_terminated_req(service_manager, mbuf);
		break;
	case CSR_CCP_SIGNAL_ID_SUBSYSTEM_RECOVERED_IND:
		handle_ccp_service_subsystem_recovered_ind(service_manager, mbuf);
		break;
	default:
		os_trace_dbg("hydra: %s got signal id = 0x%x", __func__, signal_id);
		break;
	}
}

static void hydra_sm_isp_network_added(struct hydra_isp_network *isp_network,
				       struct hydra_isp_client  *isp_client)
{
	OS_UNUSED_PARAMETER(isp_network);
	OS_UNUSED_PARAMETER(isp_client);
}

static void hydra_sm_isp_network_removed(struct hydra_isp_network *isp_network,
					 struct hydra_isp_client  *isp_client)
{
	OS_UNUSED_PARAMETER(isp_network);
	OS_UNUSED_PARAMETER(isp_client);
}

void hydra_service_manager_thread(void *arg)
{
	struct hydra_service_manager *service_manager = (struct hydra_service_manager *)arg;

	if (user_space_file_server == 1)
		/* Wait for userspace fileserver to attach */
		while (hydra_file_server_is_present() == false && !os_thread_should_stop(&service_manager->sm_thread))
			os_sleep_ms(1000);

	hydra_chip_init_req(service_manager);
	if (os_event_wait_timed(&service_manager->evt, SERVICE_MANAGER_CCP_TIMEOUT_MS) == 0)
		os_trace_err("hydra: %s has timed out", __func__);

	/*
	 * If the driver mode is AUTO, make available any services
	 * discovered by the service manager.
	 */
	if (hydra_chip_driver_mode == HYDRA_CHIP_DRIVER_MODE_AUTO) {
		hydra_service_for_each(hydra_service_set_available_if_curator_matches, service_manager->curator);

		/* Tell service drivers if we've reset the chip, after the services
		 * have been marked available.
		 */
		if (service_manager->curator->hif->reset) {
			os_trace_info("hydra: %s notify reset complete", __func__);
			hydra_service_watchdog_reset_notification(service_manager->curator->hif);
			service_manager->curator->hif->reset = false;
		}
	}
	os_trace_dbg("hydra: %s waits", __func__);
	return;
}

/**
 * Start Service Manager for a given Curator.
 *
 * This will create a hydra_service_manager structure for the given
 * curator, it will initialise fields in the structure, it will setup
 * an ISP network associated with the curator, it will enquiry for
 * available services and will block the calling process (Chip Driver)
 * until all advertised services will be created and added to the Chip
 * Driver.
 *
 * @param curator The curator needing a Service Manager.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_manager_start(struct hydra_service *curator)
{
	struct hydra_service_manager *service_manager;
	int                          ret;

	service_manager = os_alloc(sizeof(*service_manager));
	if (service_manager == NULL)
		return -ENOMEM;

	os_list_init(&service_manager->services);
	os_mutex_init(&service_manager->mutex);
	os_event_init(&service_manager->evt);
	service_manager->curator = curator;
	service_manager->isp_client = &service_manager_module.isp_client;
	service_manager->state = HYDRA_SM_UNINITIALISED;
	service_manager->sm_thread_running = false;
	service_manager->crashed = 0;
	curator->service_manager = service_manager;

	ret = hydra_isp_network_setup((void*)service_manager,HYDRA_ISP_HOSTMSG);


	if (hydra_chip_driver_mode != HYDRA_CHIP_DRIVER_MODE_MANUAL) {
		ret = os_thread_create(&service_manager->sm_thread, "service_mgr_thread", (void *)hydra_service_manager_thread, (void *)service_manager);
		if (ret == 0)
			service_manager->sm_thread_running = true;
	}

	return ret;
}

/**
 * Stop the service manager for a chip.
 *
 * This will shutdown the ISP network for the given curator and will
 * free the hydra_service_manager structure.
 *
 * @param curator The curator service of the chip.
 */
void hydra_service_manager_stop(struct hydra_service *curator)
{
	struct hydra_service_manager *service_manager = curator->service_manager;
	struct os_list_node          *node, *next;

	os_trace_dbg("hydra: %s enter", __func__);

	if (!service_manager)
		return;

	if (service_manager->sm_thread_running == true) {
		os_thread_stop(&service_manager->sm_thread, NULL);
		service_manager->sm_thread_running = false;
	}
	hydra_isp_network_shutdown((void*)service_manager,HYDRA_ISP_HOSTMSG);

	for (node = os_list_head(&service_manager->services), next = node->next;
	     node != os_list_end(&service_manager->services);
	     node = next, next = node->next) {
		struct hydra_service_ccp *service_ccp = (struct hydra_service_ccp *)node;

		os_list_del(&service_ccp->node);

		os_mutex_destroy(&service_ccp->mutex);
		os_free(service_ccp);
	}

	curator->service_manager = NULL;
	os_mutex_destroy(&service_manager->mutex);

	os_free(service_manager);

	os_trace_dbg("hydra: %s exit", __func__);
}

/**
 * Start a service.
 *
 * The service manager will send a service start request to the
 * curator and then wait until the service has been started (or if the
 * service could not be started).
 *
 * @param service The service to start.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_start(struct hydra_service *service)
{
	struct hydra_service_ccp *service_ccp = service->hydra_service_ccp;
	int                      ret;

	if (service_ccp->state == HYDRA_SERVICE_STARTED) {
		service->state = CHIP_DRIVER_SERVICE_STARTED;
		return 0;
	}

	hydra_service_start_req(service);

	/* Wait longer for service start operations due to patch download */
	ret = os_event_wait_timed(&service_ccp->evt,
				  SERVICE_MANAGER_CCP_SERVICE_START_TIMEOUT_MS);

	if (ret == 0) {
		service->state = CHIP_DRIVER_SERVICE_INACTIVE;
		os_trace_err("hydra: S%d: %s has timed out", service->sid, __func__);
		return -ETIMEDOUT;
	} else {
		if (service_ccp->state == HYDRA_SERVICE_STOPPED) {
			/* Got a service_start_failure_cfm */
			service->state = CHIP_DRIVER_SERVICE_INACTIVE;
			os_trace_err("hydra: S%d: %s failed", service->sid, __func__);
		} else
			service->state = CHIP_DRIVER_SERVICE_STARTED;
		return 0;
	}
}

/**
 * Stop a service.
 *
 * The service manager will send a service stop request to the curator
 * and then wait until the service has been stopped.
 *
 * @param service The service to start.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_stop(struct hydra_service *service)
{
	struct hydra_service_ccp *service_ccp = service->hydra_service_ccp;
	int                      ret;

	if (service_ccp->state == HYDRA_SERVICE_STOPPED)
		service->state = CHIP_DRIVER_SERVICE_INACTIVE;

	hydra_service_stop_req(service);

	/* wait to complete the operations */
	ret = os_event_wait_timed(&service_ccp->evt, SERVICE_MANAGER_CCP_TIMEOUT_MS);
	if (ret == 0)
		os_trace_err("hydra: S%d: %s has timed out", service->sid, __func__);

	service->state = CHIP_DRIVER_SERVICE_INACTIVE;

	return (ret == 0) ? -ETIMEDOUT : 0;
}

/**
 * Setup Service Manager Module.
 *
 * Called during Chip Driver initialization. It is responsible for ISP
 * module setup, and Service Manager ISP client registration on ISP
 * module.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_manager_module_setup(void)
{
	struct hydra_isp_client *isp_client;
	int                     ret = 0;

	hydra_isp_module_setup();

	isp_client = &service_manager_module.isp_client;
	isp_client->address = 16;
	isp_client->port    = 0;
	isp_client->isp_received = hydra_sm_isp_received;
	isp_client->isp_network_added = hydra_sm_isp_network_added;
	isp_client->isp_network_removed = hydra_sm_isp_network_removed;

	hydra_isp_register(isp_client);

	/* Kernel fileserver is not started in manual mode, as a userspace test tool
	 * may attach to test the protocol. Option 2 overrides this behaviour.
	 */
	if ((user_space_file_server == 0 && hydra_chip_driver_mode != HYDRA_CHIP_DRIVER_MODE_MANUAL) ||
	    user_space_file_server == 2)
		ret = hydra_file_server_module_setup();
	return ret;
}

/**
 * Shutdown Service Manager Module.
 *
 * It is called during cleanup of chip driver. It is responsible for
 * Service Manager ISP client unregistration on ISP module and for ISP
 * module shutdown.
 */
void hydra_service_manager_module_shutdown(void)
{
	hydra_isp_unregister(&service_manager_module.isp_client);

	if ((user_space_file_server == 0 && hydra_chip_driver_mode != HYDRA_CHIP_DRIVER_MODE_MANUAL) ||
	    user_space_file_server == 2)
		hydra_file_server_module_shutdown();
	hydra_isp_module_shutdown();
}
