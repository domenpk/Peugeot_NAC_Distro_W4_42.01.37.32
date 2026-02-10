/*
 * Hydra drivers -- SDIO HIF driver (card management).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#include <oska/mutex.h>

#include <hydra/sdio.h>
#include <hydra/service.h>
#include <hydra/sdio_hsp.h>
#include <hydra/chip_driver.h>

#include <oska/trace.h>

#include "card_event_log.h"

#ifdef OS_TRACE_INCLUDE_TMH
#include "card.tmh"
#endif

static os_mutex_t     cards_mutex;
static struct os_list cards;

static bool match_by_parent(struct os_list_node *node, void *arg)
{
	struct hydra_sdio_func *func = arg;
	struct hydra_sdio_card *card = (struct hydra_sdio_card *)node;

	return card->parent == func->function->cardHandle;
}

static int hydra_sdio_card_setup(struct hydra_hif *hif, struct hydra_service *service,
				 const uint8_t *hif_info, size_t hif_info_len)
{
	struct hydra_sdio_card *card = hif->drv_data;
	uint8_t                f;
	struct hydra_sdio_func *func = NULL;
	int                    ret;

	if (hif_info == NULL) {
		/* Find the curator function. */
		for (f = 1; f < HYDRA_SDIO_NUM_FUNCTIONS; f++)
			if (card->func[f] && card->func[f]->is_curator)
				break;
	} else {
		if (hif_info_len < 1)
			return -EINVAL;
		f = hif_info[0];
		if (f == 0 || f >= HYDRA_SDIO_NUM_FUNCTIONS)
			return -EINVAL;
	}

	card_event_log(CARD_EVENT_SETUP, f, 1);

	if (f < HYDRA_SDIO_NUM_FUNCTIONS)
		func = card->func[f];
	if (func == NULL) {
		/* Ideally, should wait for this function to appear. */
		os_trace_err("sdio: F%d: setup failed (function not present)", f);
		return -EINVAL;
	}

	ret = func->setup(func, service, hif_info, hif_info_len);
	if (ret < 0)
		return ret;

	/* Set a reference to this func object, because if the HIF driver is in
	 * a different kernel module, hif_data may persist after that module
	 * has been unloaded.
	 */
	hydra_sdio_func_ref(func);

	service->hif_data = func;

	return 0;
}

static void hydra_sdio_card_shutdown(struct hydra_hif *hif, struct hydra_service *service)
{
	struct hydra_sdio_func *func = service->hif_data;

	OS_UNUSED_PARAMETER(hif);

	card_event_log(CARD_EVENT_SETUP, (func ? func->function->sdioId.sdioFunction : -1), 0);

	if (func && func->shutdown) {
		func->shutdown(func, service);
		service->hif_data = NULL;
	}

	/* hif_data no longer points at the func object, so unref it */
	hydra_sdio_func_unref(func);
}

static int hydra_sdio_card_map_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct hydra_sdio_func *func = q->service->hif_data;
	OS_UNUSED_PARAMETER(hif);

	if (func && func->map_q)
		return func->map_q(func, q);
	else
		return -EINVAL;
}

static void hydra_sdio_card_unmap_q(struct hydra_hif *hif, struct hydra_q *q)
{
	struct hydra_sdio_func *func = q->service->hif_data;
	OS_UNUSED_PARAMETER(hif);

	if (func && func->unmap_q)
		func->unmap_q(func, q);
}

static void hydra_sdio_card_free(void *arg)
{
	struct hydra_sdio_card *card = arg;

	hydra_hif_unref(card->hif);

	os_timer_destroy(&card->request_timer);
	os_timer_destroy(&card->wakeup_timer);
	os_mutex_destroy(&card->state_lock);
	os_mutex_destroy(&card->io_lock);
	os_refcount_destroy(&card->refs);

	os_free(card->hsp.control_buf);
	os_event32_destroy(&card->test_resume_event);
	hydra_wake_lock_exit(&card->hsp.wl);
	os_free(card);
}

static bool is_deep_sleep_enabled(void)
{
	int disable = hydra_chip_read_configkey(HYDRA_CHIP_DEEPSLEEP);

	/* Special case for Windows registry */
	if (disable == (int)0xFFFFFFFF)
		disable = 0;

	return disable ? false : true;
}

static unsigned long card_deep_sleep_timeout(void)
{
	unsigned long timeout = (unsigned long)hydra_chip_read_configkey(HYDRA_IDLE_TIMEOUT);

	if (timeout == 0xFFFFFFFF || timeout == 0)
		timeout = HYDRA_SDIO_IDLE_TIMEOUT_MS;

	return timeout;
}

