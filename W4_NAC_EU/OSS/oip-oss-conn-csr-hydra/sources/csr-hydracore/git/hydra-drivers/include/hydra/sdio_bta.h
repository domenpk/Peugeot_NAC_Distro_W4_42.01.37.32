/*
 * Hydra driver -- Hydra SDIO Bluetooth Type-A protocol.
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
#ifndef HYDRA_SDIO_BTA_H
#define HYDRA_SDIO_BTA_H

/*
 * Standard SDIO function registers for a Bluetooth Type-A interface.
 */
#define HYDRA_SDIO_BTA_RD 0x00
#define HYDRA_SDIO_BTA_TD 0x00

#define HYDRA_SDIO_BTA_RX_PKT_CTRL 0x10
#  define PC_RRT 0x01

#define HYDRA_SDIO_BTA_TX_PKT_CTRL 0x11
#  define PC_WRT 0x01

#define HYDRA_SDIO_BTA_RETRY_CTRL  0x12
#  define RTC_STAT 0x01
#  define RTC_SET  0x01

#define HYDRA_SDIO_BTA_INTRD       0x13
#  define INTRD 0x01
#  define CL_INTRD 0x01

#define HYDRA_SDIO_BTA_INT_EN      0x14
#  define EN_INTRD 0x01

#define HYDRA_SDIO_BTA_BT_MODE     0x20
#  define MD_STAT 0x01

/*
 * Length of the Type-A header.
 *
 * Packet length (3 octets) plus packet type (1 octet).
 */
#define HYDRA_SDIO_BTA_HEADER_LEN 4

/*
 * Maximum length of a Type-A transport packet.
 *
 * Type-A header length and maximum length of a HCI packet (65535
 * octets).
 */
#define HYDRA_SDIO_BTA_PACKET_LEN_MAX 65543

enum hydra_sdio_bta_packet_type {
	HYDRA_SDIO_BTA_PKT_TYPE_CMD    = 0x01,
	HYDRA_SDIO_BTA_PKT_TYPE_ACL    = 0x02,
	HYDRA_SDIO_BTA_PKT_TYPE_SCO    = 0x03,
	HYDRA_SDIO_BTA_PKT_TYPE_EVT    = 0x04,
	HYDRA_SDIO_BTA_PKT_TYPE_BCCMD  = 0x02,
	HYDRA_SDIO_BTA_PKT_TYPE_HQ     = 0x03,
	HYDRA_SDIO_BTA_PKT_TYPE_DM     = 0x04,
	HYDRA_SDIO_BTA_PKT_TYPE_L2CAP  = 0x08,
	HYDRA_SDIO_BTA_PKT_TYPE_RFCOMM = 0x09,
	HYDRA_SDIO_BTA_PKT_TYPE_SDP    = 0x0a,
	HYDRA_SDIO_BTA_PKT_TYPE_DFU    = 0x0c,
	HYDRA_SDIO_BTA_PKT_TYPE_VM     = 0x0d,
	HYDRA_SDIO_BTA_PKT_TYPE_VENDOR = 0xfe,
};

static inline uint32_t hydra_sdio_bta_packet_len(uint8_t *p)
{
	return (p[0] & 0xff) | ((p[1] & 0xff) << 8) | ((p[2] & 0xff) << 16);
}

static inline uint8_t hydra_sdio_bta_packet_type(uint8_t *p)
{
	return p[3];
}

/*
 * Minimum amount to read (including the Type-A header). This allows
 * short packets (e.g., flow control packets) to be read with a single
 * command.
 */
#define HYDRA_SDIO_BTA_MIN_READ 32

#endif /* #ifndef HYDRA_SDIO_BTA_H */
