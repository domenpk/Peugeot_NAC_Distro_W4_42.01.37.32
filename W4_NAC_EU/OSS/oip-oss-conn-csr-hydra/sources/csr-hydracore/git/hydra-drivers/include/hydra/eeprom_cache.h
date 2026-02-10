/*
 * Hydra driver -- EEPROM Cache for WIFI mibs.
 *
 * Copyright (c) 2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_EEPROM_CACHE_H
#define HYDRA_EEPROM_CACHE_H

#include <hydra/isp.h>
#include <hydra/service_manager.h>
#include <hydra/service.h>
#include <hydra/ccp.h>
/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif


/**
 * EEPROM CACHE Errors
*/
#define ERROR_SUCCESS							0
#define ERROR_INVALID_BUFFER 						1
#define ERROR_INVALID_LAYER 						2
#define ERROR_EEPROM_NOT_PRESENT_OR_UNINTIALIZED 	3
#define ERROR_FILE_MISSING							4
#define ERROR_BUF_SIZE_INSUFFICIENT					5
#define ERROR_GENERIC							6
#define ERROR_UNINTIALIZED							7
#define ERROR_INVALID_SERVICE						8
#define ERROR_FILE_READ_FAILED						9

#define EEPROM_CACHING_TIMEOUT_MS 				2000


struct hydra_eeprom_cache {
	uint8_t srv_addr;
	uint8_t srv_port;

	struct hydra_isp_client isp_hdl;/* Isp Client for FTP control*/
	struct hydra_isp_client isp_ftp_data;/*ISP client for FTP Data, non session required for this client*/

	struct hydra_isp_network *isp_net;/*Save network to which this chip specific structure belong to*/
	os_event_t evt;/*To signal API We are ready with Data*/
	int status;/* Status of FTP operation, refer macros above for possible error types*/
	struct hydra_mbuf *mbuf;/*This is required to save Mbuf received by Advertise_query_rsp from lower layer, save it to complete this call when we have read eeprom data*/

	uint8_t *eeprom_cached_data;/*2K buffer to save all FTP data*/
	uint16_t eeprom_data_size;/*Saves the size of config file data received from eeprom*/
	uint16_t eeprom_config_layer;/*Configurable , used to specific which layer file to be read from eeprom*/

};
#define MAX_CACHE_BUFFER_SIZE					2048

int read_eeprom(struct hydra_chip *chip);
int hydra_service_cache_eeprom( struct hydra_service *service, uint8_t *CachedData, uint16_t *buffersize, uint16_t layer);
void eeprom_cache_create_session(struct hydra_mbuf  *mbuf,struct hydra_chip *chip);
void hydra_service_cache_eeprom_module_shutdown(struct hydra_chip *chip);
void hydra_service_cache_eeprom_module_stop(struct hydra_chip *chip);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_EEPROM_CACHE_H */