static void hydra_sdio_card_sleep_control(struct hydra_hif *hif, bool allow_sleep)
{
	int f;
	struct hydra_sdio_card *card = hif->drv_data;
	struct hydra_sdio_func *func = NULL;

	/* Find the curator function. */
	for (f = 1; f < HYDRA_SDIO_NUM_FUNCTIONS; f++) {
		if (card->func[f] && card->func[f]->is_curator) {
			func = card->func[f];
			break;
		}
	}
	if (func == NULL) {
		os_trace_err("sdio: Curator func not found");
		return;
	}

	/* Curator function votes to allow/forbid deep sleep */
	if (allow_sleep)
		hydra_sdio_func_idle(func);
	else
		hydra_sdio_func_active(func);
}

static void hydra_sdio_card_sleep_allow(struct hydra_hif *hif)
{
	/* Allow deep sleep */
	hydra_sdio_card_sleep_control(hif, true);
}

static void hydra_sdio_card_sleep_forbid(struct hydra_hif *hif)
{
	/* Prevent deep sleep */
	hydra_sdio_card_sleep_control(hif, false);
}

bool hydra_sdio_get_card_state(struct hydra_hif *hif)
{
	struct hydra_sdio_card *card = hif->drv_data;

	return card->resetting;
}

static struct hydra_sdio_card *hydra_sdio_card_create_and_add(void *parent)
{
	struct hydra_sdio_card *card;

	card = os_alloc(sizeof(*card));
	if (card == NULL)
		goto err;

	os_refcount_init(&card->refs, hydra_sdio_card_free, card);
	os_timer_init(&card->request_timer, hydra_sdio_card_request_timeout, card);
	os_timer_init(&card->wakeup_timer, hydra_sdio_card_wakeup_timeout, card);

	card->hif = hydra_hif_create(HYDRA_HIF_TYPE_SDIO);
	if (card->hif == NULL)
		goto err;

	card->parent = parent;

	os_list_init(&card->io_requests);
	os_event32_init(&card->event);
	os_event32_init(&card->test_resume_event);

	card->hsp.control_buf = os_alloc(sizeof(*card->hsp.control_cmd));
	if (card->hsp.control_buf == NULL) {
		os_trace_err("hsp: no memory for control buffer");
		goto err;
	}
	card->hsp.control_cmd = (struct hydra_sdio_hsp_control_command *)card->hsp.control_buf;

	card->hif->setup         = hydra_sdio_card_setup;
	card->hif->shutdown      = hydra_sdio_card_shutdown;
	card->hif->map_q         = hydra_sdio_card_map_q;
	card->hif->unmap_q       = hydra_sdio_card_unmap_q;
	card->hif->create_child  = hydra_hif_create_child;
	card->hif->destroy_child = hydra_hif_destroy_child;
	card->hif->drv_data      = card;

	card->hif->sleep_forbid = hydra_sdio_card_sleep_forbid;
	card->hif->sleep_allow  = hydra_sdio_card_sleep_allow;
	card->hif->get_card_state = hydra_sdio_get_card_state;

	card->sleep_enabled = is_deep_sleep_enabled();
	card->sleep_timeout = card_deep_sleep_timeout();

	os_trace_info("hsp: card deep sleep signalling is %s (%lu ms)", (card->sleep_enabled ? "enabled" : "disabled"), card->sleep_timeout);


	card->sdio_active = 1; /* Initial controller state is active */
	os_mutex_init(&card->state_lock);
	os_mutex_init(&card->io_lock);
	hydra_wake_lock_init(&card->hsp.wl, "hsp_wl");

	os_list_add_tail(&cards, &card->node);

	return card;

err:
	if (card) {
		hydra_hif_del(card->hif);
		hydra_hif_unref(card->hif);
		os_free(card);
	}
	return NULL;
}

static void hydra_sdio_card_ref(struct hydra_sdio_card *card)
{
	os_refcount_get(&card->refs);
}

static void hydra_sdio_card_unref(struct hydra_sdio_card *card)
{
	if (card)
		os_refcount_put(&card->refs);
}

static struct hydra_sdio_card *hydra_sdio_card_ref_by_parent(struct hydra_sdio_func *func)
{
	struct hydra_sdio_card *card;

	card = (struct hydra_sdio_card *)os_list_find(&cards, match_by_parent, func);
	if (card == NULL)
		card = hydra_sdio_card_create_and_add(func->function->cardHandle);
	else
		hydra_sdio_card_ref(card);

