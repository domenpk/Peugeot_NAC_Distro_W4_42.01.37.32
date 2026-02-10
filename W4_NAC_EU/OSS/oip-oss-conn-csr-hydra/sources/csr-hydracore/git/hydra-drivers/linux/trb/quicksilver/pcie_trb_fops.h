/*
 * PCIe TrB file operations header file
 *
 * Copyright (c) 2011-2015 The Linux Foundation. All rights reserved.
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
#ifndef __PCIE_TRB_FOPS_H
#define __PCIE_TRB_FOPS_H


#define print_buffer_status() { \
		trb_print("%s:%d open-app = %d\n",       \
			  __func__, __LINE__,                            \
			  list_size(&hw->trb_uif->open_app_list)); }

extern struct completion tx_q2_done;

int pcie_trb_open(struct inode *ip, struct file *file);
int pcie_trb_close(struct inode *ip, struct file *fp);
ssize_t pcie_trb_write(struct file *file, const char __user *buffer,
		       size_t count, loff_t *ppos);
ssize_t pcie_trb_read(struct file *file, char __user *buffer,
		      size_t count, loff_t *pos);
long pcie_trb_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
unsigned int pcie_trb_poll(struct file *fp, poll_table *wait);
int pcietrb_free_buffers(struct pcie_trb_hwinfo *hw);
unsigned int pcie_trb_poll(struct file *filp, poll_table *wait);

#endif
