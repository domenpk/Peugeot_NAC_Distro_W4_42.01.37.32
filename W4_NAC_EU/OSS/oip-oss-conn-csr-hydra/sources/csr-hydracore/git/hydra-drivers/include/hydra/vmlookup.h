/*
 * Hydra driver -- Submsg layer.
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

#ifndef HYDRA_VMLOOKUP_H
#define HYDRA_VMLOOKUP_H

#include <oska/all.h>
#include <oska/list.h>

/**
 * @addtogroup service
 */
/*@{*/

#ifdef __cplusplus
extern "C" {
#endif

uint16_t hydra_submsg_get_page_offset(struct hydra_mbuf *rxmbuf);
uint16_t hydra_submsg_get_validity_window(struct hydra_mbuf *rxmbuf);
uint32_t hydra_submsg_get_phy_addr(struct hydra_mbuf *rxmbuf);
uint8_t check_vmlookup_rsp_status(struct hydra_mbuf *mbuf);
int TRB_data_access_status(struct hydra_mbuf * mbuf);
int TRB_message_status(struct hydra_mbuf * mbuf);
void vmlookup_offset_check_rsp(struct hydra_mbuf *mbuf,
								int *errnum,
								uint32_t *phy_addr,
								uint16_t *valid_window,
								uint16_t *valid_window_offset);
void vmlookup_check_rsp(struct hydra_mbuf *mbuf,
								int *errnum,
								uint32_t *phy_addr,
								uint16_t *valid_window,
								uint16_t *offset);

#ifdef __cplusplus
} /* extern "C" */
#endif

/*@}*/

#endif /* #ifndef HYDRA_VMLOOKUP_H */