	return card;
}

int hydra_sdio_card_add_func(struct hydra_sdio_func *func)
{
	struct hydra_sdio_card *card;
	int                    ret;

	os_mutex_lock(&cards_mutex);

	card = hydra_sdio_card_ref_by_parent(func);
	if (card == NULL) {
		ret = -ENOMEM;
		goto err;
	}

	func->card = card;

	card->num_funcs++;
	os_mutex_lock(&card->hif->mutex);
	card->func[func->function->sdioId.sdioFunction] = func;
	os_mutex_unlock(&card->hif->mutex);

	if (func->is_curator) {
		card->curator = func;
		card->hif->os_device = func->function->osDevice;
	}

	/* Only add the HIF when the function for the curator is added. */
	if (card->curator && !card->hif_added) {
		ret = hydra_sdio_card_start_io_thread(card);
		if (ret < 0)
			goto err;

		/* Inform chip manager layer if the card was reset */
		card->hif->reset = card->resetting;

		ret = hydra_hif_add(card->hif);
		if (ret < 0) {
			hydra_sdio_card_stop_io_thread(card);
			goto err;
		}

		/* Platform code requires additional information from the driver to log events in the system provided tools, (event viewer, in case of Windows)
		 * We will store PDRIVER_OBJECT of Windows-driver in the chip structure. For linux we will keep watching dmesg, and this field is unused */
		setup_extra_driver_data(card->hif->os_device, &(card->hif->chip->extra_drv_data));
		card->hif_added = true;
	}

	os_mutex_unlock(&cards_mutex);
	return 0;

err:
	os_mutex_unlock(&cards_mutex);
	hydra_sdio_card_del_func(func);
	return ret;
}

void hydra_sdio_card_del_func_on_wd_reset(struct hydra_sdio_func *func)
{
	struct hydra_sdio_card *card = func->card;

	os_mutex_lock(&cards_mutex);

	/*
	 * SDIO functions being removed might have services mapped
	 * to it.  There is no mechanism for the HIF driver to request
	 * that the chip driver unmap such services.  So, when any
	 * function is removed, remove the entire HIF. This is safe but
	 * not ideal.
	 */
	if (card->hif_added && func->is_curator) {
		card->hif_added = false;
		hydra_hif_del(card->hif);
		hydra_sdio_card_stop_io_thread(card);
	}

	os_mutex_unlock(&cards_mutex);
}

void hydra_sdio_card_del_func(struct hydra_sdio_func *func)
{
	struct hydra_sdio_card *card = func->card;

	os_mutex_lock(&cards_mutex);

	/*
	 * SDIO functions being removed might have services mapped
	 * to it.  There is no mechanism for the HIF driver to request
	 * that the chip driver unmap such services.  So, when any
	 * function is removed, remove the entire HIF. This is safe but
	 * not ideal.
	 */
	if (card->hif_added && func->is_curator) {
		card->hif_added = false;
		hydra_hif_del(card->hif);
		hydra_sdio_card_stop_io_thread(card);
	}

	if (func->is_curator)
		card->curator = NULL;

	os_mutex_lock(&card->hif->mutex);
	card->func[func->function->sdioId.sdioFunction] = NULL;
	os_mutex_unlock(&card->hif->mutex);
	card->num_funcs--;

	if (card->num_funcs == 0)
		os_list_del(&card->node);

	os_mutex_unlock(&cards_mutex);

	hydra_sdio_card_unref(card);
}

void hydra_sdio_card_deep_sleep_timeout(struct hydra_sdio_func *func, uint32_t timeout)
{
	struct hydra_sdio_card *card = func->card;

	card->sleep_timeout = timeout;
}

int hydra_sdio_driver_setup(void)
{
	int ret;

	os_mutex_init(&cards_mutex);
	os_list_init(&cards);
	card_event_log_init();
	card_event_log(CARD_EVENT_INIT);

	ret = hydra_sdio_hsp_driver_setup();
	if (ret < 0)
		goto error_hsp;
	ret = hydra_sdio_bta_driver_setup();
	if (ret < 0)
		goto error_bta;

	return ret;

error_bta:
	hydra_sdio_hsp_driver_shutdown();
error_hsp:
	card_event_log_deinit();
	os_mutex_destroy(&cards_mutex);
	return ret;
}

void hydra_sdio_driver_shutdown(void)
{
	hydra_sdio_bta_driver_shutdown();
	hydra_sdio_hsp_driver_shutdown();
	card_event_log_deinit();
	os_mutex_destroy(&cards_mutex);
}
