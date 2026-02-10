/*
 * Handling of quirky hardware/firmware.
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

static int ack_reads = -1;

module_param(ack_reads, int, 0444);
MODULE_PARM_DESC(ack_reads, "Acknowledge packet reads (0=no acks; 1=ack)");

/**
 * Fix quirky hardware.
 *
 * Depending on the manufacturer and card ID, feature flags could be
 * set or cleared, or the hardware could be configured etc.
 *
 * @param bt the BT device.
 */
void fix_quirks(struct bt_a_device *bt)
{
	uint16_t manf_id;
	uint16_t card_id;

	manf_id = bt->func->sdioId.manfId;
	card_id = bt->func->sdioId.cardId;

	/*
	 * BlueCore6 quirks:
	 *
	 *  - I/O Aborts reset the Type-A block and result in read/write
	 *    retries reading/writing bad data.
	 *  - write retries produce bad data (even when no I/O Abort is done).
	 *  - read acks are required.
	 *  - must poll bit0 of TO_HOST_SCRATCH0 after enabling function.
	 */
	if (manf_id == SDIO_MANF_ID_CSR && card_id == SDIO_CARD_ID_CSR_BC6) {
		bt->bdev.max_rx_retries = 1;
		bt->bdev.max_tx_retries = 1;
		bt->bdev.needs_read_ack = 1;
		bt->bdev.wait_for_firmware = 1;
	}

	/*
	 * Permit the user to override the read acknowledge mode -- useful
	 * for testing purposes.
	 */
	if (ack_reads != -1)
		bt->bdev.needs_read_ack = ack_reads;
}
