/*
 * Hydra driver -- services.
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
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/chip_driver.h>
#include <hydra/ccp.h>
#include <hydra/wakelock.h>
#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "service.tmh"
#endif

static struct hydra_wakelock	   hydra_wl;
os_mutex_t                         hydra_services_mutex;
static struct os_list              services;

static void __hydra_service_unmap(struct hydra_service *service);
static void __hydra_service_set_unavailable(struct hydra_service *service);

/**
 * Initialize the service sub-module.
 */
void hydra_service_module_init(void)
{
	hydra_wake_lock_init(&hydra_wl, "hydra_wl");
	os_list_init(&services);
	os_mutex_init(&hydra_services_mutex);
}

/**
 * Clean-up the service sub-module.
 */
void hydra_service_module_cleanup(void)
{
	os_mutex_destroy(&hydra_services_mutex);
	hydra_wake_lock_exit(&hydra_wl);
}

static bool match_sid(struct os_list_node *node, void *arg)
{
	struct hydra_service *service = (struct hydra_service *)node;
	unsigned             sid = *(unsigned *)arg;

	return service->sid == sid;
}

/**
 * Find of the service with a specified ID.
 *
 * @note services_mutex must be held.
 *
 * @param sid The SID.
 *
 * @return The pointer to the matching service; or NULL if no service
 * matches.
 */
static struct hydra_service *hydra_service_find_by_sid(unsigned sid)
{
	struct os_list_node *node;

	node = os_list_find(&services, match_sid, &sid);
	if (node)
		return (struct hydra_service *)node;
	return NULL;
}

struct match_bus_id_data {
	struct hydra_service *curator;
	uint16_t             bus_id;
};
struct match_class_and_chip {
	struct hydra_service *curator;
	uint16_t             class;
};

static bool match_bus_id(struct os_list_node *node, void *arg)
{
	struct hydra_service     *service = (struct hydra_service *)node;
	struct match_bus_id_data *match = arg;

	return service->bus_id == match->bus_id;
}

static struct hydra_service *hydra_service_find_by_bus_id(struct hydra_service *curator,
							  uint16_t             bus_id)
{
	struct match_bus_id_data match;
	struct os_list_node      *node;

	match.curator = curator;
	match.bus_id  = bus_id;

	node = os_list_find(&services, match_bus_id, &match);
	if (node)
		return (struct hydra_service *)node;
	return NULL;
}
bool match_class(struct os_list_node *node, void *arg)
{
	struct hydra_service        *service = (struct hydra_service *)node;
	struct match_class_and_chip *match = (struct match_class_and_chip *)arg;

	return service->curator == match->curator && service->class == match->class;
}


struct hydra_service *hydra_service_find_by_class(struct hydra_service *curator, uint16_t service_class)
{
	struct os_list_node         *node;
	struct match_class_and_chip match;

	match.class = service_class;
	match.curator = curator;

	node = os_list_find(&services, match_class, &match);
	if (node)
		return (struct hydra_service *)node;
	return NULL;
}

static bool match_subsys_type(struct os_list_node *node, void *arg)
{
	struct hydra_service          *service = (struct hydra_service *)node;
	struct hydra_service_info_arg *service_info_arg = (struct hydra_service_info_arg *)arg;

	if ((service->subsys_type != CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR && service_info_arg->service_manager->curator == service->curator &&
	     service_info_arg->subsys_type == service->subsys_type)
	    || (service->subsys_type == CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR && service_info_arg->service_manager->curator == service &&
		service_info_arg->subsys_type == service->subsys_type))
		return TRUE;
	return FALSE;
}


struct hydra_service *hydra_service_find_by_subsys_type(struct hydra_service_info_arg *service_info_arg)
{
	struct os_list_node *node;

	node = os_list_find(&services, match_subsys_type, service_info_arg);
	if (node)
		return (struct hydra_service *)node;
	return NULL;
}

static int hydra_service_create_and_map_q_pair(struct hydra_service *service, uint16_t conid,
					       struct hydra_q_pair **new_q_pair)
{
	struct hydra_q_pair *q_pair;
	int                 ret;

