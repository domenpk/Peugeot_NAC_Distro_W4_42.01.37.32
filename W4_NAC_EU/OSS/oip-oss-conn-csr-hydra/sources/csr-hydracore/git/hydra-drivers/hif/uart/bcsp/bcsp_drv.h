/*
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
#ifdef DRV_BCSP_SPLIT
#include "csr_abcsp.h"
#else
#include "uart_hif_common.h"
#endif

#ifdef DRV_BCSP_SPLIT

#define DRV_TX(a, b, c, d) bcsp_uart_drv_tx(a, b, c, d)
#define DRV_READ_COMPLETE(a, b, c, d) bcsp_uart_drv_rx(a, b, c, d)
#define UART_DRV_TX_MSG_Q_CLEAN(t) bcsp_uart_drv_tx_msg_q_clean(t)
#define DRV_START_NEXT_PACKET(t) bcsp_uart_drv_start_next_packet(t)
#define UART_DRV_TX_DONE(t) bcsp_uart_drv_tx_done(t)

#else

#define DRV_TX(a, b, c, d) UartDrv_Tx(a, b, c, d)
#define DRV_READ_COMPLETE(a, b, c, d) uart_hif_read_complete(a, b, c, d)
void uart_hif_drv_tx_msg_q_clean(void *this);
#define UART_DRV_TX_MSG_Q_CLEAN(t) uart_hif_drv_tx_msg_q_clean(t)
#define DRV_START_NEXT_PACKET(t) start_next_packet(t)
void uart_drv_tx_done(void *this);
#define UART_DRV_TX_DONE(t) uart_drv_tx_done(t)

#endif
