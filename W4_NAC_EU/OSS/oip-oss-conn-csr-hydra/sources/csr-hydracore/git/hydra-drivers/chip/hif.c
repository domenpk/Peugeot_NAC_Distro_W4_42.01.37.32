/*
 * Hydra Drivers -- host interfaces (HIFs).
 *
 * Copyright (c) 2010-2015 The Linux Foundation. All rights reserved.
 *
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
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/hostmsg.h>
#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/secondary_hif.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "hif.tmh"
#endif


os_mutex_t                         hifs_mutex;
struct os_list                     hifs;


/**
 * Initialize the HIF sub-module.
 */
void hydra_hif_module_init(void)
{
	os_list_init(&hifs);
	os_mutex_init(&hifs_mutex);
}

/**
 * Clean-up the HIF sub-module.
 */
void hydra_hif_module_cleanup(void)
{
	os_mutex_destroy(&hifs_mutex);
}

static bool match_id(struct os_list_node *node, void *arg)
{
	struct hydra_hif *hif = (struct hydra_hif *)node;
	uint16_t         id = *(uint16_t *)arg;

	return hif->id == id;
}

/**
 * Find of the HIF with a specified ID.
 *
 * @note hifs_mutex must be held.
 *
 * @param id The ID.
 *
 * @return The pointer to the matching HIF; or NULL if no HIF matches.
 */
static struct hydra_hif *hydra_hif_find_by_id(uint16_t id)
{
	struct os_list_node *node;

	node = os_list_find(&hifs, match_id, &id);
	if (node)
		return (struct hydra_hif *)node;
	return NULL;
}

static void hydra_hif_free(void *arg)
{
	struct hydra_hif *hif = arg;

	os_spinlock_destroy(&hif->lock);
	os_mutex_destroy(&hif->mutex);
	os_refcount_destroy(&hif->refs);
	os_free(hif);
}

/**
 * Create a host interface.
 *
 * This allocates and iniatializes a new host interface for a given
 * class.
 *
 * The queue has an initial reference count of 1 and should be
 * dereferenced (by calling hydra_hif_unref()) when no longer
 * required.
 *
 * @param type The type of the host interface.
 *
 * @return A pointer to the new HIF; or NULL if insufficient memory
 * was available.
 */
struct hydra_hif *hydra_hif_create(enum hydra_hif_type type)
{
	struct hydra_hif *hif;

	hif = os_alloc(sizeof(*hif));
	if (hif == NULL)
		return NULL;

	os_refcount_init(&hif->refs, hydra_hif_free, hif);
	os_mutex_init(&hif->mutex);
	os_spinlock_init(&hif->lock);

	hif->type = type;

	return hif;
}

void hydra_hif_ref(struct hydra_hif *hif)
{
	os_refcount_get(&hif->refs);
}

void hydra_hif_unref(struct hydra_hif *hif)
{
	if (hif)
		os_refcount_put(&hif->refs);
}

uint16_t hydra_hif_get_newid(struct hydra_hif *hif)
{
	uint16_t id = 0;
	OS_UNUSED_PARAMETER(hif);

	for (;; ) {
		if (!hydra_hif_find_by_id(id))
			return id;
		id++;
	}
}

/**
 * Add a new secondary interface host interface.
 *
 * @param hif The host interface.
 * @param curator pointer to curator of this chip.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_hif_add_secondary(struct hydra_hif *hif, struct hydra_chip *chip)
{
	int                  ret = 0;
	struct secondary_hif *sec_hif = NULL;

	os_mutex_lock(&hifs_mutex);
	hif->id = hydra_hif_get_newid(hif);
	os_list_add_tail(&hifs, &hif->node);
	os_mutex_unlock(&hifs_mutex);
	hif->curator = chip->curator;
	hif->chip = chip;
	if (hif->type != HYDRA_HIF_TYPE_LOOPBACK) {
		ret = hydra_complete_start(&hif->complete, hif);
		if (ret < 0) {
			os_trace_err("\nhydra_complete_start failed");
			goto err;
		}
	}
	sec_hif = check_if_hif_exists(chip, hif->type);
	if (sec_hif != NULL)
		sec_hif->hif = hif;
	else {
		os_trace_err("\nhydra_complete_start failed");
		goto err;
	}
	return 0;
err:
	hydra_hif_del(hif);
	return -1;
}

/**
 * Add a new primary host interface.
 *
 * @param hif The host interface.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_hif_add(struct hydra_hif *hif)
{
	int               ret;
	struct hydra_chip *chip;

	os_mutex_lock(&hifs_mutex);
	hif->id = hydra_hif_get_newid(hif);
	os_list_add_tail(&hifs, &hif->node);
	os_mutex_unlock(&hifs_mutex);
	ret = hydra_complete_start(&hif->complete, hif);
	if (ret < 0)
		goto err;
	chip = hydra_chip_create();
	if (chip == NULL)
		goto err;
	hif->chip = chip;
	chip->primary_hif = hif;
	chip->curator = hydra_service_create(NULL, HYDRA_SERVICE_CLASS_CURATOR);
	if (chip->curator == NULL) {
		ret = -ENOMEM;
		goto err;
	}
	hif->curator = chip->curator;

	/* Curators are always started. */
	chip->curator->auto_started = true;
	/*This needs to be done for only curator.*/
	chip->curator->chip = chip;

	ret = hydra_service_add(chip->curator);
	if (ret < 0)
		goto err;

	os_mutex_lock(&chip->curator->mutex);

	ret = hydra_hif_setup(hif, chip->curator, NULL, 0);
	if (ret < 0) {
		os_mutex_unlock(&chip->curator->mutex);
		goto err;
	}
	chip->curator->state = CHIP_DRIVER_SERVICE_MAPPED;
	chip->curator->hif = hif;

	os_mutex_unlock(&chip->curator->mutex);

	hydra_service_manager_start(chip->curator);
	chip->service_manager = chip->curator->service_manager;

	return 0;

