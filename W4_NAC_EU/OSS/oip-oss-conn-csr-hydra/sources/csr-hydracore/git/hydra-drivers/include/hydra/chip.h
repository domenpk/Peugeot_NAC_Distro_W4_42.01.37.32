/*
 * Hydra driver -- Chip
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

#ifndef HYDRA_CHIP_H_
#define HYDRA_CHIP_H_
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct secondary_hif {
	struct os_list_node node;
	os_refcount_t       refs;
	struct hydra_chip   *chip;
	struct hydra_hif    *hif;        /* for supporting secondary HIFs */
	enum hydra_hif_type type;
	void                *hif_device; /*secondary hif device if it is created for non plug n play like uart*/
};

enum hydra_power_state {
	CHIP_POWER_STATE_WORKING,
	CHIP_POWER_STATE_SUSPENDED,
	CHIP_POWER_STATE_SUSPENDING,
	CHIP_POWER_STATE_RESUMED,
	CHIP_POWER_STATE_RESUMEING
};

#define INVALID_EFUSE_HASH 0xffff
#ifndef MAX_PATH
#define MAX_PATH (255)
#endif

/*To make driver support multiple chips in one host, we need to move all
 * lists to this stucture. Like services and HIFS*/

struct hydra_chip {
	struct os_list_node          node;
	os_refcount_t                refs;
	os_mutex_t                   mutex;
	enum hydra_power_state       power_state;
	os_event_t                   power_event;
	struct hydra_service         *curator;
	struct hydra_hif             *primary_hif;
	struct hydra_service_manager *service_manager;
	struct hydra_debug_if        *debug_if;
	uint16_t                     usage_count; /* for power control */
	uint16_t                     efuse_hash;
	bool                         is_hif_down;
	struct os_list               secondary_hif_list;
	void                         *extra_drv_data;
	bool                         is_ptest;        /*Flag used for file server download*/
	bool                         ptest_running;        /*Flag to indicate if ptest is on*/
	bool                         ptest_err;       /*Ptest Error flag*/
	unsigned char                ptest_filename[MAX_PATH * 2]; /*for wide char*/
    struct hydra_eeprom_cache    *eeprom_cache; /*for Caching EEPROM config file DATA*/
	bool						is_chip_a07;
};

struct hydra_chip *hydra_chip_create(void);
void hydra_chip_free(void *arg);
int hydra_chip_resume(struct hydra_chip *chip);
int hydra_chip_suspend(struct hydra_chip *chip);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_CHIP_H_ */
