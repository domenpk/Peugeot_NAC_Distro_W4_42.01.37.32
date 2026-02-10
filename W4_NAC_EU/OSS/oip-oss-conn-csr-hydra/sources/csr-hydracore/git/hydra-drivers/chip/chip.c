/*
 * Hydra driver -- chip.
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
#include <hydra/eeprom_cache.h>
#include <hydra/secondary_hif.h>

#include <oska/trace.h>

#ifdef OS_TRACE_INCLUDE_TMH
#include "chip.tmh"
#endif

static os_mutex_t     chip_mutex;
static struct os_list chip_list;

void hydra_chip_module_init(void)
{
	os_list_init(&chip_list);
	os_mutex_init(&chip_mutex);
}
void hydra_chip_module_cleanup(void)
{
	os_mutex_destroy(&chip_mutex);
}
void hydra_chip_free(void *arg)
{
	struct hydra_chip *chip = arg;

	if (chip != NULL) {
		os_mutex_destroy(&chip->mutex);
		os_refcount_destroy(&chip->refs);
		os_event_destroy(&chip->power_event);
		hydra_service_cache_eeprom_module_shutdown(chip);/* Chip is not there discard eeprom DATA & cleanup now*/
		os_free(chip);
	}
}
struct hydra_chip *hydra_chip_create()
{
	struct hydra_chip *chip;

	chip = os_alloc(sizeof(*chip));
	if (chip == NULL)
		return NULL;
	os_refcount_init(&chip->refs, hydra_chip_free, chip);
	os_mutex_init(&chip->mutex);
	os_event_init(&chip->power_event);
	chip->power_state = CHIP_POWER_STATE_WORKING;
	chip->usage_count = 0;
	chip->is_hif_down = false;
	chip->is_ptest = false;
	chip->ptest_err = false;
	chip->ptest_running = false;
	chip->efuse_hash = INVALID_EFUSE_HASH;
	chip->eeprom_cache = NULL;
	read_eeprom(chip);/* register here*/
	secondary_hif_init(chip);
	return chip;
}