err:
	hydra_hif_del(hif);
	return ret;
}

/**
 * Remove secondary host interface.
 *
 * This removes a secondary host interface from the chip driver. *
 *
 * @param hif The host interface.
 */
void hydra_hif_del_secondary(struct hydra_hif *hif)
{
	struct hydra_chip *chip = hif->chip;

	if (hif == chip->primary_hif) {
		os_trace_err("hydra_hif_del_secondary tried to delete primary");
		return;
	}

	hydra_complete_stop(&hif->complete);
	os_mutex_lock(&hifs_mutex);
	os_list_del(&hif->node);
	os_mutex_unlock(&hifs_mutex);
}

/**
 * Remove a host interface.
 *
 * This removes a host interface from the chip driver.  Before this
 * function returns, any services for this host interface will be
 * unmapped and the host interface will be shutdown.
 *
 * This function does nothing if the hif was not successfully added
 * with hydra_hif_add().
 *
 * @param hif The host interface.
 */
void hydra_hif_del(struct hydra_hif *hif)
{
	if (hif == NULL || !hif->node.next || !hif->node.prev)
		return;
	hydra_service_for_each(hydra_service_del_and_unref_if_hif_or_curator_matches, hif);
	hydra_service_manager_stop(hif->chip->curator);

	hydra_service_del(hif->chip->curator);
	hydra_service_unref(hif->chip->curator);
	/*check if primary HIF is getting deleted*/
	if (hif->chip->primary_hif == hif)
		hydra_delete_secondary_hif(hif->chip);
	hydra_complete_stop(&hif->complete);
	hydra_chip_free(hif->chip);
	hif->chip = NULL;

	os_mutex_lock(&hifs_mutex);
	os_list_del(&hif->node);
	os_mutex_unlock(&hifs_mutex);
}

/**
 * Dequeue an mbuf from a queue.
 *
 * @param hif The host interface.
 * @param q   The queue to remove the mbuf from.
 *
 * @return The mbuf form the head of the queue; or NULL if the queue
 * was empty.
 */
struct hydra_mbuf *hydra_hif_dequeue(struct hydra_hif *hif, struct hydra_q *q)
{
	OS_UNUSED_PARAMETER(hif);
	return hydra_q_dequeue(q);
}

/**
 * Complete an mbuf.
 *
 * HIF drivers should call this when an mbuf has been completed.  The
 * mbuf will be placed onto the complete queue which will then call
 * the mbuf's complete callback.
 *
 * @note hif->lock must be held.
 *
 * @param hif    The host interface.
 * @param mbuf   The completed mbuf.
 * @param status The status to set the mbuf to.
 */
void hydra_hif_complete(struct hydra_hif *hif, struct hydra_mbuf *mbuf,
			enum hydra_mbuf_status status)
{
	mbuf->status = status;
	hydra_complete_enqueue(&hif->complete, mbuf);
}

/**
 * Setup a host interface for use by a service.
 *
 * @param hif          The host interface.
 * @param service      The service that will use this host interface
 * @param hif_info     Data supplied by the curator that is required to
 *                     configure the host interface for this service.
 * @param hif_info_len Length of \e hif_info.
 */
int hydra_hif_setup(struct hydra_hif *hif, struct hydra_service *service,
		    const uint8_t *hif_info, size_t hif_info_len)
{
	int ret = -EINVAL;

	os_mutex_lock(&hif->mutex);

	if (hif->setup)
		ret = hif->setup(hif, service, hif_info, hif_info_len);
	if (ret < 0)
		goto out;

	service->setup = true;

out:
	os_mutex_unlock(&hif->mutex);
	return ret;
}

/**
 * Shutdown a host interface when no longer required by a service.
 *
 * @param hif     The host interface.
 * @param service The service that no longer uses this host interface.
 */
