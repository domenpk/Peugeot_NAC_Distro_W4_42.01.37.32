/*
 * Hydra driver -- host interfaces (HIFs)
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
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
#ifndef HYDRA_SERVICE_H
#define HYDRA_SERVICE_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/hif.h>
#include <hydra/service_record.h>
#include <hydra/chip.h>

#define HYDRA_SUBSYS_VER_STR_LEN  (128)    /* Length of subsystem version strings */
#define HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX 16
/**
 * @defgroup service Services
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_service_driver;
struct hydra_service_ccp;


/**
 * Service states.
 */
enum hydra_service_state {
	CHIP_DRIVER_SERVICE_INACTIVE,
	CHIP_DRIVER_SERVICE_STARTED,
	CHIP_DRIVER_SERVICE_MAPPED
};

struct hydra_service_info {
	char     ver_str[HYDRA_SUBSYS_VER_STR_LEN];
	uint16_t hw_ver;
	uint32_t fw_rom_ver;
	uint32_t fw_patch_ver;
	bool     populated;
};

struct hydra_service_info_arg {
	unsigned int                 subsys_type;
	struct hydra_service_manager *service_manager;
};

/**
 * A service.
 *
 * The service manager creates a service object for each service
 * advertised by a Hydra chip.
 */
struct hydra_service {
	struct os_list_node  node;
	os_refcount_t        refs;
	os_mutex_t           mutex;

	/**
	 * The curator service that was responsible for creating this
	 * service (or NULL if this is a curator service).
	 */
	struct hydra_service *curator;

	struct hydra_chip    *chip;

	/**
	 * The service manager for this service (we could have more
	 * service managers in case of multiple hydra chips connected to
	 * different host interfaces.
	 */
	struct hydra_service_manager *service_manager;

	/**
	 * Service class.
	 *
	 * The service class is used to find a suitable service driver for
	 * this service.
	 */
	uint16_t            class;

	/**
	 * Type of this host interface for this service .
	 */
	enum hydra_hif_type hif_type;

	/**
	 * Service ID (SID).
	 *
	 * This is a dynamically assigned ID that uniquely identifies this
	 * service.
	 */
	uint16_t sid;

	/**
	 * Was this service automatically started by the chip?
	 *
	 * The curator service is always automatically started.
	 */
	bool                        auto_started;

	/**
	 * Service state.
	 */
	enum hydra_service_state    state;

	/**
	 * If this service available for use by service drivers?
	 */
	bool                        available;

	struct hydra_service_record record;

	/**
	 * The host interface this service has been mapped to.
	 */
	struct hydra_hif            *hif;
	bool                        setup;

	/**
	 * List of queue pairs used by this service.
	 */
	struct os_list              q_pairs;

	/**
	 * HIF driver private data.
	 */
	void                        *hif_data;

	uint16_t                    stag;

	struct hydra_service_ccp    *hydra_service_ccp;

	struct hydra_service_driver *driver;      /**< Driver this service is bound to. */
	void                        *os_device;   /**< OS device pointer for use by the HIF driver. */
	void                        *driver_data; /**< Pointer to service driver data. */

	uint16_t                    bus_id;       /**< Per-chip unique ID. */
	uint32_t                    host_info;    /* We store some HOST IE information here, which HIF drivers can use later */
	struct hydra_service_info   service_info;
	unsigned int                subsys_type;
	uint8_t                     host_event_report_arg[HYDRA_HOST_EVENT_REPORT_ARG_LENGTH_MAX];
	size_t                      host_event_report_arg_length;
	uint32_t                    level;
	uint32_t                    id;
	uint32_t                    CPU;
	uint32_t                    occur;
	uint32_t                    times;
	bool                        host_event_report_populated;
	char                        *fw_subdir;  /**< The fw subdir stored per Curator service (NULL if not Curator service) */
};

/**
 * Lock protecting access to the list of services.
 */
extern os_mutex_t hydra_services_mutex;

void hydra_service_module_init(void);
void hydra_service_module_cleanup(void);

struct hydra_service *hydra_service_create(struct hydra_service *curator, uint16_t class);
void hydra_service_ref(struct hydra_service *service);
void hydra_service_unref(struct hydra_service *service);
int hydra_service_add(struct hydra_service *service);
void hydra_service_del(struct hydra_service *service);
int hydra_service_map(struct hydra_service *service);
void hydra_service_unmap(struct hydra_service *service);
int hydra_service_set_available(struct hydra_service *service);
void hydra_service_set_unavailable(struct hydra_service *service);
void __hydra_service_for_each(os_list_func_t func, void *arg);
void hydra_service_for_each(os_list_func_t func, void *arg);

void hydra_service_set_available_if_curator_matches(struct os_list_node *node, void *arg);
void hydra_service_unmap_if_hif_matches(struct os_list_node *node, void *arg);
void hydra_service_del_and_unref_if_hif_or_curator_matches(struct os_list_node *node, void *arg);
struct hydra_service *hydra_service_find_by_class(struct hydra_service *curator, uint16_t service_class);
struct hydra_service *hydra_service_find_by_subsys_type(struct hydra_service_info_arg *service_info_arg);

struct hydra_service *hydra_service_get_by_sid(uint16_t sid);
int hydra_service_get_or_create_q_pair(struct hydra_service *service,
				       uint16_t conid, bool used, struct hydra_q_pair **q_pair);
void hydra_service_watchdog_reset_notification(struct hydra_hif *hif);

void ptap_service_driver_entered(struct hydra_service *service);
void ptap_service_driver_exited(struct hydra_service *service);
void hydra_service_set_fw_subdir(struct hydra_service *service, char *name);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_SERVICE_H */
