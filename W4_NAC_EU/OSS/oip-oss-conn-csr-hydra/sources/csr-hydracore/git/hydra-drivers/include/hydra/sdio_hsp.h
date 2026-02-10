/*
 * Hydra driver -- Hydra SDIO Protocol (HSP).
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
#ifndef HYDRA_SDIO_HSP_H
#define HYDRA_SDIO_HSP_H

#ifdef __cplusplus
extern "C" {
#endif

#define HYDRA_SDIO_HSP_STATUS_BUF_SIZE 256
#define HYDRA_SDIO_HSP_STATUS_BUF_MAX_ENTRIES 31
#define HYDRA_SDIO_HSP_STATUS_BUF_ACK_THRESHOLD 1

#define HYDRA_SDIO_HSP_REWIND_TIMEOUT_MS 50

struct hydra_sdio_hsp_status_entry {
	uint8_t  event;
	uint8_t  handle;
	uint16_t length;
	uint8_t  protocol_data[4];
};

enum hydra_sdio_hsp_status_type {
	HYDRA_SDIO_HSP_STATUS_DATA_BULK     = 0,
	HYDRA_SDIO_HSP_STATUS_DATA_DEFAULT  = 1,
	HYDRA_SDIO_HSP_CURATOR_PANIC        = 13,
	HYDRA_SDIO_HSP_BUFFER_RESET         = 14,
	HYDRA_SDIO_HSP_STATUS_BUFFER_REWIND = 15,
};

enum hydra_sdio_hsp_control_command_type {
	HYDRA_SDIO_HSP_CONTROL_STATUS_ACK = 0x00,
	HYDRA_SDIO_HSP_CONTROL_END_PKT    = 0x01,
	HYDRA_SDIO_HSP_CONTROL_REWIND     = 0x02,
	HYDRA_SDIO_HSP_CONTROL_BLOCK_SIZE = 0x03,
};

struct hydra_sdio_hsp_control_command {
	uint8_t  type;
	uint8_t  seq_num;
	uint16_t param0;
	uint32_t param1;
};

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef HYDRA_SDIO_HSP_H */