void hydra_hif_shutdown(struct hydra_hif *hif, struct hydra_service *service)
{
	if (NULL != hif)
	{
	os_mutex_lock(&hif->mutex);

	if ((service->setup) &&  (NULL != service->hif)) {
		if (hif->shutdown ) 
			hif->shutdown(hif, service);
		service->setup = false;
	}

	os_mutex_unlock(&hif->mutex);
	}
}

/**
 * Map a queue to a host interface.
 *
 * @param hif The host interface.
 * @param q   The queue.
 *
 * @see hydra_hif_map_q_pair
 */
static int hydra_hif_map_q(struct hydra_hif *hif, struct hydra_q *q)
{
	int ret = -EINVAL;

	os_mutex_lock(&hif->mutex);

	if (hif->map_q)
		ret = hif->map_q(hif, q);
	if (ret < 0) {
		os_trace_err("queue %d/%04x could not be mapped", q->service->sid, q->conid);
		goto out;
	}

out:
	os_mutex_unlock(&hif->mutex);
	return ret;
}

/**
 * Unmap a mapped queue from a host interface.
 *
 * @param hif The host interface.
 * @param q   The queue.
 *
 * @see hydra_hif_unmap_q_pair
 */
static void hydra_hif_unmap_q(struct hydra_hif *hif, struct hydra_q *q)
{
	os_mutex_lock(&hif->mutex);
	if (hif->unmap_q)
		hif->unmap_q(hif, q);
	os_mutex_unlock(&hif->mutex);
}

/**
 * Map a queue pair to a host interface.
 *
 * This sets up the host interface to send and receive data packets
 * for this queue pair.  A queue pair must be mapped before mbufs can
 * be placed onto the from-host or to-host queues.
 *
 * @param hif    The host interface.
 * @param q_pair The queue pair to map.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_hif_map_q_pair(struct hydra_hif *hif, struct hydra_q_pair *q_pair)
{
	int ret;

	ret = hydra_hif_map_q(hif, q_pair->to_host);
	if (ret < 0)
		goto out;

	ret = hydra_hif_map_q(hif, q_pair->from_host);
	if (ret < 0) {
		hydra_hif_unmap_q(hif, q_pair->to_host);
		goto out;
	}

	os_list_add_tail(&q_pair->service->q_pairs, &q_pair->node);
	q_pair->mapped = true;
out:
	return ret;
}

/**
 * Unmap a queue from a host interface.
 *
 * This stops the host interface sending or receiving data packets for
 * this queue pair.  No further mbufs may be placed onto the to-host
 * or from-host queues.
 *
 * This function does nothing if the queue pair is not mapped.
 *
 * @param hif    The host interface.
 * @param q_pair The queue pair to unmap.
 */
void hydra_hif_unmap_q_pair(struct hydra_hif *hif, struct hydra_q_pair *q_pair)
{
	if (!q_pair->mapped)
		return;

	q_pair->mapped = false;
	os_list_del(&q_pair->node);

	hydra_hif_unmap_q(hif, q_pair->from_host);
	hydra_hif_unmap_q(hif, q_pair->to_host);
}

/**
 * For each HIF, call a function.
 *
 * @param func The function to call.
 * @param arg  The argument to pass to \e func.
 */
void hydra_hif_for_each(os_list_func_t func, void *arg)
{
	os_mutex_lock(&hifs_mutex);
	os_list_for_each(&hifs, func, arg);
	os_mutex_unlock(&hifs_mutex);
}

/**
 * Get the host interface with a given ID.
 *
 * The reference count for the HIF is increased.
 *
 * @param id The ID of the host interface to find.
 */
struct hydra_hif *hydra_hif_get_by_id(uint16_t id)
{
	struct hydra_hif *hif;

	os_mutex_lock(&hifs_mutex);

	hif = hydra_hif_find_by_id(id);
	if (hif)
		hydra_hif_ref(hif);

	os_mutex_unlock(&hifs_mutex);

	return hif;
}

/**
 * Pass the watchdog reset event to service drivers
 *
 * @param hif struct hydra_hif*.
 */
void hydra_hif_watchdog_reset_event_notification(struct hydra_hif *hif)
{
	hydra_service_watchdog_reset_notification(hif);
}

/**
 * Prevent the HIF from returning to deep sleep
 * the next time it wakes up.
 *
 * @param hif struct hydra_hif*.
 */
void hydra_hif_sleep_forbid(struct hydra_hif *hif)
{
	if (hif && hif->sleep_forbid)
		hif->sleep_forbid(hif);
}

/**
 * Allow the HIF to return to deep sleep
 *
 * @param hif struct hydra_hif*.
 */
void hydra_hif_sleep_allow(struct hydra_hif *hif)
{
	if (hif && hif->sleep_allow)
		hif->sleep_allow(hif);
}

/**
 * Return the status of the HIF.
 *
 * @param hif struct hydra_hif*.
 */
int hydra_hif_get_state(struct hydra_hif *hif)
{
	if (hif && hif->get_card_state)
		return hif->get_card_state(hif);
	else
		return 0;
}
