/*
 * Hydra driver -- packet tap messages.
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
#ifndef HYDRA_PACKET_TAP_H
#define HYDRA_PACKET_TAP_H

/**
 * @defgroup ptap_protocol Packet Tap Protocol
 */
/*@{*/

enum ptap_message_type {
	PTAP_DATA_DOWN              = 0x0000,
	PTAP_DATA_UP                = 0x0001,

	PTAP_QUERY_HIFS             = 0x0010,
	PTAP_QUERY_SERVICES         = 0x0011,

	PTAP_SERVICE_ADD            = 0x0020,
	PTAP_SERVICE_DEL            = 0x0021,
	PTAP_SERVICE_MAP            = 0x0022,
	PTAP_SERVICE_UNMAP          = 0x0023,
	PTAP_SERVICE_START          = 0x0024,
	PTAP_SERVICE_STOP           = 0x0025,
	PTAP_SERVICE_AVAILABLE      = 0x0026,
	PTAP_SERVICE_UNAVAILABLE    = 0x0027,

	PTAP_QUEUE_PAIR_ATTACH      = 0x0030,
	PTAP_QUEUE_PAIR_DETACH      = 0x0031,
	PTAP_ISP_CLIENT_RPC         = 0x0040,
	PTAP_SERVICE_DRIVER_API_RPC = 0x0050,
	PTAP_GET_EFUSE_HASH	        = 0x0060,
	PTAP_PTEST_START            = 0x0070,

	PTAP_RESPONSE               = 0x8000
};

/**
 */
enum ptap_status_code {
	PTAP_STATUS_SUCCESS = 0,

	PTAP_STATUS_NOT_FOUND          = 0x0001,
	PTAP_STATUS_NO_MEMORY          = 0x0002,
	PTAP_STATUS_INVALID_PARAM      = 0x0003,
	PTAP_STATUS_INVALID_STATE      = 0x0004,
	PTAP_STATUS_NOT_SUPPORTED      = 0x0005,
	PTAP_STATUS_NOT_READY          = 0x0006,
	PTAP_STATUS_UNKNOWN_INTERFACE  = 0x0007,
	PTAP_STATUS_TIMEOUT            = 0x0008,
	PTAP_STATUS_DEVICE_BUSY        = 0x0009,
	PTAP_STATUS_DEVICE_ERROR       = 0x000a,
	PTAP_STATUS_NO_DEVICE          = 0x000b,

	PTAP_STATUS_UNKNOWN_ERROR = 0xffff
};
#ifndef MAX_PATH
#define MAX_PATH (255)
#endif
struct hydra_ptest_info{
    uint16_t curator_id;
	uint16_t file_len;
	uint8_t file_name[MAX_PATH*2] ;
};
/* Minimum length of a packet tap message.  This is the length of the
 * type field. */
#define PTAP_MIN_LEN 2

/* The default SID value in a PTAP_DATA_DOWN or PTAP_DATA_UP message
 * means the driver should use the service class to find the correct
 * queue pair. */
#define PTAP_SID_DEFAULT 0xffff

/* Length of the per-HIF data in PTAP_QUERY_HIFS_RSP. */
#define PTAP_HIF_INFO_LEN 36

/* Length of the per-service data in PTAP_QUERY_SERVICES_RSP. */
#define PTAP_SERVICE_INFO_LEN 10

/*@}*/

#endif /* #ifndef HYDRA_PACKET_TAP_H */