	if (service->state != CHIP_DRIVER_SERVICE_MAPPED)
		return -EINVAL;

	q_pair = hydra_q_pair_create(service, conid);
	if (q_pair == NULL) {
		ret = -ENOMEM;
		goto err;
	}

	ret = hydra_hif_map_q_pair(service->hif, q_pair);
	if (ret < 0)
		goto err;

	*new_q_pair = q_pair;
	return 0;

err:
	hydra_q_pair_unref(q_pair);
	return ret;
}

static void hydra_service_free(void *arg)
{
	struct hydra_service *service = arg;
	struct hydra_chip    *chip = NULL;
	struct hydra_service *curator = service->curator;

	hydra_service_unref(curator);

	os_mutex_destroy(&service->mutex);
	os_refcount_destroy(&service->refs);
	if ((curator != NULL) && (service->hif != NULL)) {
		chip = curator->chip;
		chip->usage_count--;
		/*Turn off the HIF*/
		if ((chip->usage_count == 0) && (hydra_chip_driver_mode != HYDRA_CHIP_DRIVER_MODE_MANUAL)) {
			/*No active service now*/
			service->hif->shutdown(service->hif, service);
			os_mutex_lock(&chip->mutex);
			chip->is_hif_down = true;
			os_mutex_unlock(&chip->mutex);
		}
	}
	os_free(service->record.ies);
	os_free(service->fw_subdir);
	os_free(service);
}

static CsrSystemSubsystemType hydra_ccp_get_systemsubsys_type(uint16_t class)
{
	/* The LSB contains the index within the class, so
	 * the subsystem is derived from the MSB.
	 */
	switch (class & 0xff00) {
	case HYDRA_SERVICE_CLASS_BLUETOOTH:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_BT;
	case HYDRA_SERVICE_CLASS_WLAN:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_WLAN;
	case HYDRA_SERVICE_CLASS_AUDIO:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_AUDIO;
	case HYDRA_SERVICE_CLASS_GNSS:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_GNSS;
	case HYDRA_SERVICE_CLASS_NFC:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_NFC;
	case HYDRA_SERVICE_CLASS_CURATOR:
		return CSR_SYSTEM_SUBSYSTEM_TYPE_CURATOR;
	case HYDRA_SERVICE_CLASS_MISC:
	default:
		return (CsrSystemSubsystemType)0xFFFF;
	}
}

/**
 * Create a service.
 *
 * This allocates and iniatializes a new service for a given class.
 *
 * The service has an initial reference count of 1 and should be
 * dereferenced (by calling hydra_service_unref()) when no longer
 * required.
 *
 * @param curator The curator responsible for creating this service
 *                (or NULL if this is a curator service).
 * @param class   The service class.
 *
 * @return A pointer to the new service; or NULL if insufficient
 * memory was available.
 */
struct hydra_service *hydra_service_create(struct hydra_service *curator, uint16_t class)
{
	struct hydra_service *service;
	struct hydra_chip    *chip = NULL;

	service = os_alloc(sizeof(*service));
	if (service == NULL)
		return NULL;

	os_refcount_init(&service->refs, hydra_service_free, service);
	os_list_init(&service->q_pairs);
	os_mutex_init(&service->mutex);
	service->curator = curator;
	service->class = class;
	service->subsys_type = hydra_ccp_get_systemsubsys_type(service->class);

	/*This is for hif start and turn off*/
	if ((curator != NULL)) {
		/* Initially the hif for all service will be initialised to curator hif*/
		service->hif = curator->hif;
		chip = curator->chip;
		service->chip = chip;
		/*We dont have to do anything if driver is in manual mode*/
		/*And we turn on the chip only if we have turned it off*/
		if ((true == chip->is_hif_down) && (hydra_chip_driver_mode != HYDRA_CHIP_DRIVER_MODE_MANUAL)) {
			/*Start the chip now*/
			curator->hif->setup(curator->hif, service, NULL, 0);
			os_mutex_lock(&chip->mutex);
			chip->is_hif_down = false;
			os_mutex_unlock(&chip->mutex);
		}
		chip->usage_count++;
	}
	return service;
}

