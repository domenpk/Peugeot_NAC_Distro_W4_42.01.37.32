/*
 * Hydra driver -- host interfaces (HIFs).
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
#ifndef HYDRA_HIF_H
#define HYDRA_HIF_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/queue_pair.h>
#include <hydra/complete.h>

/**
 * @defgroup hif Host Interfaces (HIFs)
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_service;
struct hydra_chip;
struct secondary_hif;
/**
 * Types of host interfaces.
 *
 * The types are the same as the host interface type reported by the
 * curator for newly started services.
 */
enum hydra_hif_type {
	HYDRA_HIF_TYPE_SDIO      = 0x0001,
	HYDRA_HIF_TYPE_UART      = 0x0002,
	HYDRA_HIF_TYPE_USB       = 0x0003,
	HYDRA_HIF_TYPE_I2C       = 0x0004,
	HYDRA_HIF_TYPE_PCIE      = 0x0005,
	HYDRA_HIF_TYPE_TRB       = 0x0006,
	HYDRA_HIF_TYPE_LOOPBACK  = 0xffff
};

/**
 * A host interface.
 *
 * Host interface drivers create a HIF (with hydra_hif_create()) for
 * each chip connected via that host interface.  They fill in the
 * setup, shutdown, map_q and unmap_q callbacks and then add the HIF
 * to the chip driver (with hydra_hif_add()).
 *
 * When a chip is removed the HIF driver removes the HIF (with
 * hydra_hif_del()) and then dereferences the HIF (with
 * hydra_hif_unref()).
 *
 * If the physical host interface consists of multiple independent
 * device (e.g., SDIO function or USB devices) then there needs to be
 * a HIF driver that aggregates the individual devices.  In the HIF
 * drivers that have such sub-drivers the setup, shutdown, map_q and
 * unmap_q calls should be forwarded to the relevant sub-driver.
 *
 * Calls to the setup, shutdown, map_q, and unmap_q callbacks are
 * serialized by the chip driver using hif->mutex.
 *
 * HIFs are reference counted.
 */
struct hydra_hif {
	struct os_list_node node;
	os_refcount_t       refs;
	os_mutex_t          mutex;
	os_spinlock_t       lock;

	/**
	 * Type of this host interface.
	 */
	enum hydra_hif_type type;

	/**
	 * Pointer to chip struct.
	 */
	struct hydra_chip   *chip;

	/**
	 * Host interface dentifier (HIFID).
	 *
	 * This is a dynamically assigned ID that uniquely identifies this
	 * host interface.
	 */
	uint16_t id;

	/**
	 * Setup the host interface for a service.
	 *
	 * The implementation in the HIF driver shall setup the host
	 * interface for use by the specified service.  The details for
	 * this process are highly dependent on the host interface.
	 *
	 * @param hif          The host interface.
	 * @param service      The service that will use this host interface.
	 * @param hif_info     Host interface specific data supplied by the
	 *                     curator (via the chip manager).
	 * @param hif_info_len Length of \e hif_info.
	 *
	 * @return 0 on success; -ve error code on failure.
	 */
	int (*setup)(struct hydra_hif *hif, struct hydra_service *service,
		     const uint8_t *hif_info, size_t hif_info_len);

	/**
	 * Shutdown the host interface.
	 *
	 * @param hif     The host interface.
	 * @param service The service that will no longer be using this
	 *                host interface.
	 */
	void (*shutdown)(struct hydra_hif *hif, struct hydra_service *service);

	/**
	 * Map a queue to a host interface.
	 *
	 * The implementation in the HIF driver shall initialize any
	 * internal state to allow the service set start sending on
	 * receiving data on the queue.  It must fill in the q->enqueue
	 * callback.
	 *
	 * @param hif The host interface.
	 * @param q   The queue.
	 *
	 * @return 0 on success; -ve error code on failure.
	 */
	int (*map_q)(struct hydra_hif *hif, struct hydra_q *q);

	/**
	 * Unmap a queue from a host interface.
	 *
	 * This will be called after any mbufs enqueued onto the queue
	 * have been cancelled but not necessarily flushed.  i.e., The HIF
	 * driver needs to handle unmap_q being called while there are
	 * still in-progress mbuf are are scheduled to be cancelled.  This
	 * may require the HIF driver to wait for cancellation process to
	 * finish.
	 *
	 * @param hif The host interface.
	 * @param q   The queue.
	 */
	void (*unmap_q)(struct hydra_hif *hif, struct hydra_q *q);

	/**
	 * Create a child device for a service.
	 *
	 * This will be called when a service is made available (i.e., it
	 * can be bound to a service driver) and should be set to
	 * #hydra_hif_create_child.
	 *
	 * Child creation is done by calling into the HIF driver because
	 * on Windows, the chip driver cannot call any of the WDF
	 * functions needed to create the child device.
	 *
	 * @param hif     The host iterface.
	 * @param service The service.
	 * @is_hif_device if device to be created is hif or service
	 */
	int (*create_child)(struct hydra_hif *hif, struct hydra_service *service, bool is_hif_device);

