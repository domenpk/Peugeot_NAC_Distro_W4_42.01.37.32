/*
 * Hydra driver -- service records.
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
#ifndef HYDRA_SERVICE_RECORD_H
#define HYDRA_SERVICE_RECORD_H

#include <oska/all.h>
#include <oska/list.h>

#include <hydra/hif.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_service;
struct hydra_service_additional_info;

enum hydra_service_record_ie_type {
	HYDRA_SERVICE_RECORD_IE_HOST_TRANSPORT = 129
};

struct hydra_service_record {
	uint8_t provider;
	uint8_t class;
	uint8_t index;
	uint8_t version;
	uint8_t *ies;
	size_t  ies_len;
};

int hydra_service_record_add_ies(struct hydra_service *service, uint8_t *ies, size_t len);

int hydra_service_record_find_hif(struct hydra_service *service, struct hydra_hif **hif,
				  const uint8_t **hif_info, size_t *hif_len_len);
int hydra_service_record_find_hif_parse(struct hydra_service *service, uint16_t *hif_type,
					const uint8_t **hif_info, size_t *hif_len_len);


int hydra_service_record_parse(const uint8_t *record, size_t length, enum hydra_hif_type type, struct hydra_service_additional_info *hif_info_chip);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_SERVICE_RECORD_H */