/**
 * Increase the service's reference count.
 *
 * @param service The service.
 */
void hydra_service_ref(struct hydra_service *service)
{
	os_refcount_get(&service->refs);
}

/**
 * Decrase the service's reference count.
 *
 * If the service's reference count reaches zero the memory will be
 * freed.
 *
 * This function does nothing if \e service is NULL.
 *
 * @param service The service.
 */
void hydra_service_unref(struct hydra_service *service)
{
	if (service)
		os_refcount_put(&service->refs);
}

static uint16_t new_sid(void)
{
	uint16_t sid = 0;

	for (;; ) {
		if (!hydra_service_find_by_sid(sid))
			return sid;
		sid++;
		/* Don't use the packet tap's default SID as a real SID. */
		if (sid == PTAP_SID_DEFAULT)
			sid = 0;
	}
}

static uint16_t new_bus_id(struct hydra_service *service)
{
	uint16_t bus_id = 1;

	if (service->curator == NULL)
		return 0;

	for (;; ) {
		if (!hydra_service_find_by_bus_id(service->curator, bus_id))
			return bus_id;
		bus_id++;
	}
}

/**
 * Add a service to the system.
 *
 * @param service The service.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_add(struct hydra_service *service)
{
	if (service->auto_started)
		service->state = CHIP_DRIVER_SERVICE_STARTED;
	else
		service->state = CHIP_DRIVER_SERVICE_INACTIVE;

	os_mutex_lock(&hydra_services_mutex);
	service->sid    = new_sid();
	service->bus_id = new_bus_id(service);
	os_list_add_tail(&services, &service->node);
	os_mutex_unlock(&hydra_services_mutex);

	return 0;
}

static void __hydra_service_del(struct hydra_service *service)
{
	if (!service || !service->node.prev || !service->node.next)
		return;

	__hydra_service_set_unavailable(service);
	hydra_service_disable(service);

	os_list_del(&service->node);
}

/**
 * Remove a service from the system.
 *
 * The service will be set to the INACTIVE or STARTED state (depending
 * on whether the service was automatically started or not).
 *
 * This does nothing if the service was not successfully added with
 * hydra_service_add().
 *
 * @param service The service.
 */
void hydra_service_del(struct hydra_service *service)
{
	os_mutex_lock(&hydra_services_mutex);
	__hydra_service_del(service);
	os_mutex_unlock(&hydra_services_mutex);
}

static int __hydra_service_map(struct hydra_service *service)
{
	struct hydra_hif *hif;
	const uint8_t    *hif_info;
	size_t           hif_info_len;
	int              ret;

	OS_ASSERT(service->state == CHIP_DRIVER_SERVICE_STARTED);

	ret = hydra_service_record_find_hif(service, &hif, &hif_info, &hif_info_len);
	if (ret < 0) {
		os_trace_err("hydra_service_record_find_hif did not match (%d)", ret);
		return ret;
	}

	service->state = CHIP_DRIVER_SERVICE_MAPPED;
	service->hif = hif;

	ret = hydra_hif_setup(hif, service, hif_info, hif_info_len);
	if (ret < 0) {
		os_trace_err("hydra_hif_setup failed (%d) while mapping service", ret);
		goto err;
	}
	return 0;

err:
	__hydra_service_unmap(service);
	return ret;
}

