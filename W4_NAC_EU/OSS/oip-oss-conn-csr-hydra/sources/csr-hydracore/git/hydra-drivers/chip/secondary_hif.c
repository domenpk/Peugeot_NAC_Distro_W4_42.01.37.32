/*
 * Hydra Secondary hif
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
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/version.h>
#include <hydra/chip.h>
#include <hydra/service_manager.h>
#include <hydra/secondary_hif.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "secondary_hif.tmh"
#endif

static os_mutex_t secondary_hif_mutex;

static void secondary_hif_unref(struct secondary_hif *sec_hif)
{
	if (sec_hif)
		os_refcount_put(&sec_hif->refs);
}

static void secondary_hif_free(void *hif)
{
	struct secondary_hif *sec_hif = (struct secondary_hif *)hif;
	struct hydra_hif     *primary_hif;

	if (sec_hif != NULL) {
		primary_hif = sec_hif->chip->primary_hif;
		if (primary_hif->destroy_sec_hif_device != NULL)
			primary_hif->destroy_sec_hif_device(sec_hif);
		sec_hif->hif_device = NULL;
		os_mutex_lock(&secondary_hif_mutex);
		os_refcount_destroy(&sec_hif->refs);
		os_list_del(&sec_hif->node);
		os_free(sec_hif);
		os_mutex_unlock(&secondary_hif_mutex);
	}
	return;
}
void secondary_hif_init(struct hydra_chip *chip)
{
	os_mutex_init(&secondary_hif_mutex);
	os_list_init(&chip->secondary_hif_list);
}

struct secondary_hif *secondary_hif_create(struct hydra_chip *chip)
{
	struct secondary_hif *sec_hif = NULL;

	sec_hif = os_alloc(sizeof(*sec_hif));
	if (sec_hif == NULL)
		return NULL;
	os_mutex_lock(&secondary_hif_mutex);
	sec_hif->chip = chip;
	os_list_add_tail(&chip->secondary_hif_list, &sec_hif->node);
	os_refcount_init(&sec_hif->refs, secondary_hif_free, sec_hif);
	os_mutex_unlock(&secondary_hif_mutex);
	return sec_hif;
}

static bool match_hif_type(struct os_list_node *node, void *arg)
{
	struct secondary_hif *sec_hif = (struct secondary_hif *)node;
	uint16_t             type = *(uint16_t *)arg;

	return type == (uint16_t)sec_hif->type;
}

struct secondary_hif *check_if_hif_exists(struct hydra_chip *chip, enum hydra_hif_type type)
{
	struct os_list_node *node;

	node = os_list_find(&chip->secondary_hif_list, match_hif_type, (void *)&type);
	if (node)
		return (struct secondary_hif *)node;
	return NULL;
}
static bool is_nonplugnplay(enum hydra_hif_type type)
{
	switch (type) {
	case HYDRA_HIF_TYPE_UART:
	case HYDRA_HIF_TYPE_I2C:
		return true;
	default:
		return false;
	}
}
void hydra_delete_secondary_hif(struct hydra_chip *chip)
{
#ifndef _WIN32
	os_list_for_each(&chip->secondary_hif_list, (os_list_func_t)secondary_hif_unref, NULL);
	return;
#endif
}

bool hydra_setup_secondary_hif(struct hydra_chip *chip, struct hydra_service *service)
{
	/*we need to take curator from srv_mgr as service can be curator*/
	struct secondary_hif *sec_hif = NULL;
	int                  ret = -EINVAL;


	/*Check if this hif interface already exists*/
	sec_hif = check_if_hif_exists(chip, service->hif_type);
	if (sec_hif != NULL) {
		os_trace_info("This HIF is already present");
		return true;
	}
	/*create secondary interface*/
	sec_hif = secondary_hif_create(chip);
	if (sec_hif == NULL) {
		os_trace_err("secondary_hif_init failed");
		return false;
	}
	sec_hif->type = service->hif_type;
	/*create hif device only if hif is non plugnplay device, else OS will do it for us*/
	if (is_nonplugnplay(service->hif_type)) {
		os_trace_info("\ncreating hif child ");
		ret = chip->primary_hif->create_child(chip->primary_hif, service, true);
		if (ret < 0) {
			os_trace_err("create_child failed in %s", __func__);
			return false;
		}
	}
	return true;
}
