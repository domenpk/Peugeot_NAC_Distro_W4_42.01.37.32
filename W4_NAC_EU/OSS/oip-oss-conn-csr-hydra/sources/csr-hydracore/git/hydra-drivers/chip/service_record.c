/*
 * Hydra drivers -- Service records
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
#include <hydra/service.h>
#include <ccp_prim_8.h>
#include <oska/trace.h>
#include <hydra/secondary_hif.h>
#include <hydra/uart_hif_common_def.h>
#ifdef OS_TRACE_INCLUDE_TMH
#include "service_record.tmh"
#endif

#define HYDRA_SERVICE_RECORD_IE_HEADER_LEN 2

#define hydra_service_record_ie_len(ie)  (HYDRA_SERVICE_RECORD_IE_HEADER_LEN + (ie)[0])
#define hydra_service_record_ie_type(ie) ((ie)[1])

static uint8_t *next_ie(uint8_t **ptr, size_t *len)
{
	uint8_t *hdr;
	size_t  ie_len;

	if (*len < 2)
		return NULL;

	hdr = *ptr;
	ie_len = hydra_service_record_ie_len(hdr);

	if (*len < ie_len)
		return NULL;

	*ptr += ie_len;
	*len -= ie_len;

	return hdr;
}

/**
 * Add IEs to a service record.
 *
 * This adds one or more IEs to a service record.  If the record
 * already as the IE its contents are replaced.
 *
 * @param service The service whose record is to be updated.
 * @param ies     The IEs to add.
 * @param len     The length of the \e ies buffer.
 *
 * @return 0 on success; -ENOMEM if there was insufficient memory to
 * allocate a new IE buffer (the existings IEs are not altered).
 */
int hydra_service_record_add_ies(struct hydra_service *service, uint8_t *ies, size_t len)
{
	uint8_t *new_ies;

	if (len == 0)
		return 0;
	if (service->record.ies)
		os_free(service->record.ies);
	new_ies = os_alloc(len);
	if (new_ies == NULL)
		return -ENOMEM;

	memcpy(new_ies, ies, len);

	service->record.ies     = new_ies;
	service->record.ies_len = len;

	return 0;
}

uint8_t *hydra_service_record_find_ie(struct hydra_service              *service,
				      enum hydra_service_record_ie_type type,
				      size_t                            *data_len)
{
	uint8_t *ptr, *ie;
	size_t  len;

	ptr = service->record.ies;
	len = service->record.ies_len;
	for (;; ) {
		ie = next_ie(&ptr, &len);
		if (ie == NULL)
			break;
		if (hydra_service_record_ie_type(ie) == type) {
			*data_len = hydra_service_record_ie_len(ie) - HYDRA_SERVICE_RECORD_IE_HEADER_LEN;
			return ie + HYDRA_SERVICE_RECORD_IE_HEADER_LEN;
		}
	}
	return NULL;
}
/**
 * Find the HIF specified by the service record.
 *
 * This finds the HIF for a service by looking at the host transport
 * IE in the service record.
 *
 * This (currently) only supports services that request the same host
 * interface as is used the curator (the primary HIF).
 *
 * @param service      The service needing a HIF.
 * @param hif          Returns the HIF.
 * @param hif_info     Returns the additional HIF-specific information
 *                     from the host transport IE.
 * @param hif_info_len Returns the length of 'hif_info'.
 *
 * @return 0 if the HIF was found; -ve error code otherwise.
 */