/**
 * Map a service to a host interface.
 *
 * This sets the state of the STARTED service to MAPPED.  The host
 * interface to use is found (and setup) using the HIF Info IE in the
 * service record.
 *
 * @param service The service to map.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_map(struct hydra_service *service)
{
	int ret;

	os_mutex_lock(&service->mutex);

	if (service->state != CHIP_DRIVER_SERVICE_STARTED) {
		os_trace_err("cannot map service in %d state", service->state);
		ret = -EINVAL;
		goto out;
	}

	ret = __hydra_service_map(service);

out:
	os_mutex_unlock(&service->mutex);
	return ret;
}

static void __hydra_service_unmap(struct hydra_service *service)
{
	struct os_list_node *node, *next;

	OS_ASSERT(service->state == CHIP_DRIVER_SERVICE_MAPPED);

	for (node = os_list_head(&service->q_pairs), next = node->next;
	     node != os_list_end(&service->q_pairs);
	     node = next, next = node->next) {
		struct hydra_q_pair *q_pair = (struct hydra_q_pair *)node;
		hydra_ptap_detach(q_pair->ptap, q_pair);
		hydra_hif_unmap_q_pair(service->hif, q_pair);
	}

	hydra_hif_shutdown(service->hif, service);

	service->hif = NULL;
	service->state = CHIP_DRIVER_SERVICE_STARTED;
}

/**
 * Unmap a service from its host interface.
 *
 * This sets a the state of the MAPPED service to STARTED.  All queue
 * pairs are unmapped and removed, and the host interface is shutdown.
 *
 * @param service The service.
 */
void hydra_service_unmap(struct hydra_service *service)
{
	os_mutex_lock(&service->mutex);

	if (service->state != CHIP_DRIVER_SERVICE_MAPPED) {
		os_trace_err("unmapping service in %d state", service->state);
		goto out;
	}

	__hydra_service_unmap(service);

out:
	os_mutex_unlock(&service->mutex);
}

static int __hydra_service_set_available(struct hydra_service *service)
{
	struct hydra_hif *hif;
	int              ret = -EAGAIN;

	hif = service->curator->hif;

	if (!service->available) {
		service->available = true;
		ret = hif->create_child(hif, service, false);
		if (ret < 0)
			service->available = false;
	}
	return ret;
}

/**
 * Make a service available to service drivers.
 *
 * This creates the child device necessary for the platform's
 * device/driver manager to load the matching service driver (if
 * required) and bind it to the device, ultimately calling the
 * driver's probe entry point.
 *
 * @param service The service to make available.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_set_available(struct hydra_service *service)
{
	int ret;

	/* Using services_mutex instead of service->mutex as (on some
	 * platforms) this may directly call a service driver's probe
	 * entry point. */
	os_mutex_lock(&hydra_services_mutex);
	ret = __hydra_service_set_available(service);
	os_mutex_unlock(&hydra_services_mutex);

	return ret;
}

static void __hydra_service_set_unavailable(struct hydra_service *service)
{
	struct hydra_hif *hif;

	if (service->available) {
		hif = service->curator->hif;
		if (hif != NULL)
			hif->destroy_child(hif, service, false);
	}
	service->available = false;
}

/**
 * Make a service unavailable to service drivers.
 *
 * The child device created in hydra_service_set_available() is
 * destroyed.  If the service is bound to a driver, it will be unbound
 * and the driver's remove entry point will be called.  The driver
 * itself may be unloaded (if not used by another service).
 *
 * @param service The service to make unavailable.
 */
void hydra_service_set_unavailable(struct hydra_service *service)
{
	os_mutex_lock(&hydra_services_mutex);
	__hydra_service_set_unavailable(service);
	os_mutex_unlock(&hydra_services_mutex);
}

void hydra_service_set_available_if_curator_matches(struct os_list_node *node, void *arg)
{
	struct hydra_service *service = (struct hydra_service *)node;
	struct hydra_service *curator = arg;

	if (service->curator == curator)
		__hydra_service_set_available(service);
}

void hydra_service_unmap_if_hif_matches(struct os_list_node *node, void *arg)
{
	struct hydra_service *service = (struct hydra_service *)node;
	struct hydra_hif     *hif = arg;

	os_mutex_lock(&service->mutex);

	if (service->curator && service->hif == hif)
		__hydra_service_unmap(service);

	os_mutex_unlock(&service->mutex);
}

/**
 * Inform service drivers about an event (watchdog)
 *
 * @param node service structure
 *
 * @param arg NULL
 */
void hydra_service_drivers_notify_event(struct os_list_node *node, void *arg)
{
	struct hydra_service          *service = (struct hydra_service *)node;
	enum hydra_service_event_type event = HYDRA_SERVICE_EVENT_WATCHDOG_RESET;
	OS_UNUSED_PARAMETER(arg);

	os_trace_dbg("hydra: %s", __func__);

	if ((service->driver) && (service->driver->event))
		service->driver->event(service, event);
	else
		os_trace_dbg("Event %d occured for service 0x%x but could not notify", event, service->class);
}

