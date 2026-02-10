/*
 * Hydra drivers -- UART HIF BCSP Interface driver
 *
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
 *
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

#include "../driver/uart_hif_common_gen.h"

int bcsp_glue_proto_init(struct hydra_uart_hif *uhif);
void bcsp_glue_proto_exit(struct hydra_uart_hif *uhif);
uint32_t bcsp_glue_TxMsgSend(unsigned char *buf, unsigned int buflen, unsigned char chan, void *InstanceData);
uint32_t bcsp_glue_RxBytesDeliver(unsigned char *buf, unsigned int len, void *InstanceData);
bool bcsp_uart_drv_tx(const char* thedata, unsigned len, unsigned* bytes_written, void *bg);
void bcsp_uart_drv_rx(unsigned char* buf, unsigned int length, unsigned char chan, void *bg);
uint32_t bcsp_glue_RxBytesDeliver(unsigned char *buf, unsigned int len, void *InstanceData);
void bcsp_uart_drv_tx_done(void *bcsp_glue);
void bcsp_uart_drv_tx_msg_q_clean(void *bg);
void bcsp_uart_drv_start_next_packet(void *bg);