int hydra_service_record_find_hif_parse(struct hydra_service *service, uint16_t *hif_type,
					const uint8_t **hif_info, size_t *hif_info_len)
{
	uint8_t *ie;
	size_t  len;

	*hif_info = NULL;
	*hif_info_len = 0;

	ie = hydra_service_record_find_ie(service, HYDRA_SERVICE_RECORD_IE_HOST_TRANSPORT, &len);
	if (ie == NULL || len < 2) {
		os_trace_err("hydra: S%d: no host transport IE", service->sid);
		return -ENXIO;
	}

	*hif_type = (ie[1] << 8) | ie[0];
	*hif_info = ie + 2;
	*hif_info_len = len - 2;
	return 0;
}
/**
 * Find the HIF specified by the service record.
 *
 * This finds the HIF for a service by looking at the host transport
 * IE in the service record.
 *
 * This (currently) only supports services that request the same host
 * interface as is used the curator (the primary HIF).
 *
 * @param service      The service needing a HIF.
 * @param hif          Returns the HIF.
 * @param hif_info     Returns the additional HIF-specific information
 *                     from the host transport IE.
 * @param hif_info_len Returns the length of 'hif_info'.
 *
 * @return 0 if the HIF was found; -ve error code otherwise.
 */
int hydra_service_record_find_hif(struct hydra_service *service, struct hydra_hif **hif,
				  const uint8_t **hif_info, size_t *hif_info_len)
{
	uint8_t              *ie;
	size_t               len;
#ifndef HYDRA_NO_SECONDARY_HIF
	uint16_t             hif_type;
	struct secondary_hif *sec_hif = NULL;
	struct hydra_chip    *chip = service->chip;
#endif

	*hif_info = NULL;
	*hif_info_len = 0;

	ie = hydra_service_record_find_ie(service, HYDRA_SERVICE_RECORD_IE_HOST_TRANSPORT, &len);
	if (ie == NULL || len < 2) {
		os_trace_err("hydra: S%d: no host transport IE", service->sid);
		return -ENXIO;
	}
#ifndef HYDRA_NO_SECONDARY_HIF
	hif_type = (ie[1] << 8) | ie[0];
	if (hif_type != service->curator->hif->type) {
		os_trace_dbg("hydra: S%d: host transport IE specified  secondary HIF (type %d)",
			     service->sid, hif_type);
		service->hif_type = hif_type;
		if (hydra_setup_secondary_hif(chip, service)) {
			sec_hif = check_if_hif_exists(chip, hif_type);
			if ((sec_hif != NULL)) {
				os_sleep_ms(500);
				*hif = sec_hif->hif;
				if (*hif == NULL) {
					os_trace_err("Requested Hif doesnot exist: Install secondary Hif Drive ");
					return -ENXIO;
				}
				goto label;
			}
		}
		os_trace_err("Requested Hif failed ");
		os_trace_err("Default hif is assigned instead");
	}
	*hif = service->curator->hif;
label:
#endif

	*hif_info = ie + 2;
	*hif_info_len = len - 2;
	return 0;
}
/**
 * Parse hydra service record
 *
 * This finds the HIF for a service by looking at the host transport
 * IE in the service record.
 *
 * Once we find a service record containing HOST config parameters
 * this function will parse individual values
 *
 * @param record        service record containing the ies
 * @param hif_info_chip Returns the HOST HIF parameters.
 *
 * @return 0
 */
int hydra_service_record_parse(const uint8_t *hif_info_ie, size_t length, enum hydra_hif_type type, struct hydra_service_additional_info *hif_info_chip)
{
	hif_info_chip->type = type;
	OS_UNUSED_PARAMETER(length);

	if (type == HYDRA_HIF_TYPE_UART) {
		/* Parse for UART data */
		CsrCcpHostTransportIeUartParameters *uart_data = (CsrCcpHostTransportIeUartParameters *)hif_info_ie;
		/* Currently we are interested only in baud rate */
		CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_HARDWARE_CONFIG_GET(uart_data, &hif_info_chip->hwconfig);
		CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_SOFTWARE_PROTOCOL_INFO_GET(uart_data, &hif_info_chip->swconfig);
		hif_info_chip->baud = CCP_HOST_TRANSPORT_IE_UART_PARAMETERS_BAUD_RATE_GET(uart_data);
	}
	return 0;
}