void hydra_service_del_and_unref_if_hif_or_curator_matches(struct os_list_node *node, void *arg)
{
	struct hydra_service *service = (struct hydra_service *)node;
	struct hydra_hif     *hif = arg;

	/*We want to delete all the services which matches HIF which is removed
	 * and we dont want to delete curator yet*/
	if ((service->hif == hif || service->curator == hif->chip->curator) && (service->curator)) {
		__hydra_service_del(service);
		hydra_service_unref(service);
	}
}

/**
 * Like hydra_service_for_each() except #hydra_services_mutex must
 * already be locked.
 */
void __hydra_service_for_each(os_list_func_t func, void *arg)
{
	os_list_for_each(&services, func, arg);
}

/**
 * For each service, call a function.
 *
 * @param func The function to call.
 * @param arg  The argument to pass to \e func.
 */
void hydra_service_for_each(os_list_func_t func, void *arg)
{
	os_mutex_lock(&hydra_services_mutex);
	os_list_for_each(&services, func, arg);
	os_mutex_unlock(&hydra_services_mutex);
}

/**
 * Get the service with a given SID.
 *
 * The reference count of the service is increased.
 *
 * @param sid The SID of the service to find.
 *
 * @return The pointer to the referenced service; or NULL if the
 * service could not be found.
 */
struct hydra_service *hydra_service_get_by_sid(uint16_t sid)
{
	struct hydra_service *service;

	os_mutex_lock(&hydra_services_mutex);

	service = hydra_service_find_by_sid(sid);
	if (service)
		hydra_service_ref(service);

	os_mutex_unlock(&hydra_services_mutex);

	return service;
}

/**
 * Set the service's driver data pointer.
 *
 * A service driver may use this to store a pointer to its per-service
 * state within the service (so it is accesible from the service
 * driver callbacks).
 *
 * @param service  The service.
 * @param drv_data Pointer to the service driver's per-service state.
 *
 * @see hydra_service_get_driver_data()
 */
void hydra_service_set_driver_data(struct hydra_service *service, void *drv_data)
{
	service->driver_data = drv_data;
}

/**
 * Get the service's driver data pointer.
 *
 * This retrieve the pointer set by hydra_service_set_driver_data().
 *
 * @param service     The service.
 *
 * @return Pointer to the service driver's per-service state.
 */
void *hydra_service_get_driver_data(struct hydra_service *service)
{
	return service->driver_data;
}

/**
 * Get the service's SID.
 *
 * @param service The service.
 *
 * @return The service's SID.
 */
uint16_t hydra_service_get_sid(struct hydra_service *service)
{
	return service->sid;
}

/*
 * Start to reset the chip if recovery is permitted.
 * The reset is asynchronous.
 */
static void request_reset(struct hydra_service *service)
{
	int allow_recovery = !hydra_chip_read_configkey(HYDRA_CRASH_RECOVERY);

	if (allow_recovery)
		(void)hydra_ccp_host_reset_req(service->curator->service_manager);
	else
		os_trace_info("hydra: %s: recovery is disabled", __func__);
}

void hydra_service_failed(struct hydra_service *service)
{
	if (!service)
		return;

#ifdef HYDRA_AUTOMATIC_COREDUMP
	if (service->curator->service_manager) {
		struct hydra_service_notifier subsys;
		struct hydra_service_manager *service_manager = service->curator->service_manager;

		os_mutex_lock(&service_manager->mutex);
		service_manager->crashed++;

		if (service_manager->state != HYDRA_SM_INITIALISED)
			os_trace_err("hydra: %s, State = %d", __func__, service_manager->state);

		service_manager->state = HYDRA_SM_PAUSED;
		os_trace_dbg("hydra: SM state --> HYDRA_SM_PAUSED");
		os_mutex_unlock(&service_manager->mutex);

		subsys.service_manager = service_manager;
		subsys.subsys_id = service->record.provider;

		hydra_coredump_schedule_work(&subsys, HYDRA_SERVICE_FAILED);
	}
#else
	if (!hydra_chip_read_configkey(HYDRA_CRASH_RECOVERY))
		hydra_service_notify_event(service, HYDRA_SERVICE_EVENT_SERVICE_RESET);
	else
		os_trace_info("hydra: %s, crash recovery is disabled.",  __func__);
#endif
}

