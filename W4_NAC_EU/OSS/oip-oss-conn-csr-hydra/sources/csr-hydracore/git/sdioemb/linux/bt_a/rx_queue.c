/*
 * Receive packet queue operations.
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
#include "bt_a_dev.h"

/**
 * Add an entry to the tail of the receive queue.
 *
 * @param bt       the BT device.
 * @param rx_entry entry to add.
 */
void rx_queue_add(struct bt_a_device *bt, struct rx_queue_entry *rx_entry)
{
	spin_lock(&bt->rx_queue_lock);

	list_add_tail(&rx_entry->node, &bt->rx_queue);
	bt->rx_queue_len++;

	spin_unlock(&bt->rx_queue_lock);

	wake_up_interruptible(&bt->read_waitq);

	if (bt->rx_queue_len >= RX_QUEUE_LEN_MAX)
		sdioemb_bt_a_rx_off(&bt->bdev);
}

/**
 * Return the first entry in the queue (or NULL if the queue is
 * empty).
 *
 * @param bt the BT device.
 */
struct rx_queue_entry *rx_queue_head(struct bt_a_device *bt)
{
	struct rx_queue_entry *rx_entry = NULL;

	spin_lock(&bt->rx_queue_lock);
	if (!list_empty(&bt->rx_queue))
		rx_entry = list_entry(bt->rx_queue.next, struct rx_queue_entry, node);
	spin_unlock(&bt->rx_queue_lock);

	return rx_entry;
}

/**
 * Remove an entry from the receive queue.
 *
 * @param bt       the BT device.
 * @param rx_entry the entry to remove.
 */
void rx_queue_remove(struct bt_a_device *bt, struct rx_queue_entry *rx_entry)
{
	spin_lock(&bt->rx_queue_lock);

	list_del(&rx_entry->node);
	bt->rx_queue_len--;

	spin_unlock(&bt->rx_queue_lock);

	if (bt->rx_queue_len <= RX_QUEUE_LEN_MAX / 2)
		sdioemb_bt_a_rx_on(&bt->bdev);
}