	/**
	 * Destroy a service's child device.
	 *
	 * This will be called when a service is made available (i.e., it
	 * can be bound to a service driver) and must be set to
	 * #hydra_hif_destroy_child.
	 *
	 * @param hif     The host iterface.
	 * @param service The service.
	 * @is_hif_device if device to be created is hif or service
	 */
	void (*destroy_child)(struct hydra_hif *hif, struct hydra_service *service, bool is_hif_device);

	/**
	 * Allow deep sleep on this HIF
	 *
	 * @param hif     The HIF structure.
	 */
	void (*sleep_allow)(struct hydra_hif *hif);

	/**
	 * Prevent deep sleep on this HIF
	 *
	 * @param hif     The HIF structure.
	 */
	void (*sleep_forbid)(struct hydra_hif *hif);

	/**
	 * To check if the chip is in resetting state.
	 */
	bool (*get_card_state)(struct hydra_hif *hif);

	/**
	 * Pointer for use by the HIF driver.
	 *
	 * The HIF driver can use this to retrieve a HIF-driver specific
	 * data structure in the setup, map_q etc. callbacks.
	 */
	void                  *drv_data;
	void                  *os_device; /** OS device pointer for this HIF. */
	/**
	 * Destroy secondary hif device interface.
	 *
	 */
	void                  (*destroy_sec_hif_device)(struct secondary_hif *sec_hif);

	struct hydra_complete complete;

	struct hydra_service  *curator;
	bool                  reset;    /* The HIF was used to reset the chip */
};

/**
 * Create a child device for a service.
 *
 * This function must be provided by the platform as all HIF drivers
 * needs to set the create_child field of the hydra_hif structure to
 * this function.
 *
 * It should create the OS device as a child of the HIF's OS device
 * and add it to the OS's device manager.  The OS's device manager
 * will then ensure a suitable service driver is loaded and started.
 *
 * service->os_device may be used to store a pointer to the OS device.
 *
 * If the platform does not have a device tree or a driver manager a
 * generic implementation is provided.
 *
 * @note This function is called with #hydra_services_mutex locked.
 *
 * @param hif     The host interface
 * @param service The service needing an OS device.
 *
 * @return 0 if a child device was successfully created and added; -ve
 * error code otherwise.
 */
int hydra_hif_create_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif);

/**
 * Destroy a service's child device.
 *
 * This function must be provided by the platform as all HIF drivers
 * needs to set the destroy_child field of the hydra_hif structure to
 * this function.
 *
 * It should destroy the OS device previously created with
 * hydra_hif_create_child().  If the OS device is used by a service
 * driver, the driver must be stopped and unloaded.
 *
 * If the platform does not have a device tree or a driver manager a
 * generic implementation is provided.
 *
 * @note This function is called with #hydra_services_mutex locked.
 *
 * @param hif     The host interface
 * @param service A service with a child device.
 */
void hydra_hif_destroy_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif);

void hydra_hif_module_init(void);
void hydra_hif_module_cleanup(void);

struct hydra_hif *hydra_hif_create(enum hydra_hif_type type);
void hydra_hif_ref(struct hydra_hif *hif);
void hydra_hif_unref(struct hydra_hif *hif);
uint16_t hydra_hif_get_newid(struct hydra_hif *hif);
int hydra_hif_add(struct hydra_hif *hif);
void hydra_hif_del(struct hydra_hif *hif);
int hydra_hif_add_secondary(struct hydra_hif *hif, struct hydra_chip *chip);
void hydra_hif_del_secondary(struct hydra_hif *hif);

int hydra_hif_add_debug(struct hydra_hif *hif);
void hydra_hif_del_debug(struct hydra_hif *hif);

struct hydra_mbuf *hydra_hif_dequeue(struct hydra_hif *hif, struct hydra_q *q);
void hydra_hif_complete(struct hydra_hif *hif, struct hydra_mbuf *mbuf,
			enum hydra_mbuf_status status);

int hydra_hif_setup(struct hydra_hif *hif, struct hydra_service *service,
		    const uint8_t *hif_info, size_t hif_info_len);
void hydra_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service);
int hydra_hif_map_q_pair(struct hydra_hif *hif, struct hydra_q_pair *q_pair);
void hydra_hif_unmap_q_pair(struct hydra_hif *hif, struct hydra_q_pair *q_pair);

void hydra_hif_for_each(os_list_func_t func, void *arg);
void hydra_hif_watchdog_reset_event_notification(struct hydra_hif *hif);
struct hydra_hif *hydra_hif_get_by_id(uint16_t id);
void hydra_hif_sleep_forbid(struct hydra_hif *hif);
void hydra_hif_sleep_allow(struct hydra_hif *hif);
int hydra_hif_get_state(struct hydra_hif *hif);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_HIF_H */