/**
 * Enable a service.
 *
 * The service will be started and mapped to the host interface used
 * by the service.
 *
 * @param service The service to enable.
 *
 * @return 0 if the enable is in progress (or completed); -ve if the
 * service cannot be enabled (i.e., it's not INACTIVE).
 */
int hydra_service_enable(struct hydra_service *service)
{
	int ret;
	bool awake = false;

	os_mutex_lock(&service->mutex);
	hydra_wake_lock(&hydra_wl);

	switch (service->state) {
	case CHIP_DRIVER_SERVICE_INACTIVE:
		/* Disable deep sleep while the service initialises.
		 * We know that the Curator HIF must wake to request the service
		 * start, so we request that it remains awake afterwards.
		 */
		hydra_hif_sleep_forbid(service->curator->hif);
		awake = true;

		ret = hydra_service_start(service);
		if (ret < 0) {
			/* Attempt to reset the whole chip if the service fails to start */
			request_reset(service);
			goto out;
		}
	/* fall through */
	case CHIP_DRIVER_SERVICE_STARTED:
		/* Note: this implementation does not cater for waking from
		 * deep sleep when the service is already started.
		 */
		ret = __hydra_service_map(service);
		if (ret < 0)
			os_trace_err("hydra: S%d: unable to map (%d)", service->sid, ret);
		break;
	default:
		ret = -EAGAIN;
		break;
	}
out:
	/* The service has started, its driver's HIF setup() callback was called,
	 * so the Curator HIF may vote to allow deep sleep again.
	 * Should the service's HIF function driver require that the chip remain awake
	 * it must vote inside its HIF setup() callback (e.g. via hydra_sdio_func_active())
	 */
	if (awake)
		hydra_hif_sleep_allow(service->curator->hif);

	hydra_wake_unlock(&hydra_wl);
	os_mutex_unlock(&service->mutex);
	return ret;
}

int hydra_service_enable_nomap(struct hydra_service *service)
{
	int ret = 0;

	os_mutex_lock(&service->mutex);
	hydra_wake_lock(&hydra_wl);

	switch (service->state) {
	case CHIP_DRIVER_SERVICE_INACTIVE:
		ret = hydra_service_start(service);
		if (ret < 0) {
			/* Attempt to reset the whole chip if the service fails to start */
			request_reset(service);
		}
		break;
	case CHIP_DRIVER_SERVICE_STARTED:
		break;
	default:
		ret = -EAGAIN;
		break;
	}

	hydra_wake_unlock(&hydra_wl);
	os_mutex_unlock(&service->mutex);
	return ret;
}

/**
 * Disable a service.
 *
 * The service will be unmapped and then stopped.
 *
 * @param service The service to disable.
 *
 * @return 0 if the enable is in progress (or completed); -ve if the
 * service cannot be disabled

 */
int hydra_service_disable(struct hydra_service *service)
{
	int ret = 0;
	int resetting = 0;

	os_mutex_lock(&service->mutex);
	hydra_wake_lock(&hydra_wl);

	if (service->hif)
		resetting = hydra_hif_get_state(service->hif);

	switch (service->state) {
	case CHIP_DRIVER_SERVICE_MAPPED:
		__hydra_service_unmap(service);
	/* fall through */
	case CHIP_DRIVER_SERVICE_STARTED:
		if (resetting) {
			/* Skip sending SERVICE_STOP_REQ if chip is in resetting state */
			os_trace_info("hydra: %s, card is in resetting state, sid = %d", __func__, service->sid);
			service->state = CHIP_DRIVER_SERVICE_INACTIVE;
			ret = -EAGAIN;
			break;
		}
		if (!service->auto_started)
			ret = hydra_service_stop(service);
		break;
	case CHIP_DRIVER_SERVICE_INACTIVE:
		break;
	}

	hydra_wake_unlock(&hydra_wl);
	os_mutex_unlock(&service->mutex);

	return ret;
}

