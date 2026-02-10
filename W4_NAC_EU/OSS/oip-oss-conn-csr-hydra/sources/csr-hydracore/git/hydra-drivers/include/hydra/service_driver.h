/*
 * Hydra driver -- service driver API.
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
#ifndef HYDRA_SERVICE_DRIVER_H
#define HYDRA_SERVICE_DRIVER_H

#include <oska/types.h>
#include <oska/list.h>

#include <hydra/types.h>
#include <hydra/mbuf.h>

#if defined(linux) && defined(__KERNEL__)
#include <linux/module.h>
#endif

/**
 * @defgroup service_driver Service Driver
 *
 * Service drivers are the device drivers for the services presented
 * by the Hydra chip.  Each service driver is for a particular type
 * (class) of service.
 *
 * The service driver allocates (usually statically) a service_driver
 * and fills in the driver callbacks before registering the driver
 * with the operating system's driver/device manager by calling
 * hydra_service_driver_register().
 *
 * When a service becomes AVAILABLE, a device object is created by the
 * chip driver and this is added to the operating system's device
 * manager.  The device manager calls the platform-dependent code in
 * the service driver which then calls the registered driver's entry
 * callback.
 *
 * Similarly, when a service becomes UNAVAILABLE, the service's device
 * object is removed from the device manager and the service driver's
 * exit callback is called.
 *
 * The service driver is also notified of system suspend and resume
 * events by the operating system's device manager.
 *
 * The service driver should not deference or access any of the fields
 * of the service.
 *
 * Service drivers can enable and disable services with
 * hydra_service_enable() or hydra_service_disable().
 *
 * Service drivers create one or more queue pairs (bi-direction pipes
 * between the service driver and the device) using
 * hydra_service_create_q_pair()).  The CONIDs for the queue pairs
 * depends on the class of the service.  The service driver should not
 * dereference or access any of the fields of the queue pair.
 *
 * Packets are transferred in an mbuf (struct hydra_mbuf) and are sent
 * by enqueuing the mbuf on a queue pair's from-host queue by calling
 * hydra_service_enqueue().  The mbuf's complete callback is called
 * when the packet has been sent.
 *
 * Packets are received by enqueuing mbufs onto the queue pair's
 * to-host queue.  When the packet is received the mbuf's complete
 * callback is called.  The size of the to-host mbufs should be large
 * enough for the largest packet that may be received (received
 * packets that don't fit are truncated).  The number of to-host mbufs
 * depends on the data rate and now quickly the service driver can
 * requeue a completed to-host mbuf.
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_service;
struct hydra_q_pair;

#define HYDRA_SERVICE_FAILED	1

enum hydra_service_event_type {
	HYDRA_SERVICE_EVENT_CRASH = 0x0000,
	HYDRA_SERVICE_EVENT_WATCHDOG_RESET = 0x0001,
	HYDRA_SERVICE_EVENT_CRASHED_WAITING_IND = 0x0002,
	HYDRA_SERVICE_EVENT_SUBSYS_RECOVERED_IND = 0x0003,
	HYDRA_SERVICE_EVENT_SUSPEND = 0x0004,
	HYDRA_SERVICE_EVENT_RESUME = 0x0005,
	HYDRA_SERVICE_EVENT_SERVICE_RESET = 0x0006
};

struct hydra_service_notifier {
	struct hydra_service_manager  *service_manager;
	uint16_t                      subsys_id;
	enum hydra_service_event_type event_id;
};

/**
 * A service driver.
 */
struct hydra_service_driver {
	/**
	 * Name of the driver.
	 *
	 * This is a short name for the driver.  It should contain only
	 * letters, numbers, underscores and hyphens.
	 */
	const char *name;

	/**
	 * Start the service driver for a particular service.
	 *
	 * This is the principle entry point of the service driver and is
	 * called when a service suitable for the driver becomes
	 * AVAILABLE.
	 *
	 * The service driver may enable the service immediately or wait
	 * for a request from the protocol stack (etc.) before enabling
	 * it.
	 *
	 * @param service The service that is now AVAILABLE.
	 */
	void (*entry)(struct hydra_service *service);

	/**
	 * Stop an instance of the service driver.
	 *
	 * The service driver must ensure that all queue pairs have been
	 * destroyed and the service is disabled with
	 * hydra_service_disable() before returning.
	 *
	 * @param service The service that is no longer AVAILABLE.
	 */
	void (*exit)(struct hydra_service *service);

