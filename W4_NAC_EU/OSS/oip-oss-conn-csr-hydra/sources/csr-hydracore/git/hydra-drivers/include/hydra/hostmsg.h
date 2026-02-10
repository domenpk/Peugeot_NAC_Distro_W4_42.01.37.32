/*
 * Hydra driver -- Hostmsg layer.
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

#ifndef HYDRA_HOSTMSG_H
#define HYDRA_HOSTMSG_H

#include <oska/all.h>
#include <oska/list.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

#define HYDRA_HOSTMSG_TO_HOST_MBUF_COUNT 8
#define HYDRA_HOSTMSG_TO_HOST_MBUF_SEG_SIZE 512
#define HYDRA_HOSTMSG_FROM_HOST_MBUF_SEG_SIZE 128
#define HYDRA_HOSTMSG_HEADER_LEN 2

/* In this initial implementation we are only going to set last 2
 * bits to one and zero the rest of the header
 */
#define HYDRA_HOSTMSG_HEADER 0x0003

/* Define a special header for control messages that will not reach the chip */
#define HYDRA_HOSTMSG_CTRL 0xff00

struct hydra_isp_network;



int hydra_hostmsg_setup(struct hydra_isp_network *isp_network);
int hydra_hostmsg_shutdown(struct hydra_isp_network *isp_network);
void hydra_hostmsg_from_host_send(struct hydra_isp_network *isp_network,
				  struct hydra_mbuf        *mbuf);

void hydra_hostmsg_ctrl_send(struct hydra_isp_network *isp_network,
			     struct hydra_mbuf        *mbuf);
#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_HOSTMSG_H */