/**
 * Get an existing queue pair for a service, or create and map a new
 * one.
 *
 * The service must be MAPPED.
 *
 * The reference count of the queue pair is increased.
 *
 * @param service The service.
 * @param conid   The CONID of the queue pair.
 * @param used    Set the queue pair as used by a service driver?
 * @param q_pair  Returns the referenced queue pair.
 *
 * @return 0 if the queue pair was found or was succesfully created;
 * -ve error code if the queue queue did not exist and could not be
 * created or mapped.
 */
int hydra_service_get_or_create_q_pair(struct hydra_service *service,
				       uint16_t conid, bool used, struct hydra_q_pair **q_pair)
{
	int ret = 0;

	*q_pair = hydra_q_pair_find_by_conid(&service->q_pairs, conid);
	if (*q_pair == NULL)
		ret = hydra_service_create_and_map_q_pair(service, conid, q_pair);
	else
		hydra_q_pair_ref(*q_pair);
	if (ret == 0)
		if (used)
			(*q_pair)->used = true;

	return ret;
}

void hydra_service_notify_event(struct hydra_service *service, enum hydra_service_event_type event)
{
	/* Log a crash, even if a service driver has no handler installed,
	 * this should make the log clearer by displaying both the subsys ID and type
	 */
	if (event == HYDRA_SERVICE_EVENT_CRASH)
		os_trace_err("hydra: S%d: SubsystemID 0x%x, SubsystemType 0x%x (%s) crashed",
			service->sid, service->record.provider, service->subsys_type, hydra_ccp_subsys_type_to_string(service->subsys_type));

	if (service->driver && service->driver->event) {
		os_trace_info("hydra: event %d occured for S%d", event, service->sid);
		service->driver->event(service, event);
	}
}

/**
 * Create a queue pair for a service driver.
 *
 * The queue pair is created and mapped to the service's host
 * interface.
 *
 * The queue pair should be destroyed with
 * hydra_service_destroy_q_pair() when it is no longer required.
 *
 * @param service The service.
 * @param conid   The CONID for the new queue.
 * @param q_pair  Returns the new queue pair.
 *
 * @return 0 on sucess; -ve error code otherwise.
 */
int hydra_service_create_q_pair(struct hydra_service *service, uint16_t conid,
				struct hydra_q_pair **q_pair)
{
	int ret;

	os_mutex_lock(&service->mutex);
	ret = hydra_service_get_or_create_q_pair(service, conid, true, q_pair);
	os_mutex_unlock(&service->mutex);

	return ret;
}

/**
 * Destroy a queue pair created by a service driver.
 *
 * All mbufs enqueued on this queue pair will be cancelled and
 * flushed.  Mbufs must not be enqueued on a queue pair that is being
 * destroyed (see hydra_service_enqueue() for details).
 *
 * @note Do not call this from an mbuf completion as it may deadlock.
 *
 * @param service The service whose queue pair is to be destroyed.
 * @param q_pair  The queue pair to destroy.
 */
void hydra_service_destroy_q_pair(struct hydra_service *service, struct hydra_q_pair *q_pair)
{
	struct hydra_q *from_host, *to_host;

	if (q_pair == NULL)
		return;

	os_mutex_lock(&service->mutex);

	q_pair->used = false;

	if (q_pair->ptap_state == HYDRA_PTAP_Q_CONTROLLED) {
		from_host = q_pair->to_ptap;
		to_host = q_pair->from_ptap;
	} else {
		from_host = q_pair->from_host;
		to_host = q_pair->to_host;
	}

	hydra_q_cancel_all(from_host, HYDRA_MBUF_STATUS_CANCELED);
	hydra_q_cancel_all(to_host, HYDRA_MBUF_STATUS_CANCELED);

	/*
	 * If this queue pair isn't attached, the queue pair can be
	 * unmapped.
	 */
	if (q_pair->ptap_state == HYDRA_PTAP_Q_UNATTACHED)
		hydra_hif_unmap_q_pair(service->hif, q_pair);

	os_mutex_unlock(&service->mutex);

	hydra_q_flush(from_host);
	hydra_q_flush(to_host);

	hydra_q_pair_unref(q_pair);
}

