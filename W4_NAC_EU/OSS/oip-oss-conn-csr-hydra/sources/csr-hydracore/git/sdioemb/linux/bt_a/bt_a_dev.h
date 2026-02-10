/*
 * Driver declarations and definitions.
 *
 * Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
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
#ifndef __BT_A_DEV_H
#define __BT_A_DEV_H

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/sched.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/workqueue.h>
#include <linux/poll.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/slab.h>

#include <asm/uaccess.h>

#include <sdioemb/sdio.h>
#include <sdioemb/sdio_csr.h>
#include <sdioemb/sdio_cis.h>
#include <sdioemb/sdio_bt_a.h>
#include <csr_sdio.h>
#include <csr_sdio_lib.h>

#define BC_DEEP_SLEEP_EXIT_TIMEOUT_MS 50

struct rx_queue_entry {
	struct list_head node;
	size_t           len;
	size_t           read;
	uint8_t          *data;
};

struct bt_a_device {
	struct sdioemb_bt_a_dev bdev;
	CsrSdioFunction         *func;

	int                     minor;
	int                     card_present;
	struct mutex            mutex;
	struct workqueue_struct *workqueue;
	struct work_struct      irq_work;
	wait_queue_head_t       read_waitq;
	spinlock_t              rx_queue_lock;
	struct list_head        rx_queue;
	int                     rx_queue_len;
#define RX_QUEUE_LEN_MAX 20
	wait_queue_head_t       drowsy_waitq;
	struct timer_list       idle_timer;
	struct work_struct      torpid_work;
	struct cdev             cdev;
	atomic_t                ref_count;
};

#define bt_err(bt, fmt, args ...) pr_err("sdio_bt_a%d: " fmt, \
					 (bt)->fdev->slot_id, ## args)
#define bt_warn(bt, fmt, args ...) pr_warn("sdio_bt_a%d: " fmt, \
					  (bt)->fdev->slot_id, ## args)

int card_driver_register(void);
void card_driver_unregister(void);

int needs_read_ack(struct bt_a_device *bt);
void start_function(struct bt_a_device *bt);
int check_for_reset(struct bt_a_device *bt);
int tx_packet(struct bt_a_device *bt, const char *packet, ssize_t len);
void set_sleep_state(struct bt_a_device *bt, enum sdio_sleep_state state);
void handle_interrupt(struct bt_a_device *bt);

void fix_quirks(struct bt_a_device *bt);

void rx_queue_add(struct bt_a_device *bt, struct rx_queue_entry *rx_entry);
struct rx_queue_entry *rx_queue_head(struct bt_a_device *bt);
void rx_queue_remove(struct bt_a_device *bt, struct rx_queue_entry *rx_entry);

#endif /* #ifndef __BT_A_DEV_H */
