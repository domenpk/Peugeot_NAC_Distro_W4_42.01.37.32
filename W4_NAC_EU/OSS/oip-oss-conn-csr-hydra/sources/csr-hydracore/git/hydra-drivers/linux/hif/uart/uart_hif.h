/*
 * Hydra drivers -- UART HIF driver (UART management).
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
 *
 * This is platform linux file. Implements UART interface.
 * The platform specific calls should be of the format UartDrv_*()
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

#ifndef HYDRA_UART_HIF_H
#define HYDRA_UART_HIF_H
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/interrupt.h>
#include <linux/ptrace.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/tty.h>
#include <linux/errno.h>
#include <linux/string.h>
#include <linux/signal.h>
#include <linux/ioctl.h>
#include <linux/skbuff.h>
#include <linux/skbuff.h>
#include <oska/trace.h>
#ifdef DRV_BCSP_SPLIT
#include "uart_hif_common_gen.h"
#else
#include "uart_hif_common.h"
#endif
#include <hydra/hif_driver.h>

#ifndef N_HCI_HYDRA
#define N_HCI_HYDRA   19
#endif
#ifndef N_HCI_STR_HYDRA
#define N_HCI_STR_HYDRA "n_hci_hydra"
#endif
#ifndef VERSION
#define VERSION "1.0"
#endif
#define HCI_UART_PROTO_SET      0
#define HCIUARTSETPROTO         _IOW('U', 200, int)
#define MAX_BYTES_TO_TRANSPORT 100
#define RX_FRAME_SIZE_TEMP      32

#define TYPEDEF typedef

/* Forward declarations */
int uart_hif_entry(struct hydra_hif_driver *hif_drv);
void uart_hif_exit(struct hydra_hif_driver *hif_drv);



/* In case we have many chips of UART connected */
TYPEDEF struct _tty_node {
	struct tty_struct     *tty;
	struct _tty_node      *next;
	int                   in_use;
	struct hydra_uart_hif *uart_hif;
} tty_node;

/* This driver uses the below markers to manage its write queue */
TYPEDEF struct {
	unsigned int      UART0_TX_in_PTR;
	unsigned int      UART0_TX_out_PTR;
	atomic_t          UART0_TX_numbers;
	wait_queue_head_t tx_ready;
} tx_block_t;

/* HCI context for line discipline */
struct hci_uart {
	struct tty_struct     *tty;
	unsigned long         flags;
	unsigned long         hdev_flags;
	unsigned long         tx_state;
	struct hydra_uart_hif *hif;
	spinlock_t            rx_lock;
};

/* The read queue per uart hif */
TYPEDEF struct {
	struct sk_buff_head fifo;
	wait_queue_head_t   wait;
	atomic_t            count;
} read_queue_t;

#undef TYPEDEF
#endif /* #endif HYDRA_UART_HIF_H */