/**
 * Enqueue an mbuf from a service driver.
 *
 * This is used by service drivers to enqueue an mbuf on the to-host
 * or from-host queue of a queue pair.
 *
 * Do not enqueue mbufs onto a queue pair after calling
 * hydra_service_destroy_q_pair() as a deadlock (or crash) may occur.
 * As an exception, hydra_service_enqueue() may be safely called from
 * an mbuf complete callback provided:
 *
 * - mbuf->status != #HYDRA_MBUF_STATUS_CANCELED
 * - The mbuf is being enqueued onto the same queue (same queue pair
 *   and same direction).
 *
 * @param service The service enqueuing the mbuf.
 * @param q_pair  The queue pair the mbuf is for.
 * @param dir     The direction of the mbuf (to-host or from-host).
 * @param mbuf    The mbuf to enqueue.
 */
void hydra_service_enqueue(struct hydra_service *service,
			   struct hydra_q_pair *q_pair, enum hydra_q_dir dir,
			   struct hydra_mbuf *mbuf)
{
	struct hydra_hif *hif;
	struct hydra_q   *q;
	os_int_status_t  istate;

	if (!(service && service->hif && q_pair && mbuf))
		return;

	hif = service->hif;

	os_spinlock_lock_intsave(&hif->lock, &istate);

	switch (q_pair->ptap_state) {
	case HYDRA_PTAP_Q_CONTROLLED:
		/*
		 * If this queue pair is CONTROLLED the mbuf needs to be
		 * enqueued on the to-ptap or from-ptap queues instead.
		 */
		if (dir == HYDRA_Q_FROM_HOST)
			q = q_pair->to_ptap;
		else
			q = q_pair->from_ptap;
		break;
	case HYDRA_PTAP_Q_SNIFFED:
		/*
		 * If this queue pair is SNIFFED, from-host mbufs need to be
		 * sniffed before they are enqueued.
		 */
		if (dir == HYDRA_Q_FROM_HOST) {
			q = q_pair->from_host;
			hydra_ptap_copy_and_send(q_pair->ptap, q, mbuf);
		} else
			q = q_pair->to_host;
		break;
	default:
		if (dir == HYDRA_Q_FROM_HOST)
			q = q_pair->from_host;
		else
			q = q_pair->to_host;
		break;
	}
	__hydra_q_enqueue(q, mbuf);

	os_spinlock_unlock_intrestore(&q_pair->to_host->hif->lock, &istate);
}

/**
 * Inform all service drivers of a hif about watchdog reset event
 *
 * @param hif struct hydra_hif*
 * @return void
 */
void hydra_service_watchdog_reset_notification(struct hydra_hif *hif)
{
	OS_UNUSED_PARAMETER(hif);
	hydra_service_for_each(hydra_service_drivers_notify_event, NULL);
}


/**
 * Set fw subdir name for service.
 *
 * @param service struct hydra_service*
 * @param char name*
 * @return void
 */
void hydra_service_set_fw_subdir(struct hydra_service *service, char *name)
{
	char *fw_subdir;

	if (service->fw_subdir != NULL)
		os_free(service->fw_subdir);

	fw_subdir = os_alloc(strlen(name) + 1);
	if (fw_subdir == NULL) {
		os_trace_err("hydra: %s alloc fail", __func__);
		return;
	}
	strncpy(fw_subdir, name, strlen(name));
	fw_subdir[strlen(name)] = '\0';

	service->fw_subdir = fw_subdir;
}

/**
 * Get fw subdir name for service.
 *
 * @param service struct hydra_service*
 * @return char *
 */
char *hydra_service_get_fw_subdir(struct hydra_service *service)
{
	char *name = NULL;

	if (service->curator != NULL)
		name = service->curator->fw_subdir;

	return name;
}
