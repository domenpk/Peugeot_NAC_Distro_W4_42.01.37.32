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
#include "bcsp_drv.h"

#ifndef DRV_BCSP_SPLIT

void uart_hif_drv_tx_msg_q_clean(void *_this)
{
	/* Since we use a different queue in kernel we clean it up instead of CsrAbcspQueue, that is an old code which remains as it was */
	struct tx_mbuf_node   *tx_node = NULL;
	os_int_status_t       intsave;
	struct hydra_uart_hif *this_hif = (struct hydra_uart_hif *)_this;

	os_spinlock_lock_intsave(&this_hif->read_spin_lock, &intsave);
	while (!os_list_empty(&this_hif->tx_mbuf_list)) {
		tx_node = (struct tx_mbuf_node *)os_list_head(&this_hif->tx_mbuf_list);
		os_list_del(&tx_node->node);
		os_free(tx_node->data);
		os_free(tx_node);
	}
	os_spinlock_unlock_intrestore(&this_hif->read_spin_lock, &intsave);

}

void uart_drv_tx_done(void *_this)
{
	struct hydra_uart_hif *this_hif = (struct hydra_uart_hif *)_this;
	this_hif->already_writing = false;
}

#else
#endif