	/**
	 * The service is being suspended.
	 *
	 * If the service driver does not require the service to be
	 * running during system suspend then it should destroy all queue
	 * pairs and disable the service with hydra_service_disable() (as
	 * if the service was being removed).
	 *
	 * If the service should remain running the service driver should
	 * do any configuration of the service required before returning
	 * (e.g., configure it to wake-up the host when some event
	 * occurs).
	 *
	 * @note Userspace service drivers will not be notified of system
	 * suspend events.
	 *
	 * @param service The service that is being suspended.
	 */
	void (*suspend)(struct hydra_service *service);

	/**
	 * The service is being resumed.
	 *
	 * If the service was disabled during suspend it may now be
	 * enabled with hydra_service_enable().
	 *
	 * If the service is still enabled the service driver should
	 * return the service to a fully operation state.  If power was
	 * lost during system system the service driver's reset callback
	 * may be called prior to the resume callback.
	 *
	 * @note Userspace service drivers will not be notified of system
	 * resume events.
	 *
	 * @param service The service that is being resumed.
	 */
	void (*resume)(struct hydra_service *service);
	/**
	 * Any event that needs to be propogated to service.
	 *
	 * If there is any event that chip driver wants to
	 * inform service driver about, then this function
	 * will be called. Service driver is expected to respond to
	 * this event.
	 *
	 * @param service The service that is being resumed.
	 * @param event  The type of event.
	 */

	void     (*event) (struct hydra_service *service, enum hydra_service_event_type event);

	/**
	 * The service class (type) this driver is for.
	 */
	uint16_t class;

	/**
	 * Pointer to some additional driver-specific data.
	 */
	void     *driver_data;

	/**
	 * @internal
	 *
	 * A pointer to a private data structure for use by the platform's
	 * implementation of hydra_service_driver_register() and
	 * hydra_service_driver_unregister().
	 */
	void *priv;
};

#if !defined(linux) || !defined(__KERNEL__)

/**
 * Register a service driver.
 *
 * This adds a service driver for a particular class of service.  The
 * driver's entry callback may be called from within this function if
 * there is already a matching service.
 *
 * @param driver The driver being registered.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_service_driver_register(struct hydra_service_driver *driver);

#else

int __must_check __hydra_service_driver_register(struct hydra_service_driver *driver,
						 struct module               *module,
						 const char                  *mod_name);

static inline int __must_check hydra_service_driver_register(struct hydra_service_driver *driver)
{
	return __hydra_service_driver_register(driver, THIS_MODULE, KBUILD_MODNAME);
}

#endif

/**
 * Unregister a service driver.
 *
 * This removes a previously registered service driver from the
 * system.  If the driver has been bound to one or more services, the
 * driver's exit callback will be called (for each bound service)
 * before this call returns.
 *
 * @param driver The driver being unregistered.
 *
 * @return 0 on success; -ve error code otherwise.
 */
void hydra_service_driver_unregister(struct hydra_service_driver *driver);

void hydra_service_set_driver_data(struct hydra_service *service, void *driver_data);
void *hydra_service_get_driver_data(struct hydra_service *service);
uint16_t hydra_service_get_sid(struct hydra_service *service);

int hydra_service_create_q_pair(struct hydra_service *service, uint16_t conid,
				struct hydra_q_pair **q_pair);
void hydra_service_destroy_q_pair(struct hydra_service *service, struct hydra_q_pair *q_pair);
void hydra_service_enqueue(struct hydra_service *service,
			   struct hydra_q_pair *q_pair, enum hydra_q_dir dir,
			   struct hydra_mbuf *mbuf);

void hydra_service_failed(struct hydra_service *service);
int hydra_service_enable(struct hydra_service *service);
int hydra_service_enable_nomap(struct hydra_service *service);
int hydra_service_disable(struct hydra_service *service);
void hydra_service_notify_event(struct hydra_service *service, enum hydra_service_event_type event);
char *hydra_service_get_fw_subdir(struct hydra_service *service);
void hydra_service_clear_crash_status(struct hydra_service *service);
int hydra_wifi_read_cached_mib_from_eeprom(char* a, uint16_t *b, uint16_t *c);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRADRIVER_H */
