/*
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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

#ifndef HYDRA_ISP_CLIENT_SERIVCE_H
#define HYDRA_ISP_CLIENT_SERIVCE_H

#include <oska/types.h>
#include <oska/list.h>
#include <ccp_prim_8.h>
#include <isp_prim_8.h>

#ifdef __cplusplus
extern "C" {
#endif

struct hydra_isp_subservice_record {
	CsrCcpServiceClass type;    /* eg. CCP_SERVICE_CLASS_WLAN */
	CsrUint16 index;            /* eg. CCP_SERVICE_CLASS_WLAN_INDEX_WLAN_TEST */
	IspAddr addr;               /* If started, ISP address of the subservice */
	void *client_data;          /* Callers may use however they wish */

	/* If non-NULL, callback for version information */
	void (*version)(uint16_t chip, uint32_t rom, uint32_t patch, const char *build);

	/* Callback for status changes (started, stopped, error, etc) */
	void (*status)(struct hydra_isp_subservice_record *subservice,
			bool running, CsrCcpServiceReason status);

	/* If non-NULL, callback when library no longer references this structure */
	void (*release)(struct hydra_isp_subservice_record *subservice);

	void *private_data;         /* Used internally - make no inferences */
};

/* Returns true if the request has been accepted, in which case the status
   callback will be called from a different thread */
bool hydra_isp_subservice_start(struct hydra_isp_subservice_record *subservice);

/* Returns true if the request has been accepted, in which case the status
   callback will be called from a different thread */
bool hydra_isp_subservice_stop(struct hydra_isp_subservice_record *subservice);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_ISP_CLIENT_SERIVCE_H */
