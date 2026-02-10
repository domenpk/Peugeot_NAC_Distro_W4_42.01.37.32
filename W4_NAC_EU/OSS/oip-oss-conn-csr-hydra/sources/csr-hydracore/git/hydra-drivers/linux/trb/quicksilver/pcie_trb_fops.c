/*
 * PCIe TrB File Ops file for QuickSilver.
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
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/pci.h>
#include <linux/interrupt.h>
#include <linux/ioport.h>
#include <linux/device.h>
#include <linux/file.h>
#include <linux/cdev.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <linux/slab.h>
#define BOOLEAN bool
#include "hydra/trbapi.h"
#include "quicksilver_ioctls.h"
#ifdef MURPHY_TBRIDGE
#include "murphy_trb.h"
#include "murphy_trb_reg.h"
#else
#include "pcie_trb.h"
#include "pcie_trb_reg.h"
#endif
#include "pcie_trb_fops.h"
#include "trb_userspaceif.h"
#ifdef QS_PROFILING
#include <linux/time.h>
struct timeval PollWait_St, PollWait_Et;
struct timeval start_time, end_time;
struct timeval Pcnt_St, Pcnt_Et;
struct timeval Tcnt_St, Tcnt_Et;
struct timeval Rcnt_St, Rcnt_Et;
struct timeval Open_St, Open_Et;
struct timeval Close_St, Close_Et;
static long    total_open_usec_elapsed = 0x0;
static long    total_poll_cnt_usec_elapsed = 0x0;
static long    total_tx_cnt_usec_elapsed = 0x0;
static long    total_rx_cnt_usec_elapsed = 0x0;
static long    total_ioctl_cnt_usec_elapsed = 0x0;
static long    ioctl_cnt = 0x0;
static long    total_close_usec_elapsed = 0x0;
static long    close_cnt = 0x0;
#endif

DECLARE_COMPLETION(tx_q2_done);

static int pcietrb_read_bar_register(struct pcie_trb_hwinfo *hw, void __user *arg);
static int pcietrb_get_trb_device_type(struct pcie_trb_hwinfo *hw, void __user *arg);
static int pcietrb_set_timeouts(struct pcie_trb_hwinfo *hw, struct file *file, void __user *arg);
static int pcietrb_free_queue(struct list_head *q);
static int pcietrb_register_logger(struct pcie_trb_hwinfo *hw, struct file *file);
static int pcietrb_unregister_logger(struct pcie_trb_hwinfo *hw);
static int copy_recv_transactions(struct pcie_trb_hwinfo *hw, struct file *file, void *rcv_buf, unsigned char subsys_block_src_id, struct trb_uif_struct *trb_uif, int num_trb_frames, unsigned char is_it_for_logger);
static int rcv_buff_poll(struct pcie_trb_hwinfo *hw, unsigned char is_it_for_logger, unsigned char subsys_block_src_id, struct file *file);
static void mark_for_delete_sniffer_transactions(struct pcie_trb_hwinfo *hw, struct file *file);
#define QS_RCVLIST_UNIT_TEST
#ifdef QS_RCVLIST_UNIT_TEST
static int get_rcv_buff_list_cnt(struct pcie_trb_hwinfo *hw);
#endif
#define APP_16BYTE_READ

int pcie_trb_open(struct inode *ip, struct file *file)
{
	struct pcie_trb_hwinfo *hw;
	int                    retval = 0;
	unsigned int           subsys_block_src_id = INVALID_SUB_SYS_BLOCK_DST_ID;

#ifdef QS_PROFILING
	long                   usec_elapsed = 0;
	static long            open_cnt = 0x0;
#endif

#ifdef QS_PROFILING
	do_gettimeofday(&Open_St);
#endif

	FUNC_IN();
	hw = container_of(ip->i_cdev, struct pcie_trb_hwinfo, cdev);
	trb_print("%s: Enter \n", __func__);
	if (!hw) {
		retval = -ENODEV;
		goto exit;
	}
	/* save our object in the file's private structure */
	file->private_data = hw;
	/* increment our usage count for the device */
	kref_get(&hw->kref);
	mutex_lock(&hw->io_mutex);
	hw->open_count++;
        /* Reserving SubSys Block Src Id = 0 for ISP SubMsg; and rest 1 to 15 for applications over TrbTrans */
	if (hw->open_count > (MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS -1)) {
		retval = -EBUSY;
		hw->open_count--;
		trb_print("%s: failed, open_count = %d\n", __func__, hw->open_count);
		mutex_unlock(&hw->io_mutex);
		kref_put(&hw->kref, pcie_trb_delete);
		goto exit;
	}

	subsys_block_src_id = find_next_zero_bit(hw->open_subsysblk_srcids, MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS, hw->open_subsysblk_srcid_hint);
	if (subsys_block_src_id > (MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS - 1)) {
		subsys_block_src_id = find_first_zero_bit(hw->open_subsysblk_srcids, MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS);
		if (subsys_block_src_id > (MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS - 1)) {
			retval = -EBUSY;
			hw->open_count--;
			trb_print("%s: failed, open_count = %d\n", __func__, hw->open_count);
			mutex_unlock(&hw->io_mutex);
			kref_put(&hw->kref, pcie_trb_delete);
			goto exit;
		}
	}
	hw->open_subsysblk_srcid_hint = subsys_block_src_id + 1;

	set_bit(subsys_block_src_id, hw->open_subsysblk_srcids);
	retval = trb_userif_open(file, subsys_block_src_id, hw->trb_uif);
	if (retval != 0) {
		retval = -EBUSY;
		hw->open_count--;
		mutex_unlock(&hw->io_mutex);
		kref_put(&hw->kref, pcie_trb_delete);
		goto exit;
	}

	mutex_unlock(&hw->io_mutex);

exit:
	print_buffer_status();
#ifdef QS_PROFILING
	do_gettimeofday(&Open_Et);
	usec_elapsed = USECS_ELAPSED(Open_St, Open_Et);
	total_open_usec_elapsed += usec_elapsed;
	open_cnt++;
#endif
	trb_print("%s: Exit \n", __func__);
	FUNC_OUT();
	return retval;
}


int pcie_trb_close(struct inode *ip, struct file *file)
{
	struct pcie_trb_hwinfo  *hw;
	int                     retval = 0;
        int                     ret;
	unsigned int            subsys_block_src_id = INVALID_SUB_SYS_BLOCK_DST_ID;
	struct pcietrb_timeouts timeouts;

#ifdef QS_PROFILING
	long                    usec_elapsed = 0;
	long                    open_close_usec_elapsed = 0;
#endif

#ifdef QS_PROFILING
	do_gettimeofday(&Close_St);
#endif

	FUNC_IN();
	trb_print("%s: Enter \n", __func__);
	hw = container_of(ip->i_cdev, struct pcie_trb_hwinfo, cdev);
	if (!hw) {
		retval = -ENODEV;
		goto exit;
	}

	mutex_lock(&hw->io_mutex);
	hw->open_count--;

	get_trb_timeouts(&hw->trb_uif->open_app_list, file, &timeouts);
	trb_imp_print("In %s(): write_timeout = %d, drop_packet_timeout = %d, read_timeout = %d\n", __func__, timeouts.write_timeout, timeouts.drop_packet_timeout, timeouts.read_timeout);
	subsys_block_src_id = trb_userif_close(file, hw->trb_uif);
	if ((subsys_block_src_id < MAX_TRB_SUBSYSTEM_BLOCK_SRC_IDS))
		clear_bit(subsys_block_src_id, hw->open_subsysblk_srcids);
	else
		trb_print("In %s() returned wrong sub-system block source id = %d \n", __func__, subsys_block_src_id);
	print_buffer_status();
#ifdef QS_RCVLIST_UNIT_TEST
	; //get_rcv_buff_list_cnt(hw);
#endif

        /* implicitly unregister the sniffer when the sniffing stream was closed */
        if (hw->logger_file == file) {
               ret = pcietrb_unregister_logger(hw);
               trb_print("IOCTL_PCIETRB_UNREGISTER_LOGGER in Close(): ret = %d, file = %p\n", ret, file);
               mark_for_delete_sniffer_transactions(hw, file);
        }

	mutex_unlock(&hw->io_mutex);

exit:
	kref_put(&hw->kref, pcie_trb_delete);
#ifdef QS_PROFILING
	do_gettimeofday(&Close_Et);
	usec_elapsed = USECS_ELAPSED(Close_St, Close_Et);
	open_close_usec_elapsed = USECS_ELAPSED(Open_St, Close_Et);
	total_close_usec_elapsed += usec_elapsed;
	close_cnt++;
	printk(
		"In %s(): close_cnt = %ld, usec_elapsed = %ld, total_close_usec_elapsed = %ld, open_close_usec_elapsed = %ld, tx_total_usec_elapsed = %ld, rx_total_usec_elapsed = %ld, total_open_usec_elapsed = %ld, total_poll_cnt_usec_elapsed = %ld, total_tx_cnt_usec_elapsed = %ld, total_rx_cnt_usec_elapsed = %ld total_ioctl_cnt_usec_elapsed = %ld, ioctl_cnt = %ld \n", __func__, close_cnt, usec_elapsed, total_close_usec_elapsed, open_close_usec_elapsed, tx_total_usec_elapsed, rx_total_usec_elapsed, total_open_usec_elapsed, total_poll_cnt_usec_elapsed, total_tx_cnt_usec_elapsed, total_rx_cnt_usec_elapsed, total_ioctl_cnt_usec_elapsed,
		ioctl_cnt);
	rx_total_usec_elapsed = 0x0;
	tx_total_usec_elapsed = 0x0;
	total_close_usec_elapsed = 0x0;
	total_open_usec_elapsed = 0x0;
	total_poll_cnt_usec_elapsed = 0x0;
	total_tx_cnt_usec_elapsed = 0x0;
	total_rx_cnt_usec_elapsed = 0x0;
	total_ioctl_cnt_usec_elapsed = 0x0;
	ioctl_cnt = 0x0;
	close_cnt = 0x0;
#endif
	trb_print("%s: Exit \n", __func__);
	FUNC_OUT();
	return retval;
}


ssize_t pcie_trb_write(struct file *file, const char __user *buffer,
		       size_t count, loff_t *ppos)
{
	struct pcie_trb_hwinfo       *hw = file->private_data;
	void                         *buf;
	int                          retval = 0;
	uint32_t                     index = 0xFF;
	uint32_t                     outdex = 0xFF;
	dma_addr_t                   phys_addr;
	int                          i;
	uint32_t                     txq1_entries = 0xFFFFFFFF;
	unsigned char                subsys_src_id  = 0x0;
	unsigned char                subsys_block_src_id  = 0x0;
        unsigned char                tag  = 0x0;
	HYD_STATUS                   hyd_status = TRB_STATUS_SUCCESS;
	struct quicksilver_tx_struct *qs_tx;
	int                          num_trb_frames = 0;
	int                          cnt = 0;
	int                          buffer_index = 0x0;

#ifdef QS_PROFILING
	long                         tx_cnt_usec_elapsed = 0;
	static long                  tx_cnt = 0x0;
#endif

#ifdef QS_PROFILING
	do_gettimeofday(&Tcnt_St);
#endif

	FUNC_IN();
	if (!hw || !buffer) {
		retval = -ENODEV;
		FUNC_OUT();
		return retval;
	}

	if (hw->logger_file != file) {
		trb_imp_print("%s: Enter \n", __func__);
        } else {
		trb_imp_print("%s: Enter , rejecting the Sniffer\n", __func__);
		return -EBADF;
        }


	/* verify that we actually have some data to write */
	if ((count <= 0) || ((count % MAX_TRB_PACKET_LEN) != 0)) {
		FUNC_OUT();
		return retval;
	}


	if (STATUS_DISCONNECTED == hw->status) {
		trb_print(": %s: device not present\n", __func__);
		FUNC_OUT();
		return -ENODEV;
	}

	qs_tx = kzalloc(sizeof(struct quicksilver_tx_struct), GFP_KERNEL);
	num_trb_frames = (count / MAX_TRB_PACKET_LEN);
	buf = kzalloc((count + (num_trb_frames * HTTB_TIMESTAMP_LEN)), GFP_KERNEL);
	if ((buf == NULL) || (qs_tx == NULL)) {
		FUNC_OUT();
		kfree(buf);
		kfree(qs_tx);
		return -ENOMEM;
	}
	phys_addr = hw->phys_addr;
#ifdef MURPHY_TBRIDGE
	index = pciet_read_0(hw, MURPHY_TRB_TXQ1_INDEX);
	outdex = pciet_read_0(hw, MURPHY_TRB_TXQ1_OUTDEX);
	txq1_entries = pciet_read_0(hw, MURPHY_TRB_TXQ1_ENTRIES);
#else
	index = pciet_read_0(hw, VBR1_TXQ1_INDEX);
	outdex = pciet_read_0(hw, VBR1_TXQ1_OUTDEX);
	txq1_entries = pciet_read_0(hw, VBR1_TXQ1_ENTRIES);
#endif
	qs_tx->tx_q1_index = index;
	qs_tx->hw = hw;
	qs_tx->buf = buf;
	qs_tx->file = file;
	qs_tx->num_trb_frames = num_trb_frames;
        /* get sub-system source ID */
        subsys_src_id = ( *((unsigned char *)buffer + TRB_SUBSYSTEM_SRC_ID_INDEX) & TRB_SUBSYSTEM_SRC_ID_MASK );
        tag = hw->tag_cnt;
        tag++;
        hw->tag_cnt = tag % TRB_MAX_TAG_CNT;

#ifdef QS_UNIT_TEST_DEBUG
	for (i = 0; i < count; i++)
		trb_print("0x%x ", *((u8 *)buffer + i));
	trb_print("\n");
#endif
	trb_print(" VBR1_TXQ1_INDEX = %x VBR1_TXQ1_OUTDEX = %x, VBR1_TXQ1_ENTRIES=%x, buf=%p, phys_addr=%x\n", index, outdex, txq1_entries, buf, (u32)phys_addr);
	/* Copying the user mode tx-buffer to kernel mode buffer */
	for (cnt = 0, i = 0, buffer_index = HTTB_TIMESTAMP_LEN; cnt < num_trb_frames; cnt++) {
		if (copy_from_user(((u8 *)buf + buffer_index), (buffer + i), MAX_TRB_PACKET_LEN)) {
			trb_print("%s: can't copy_from_user\n", __func__);
			kfree(buf);
			kfree(qs_tx);
			retval = -EFAULT;
			FUNC_OUT();
			return retval;
		}
		i += (MAX_TRB_PACKET_LEN);
		buffer_index += (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN);
	}

	/* Get sub-system block source ID */
	subsys_block_src_id = get_trb_subsys_block_src_id(&hw->trb_uif->open_app_list, file);
	for (cnt = 0, i = 0; cnt < num_trb_frames; cnt++) {
		/* set sub-system block source ID */
		*((unsigned char *)buf + i + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_BLOCK_SRC_ID_INDEX) |= (subsys_block_src_id << 4);
                /* set 4-bit Tag */
                *((unsigned char *)buf + i + HTTB_TIMESTAMP_LEN + TRB_TAG_INDEX) |= (hw->tag_cnt & TRB_TAG_MASK);
		i += (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN);
	}

	for (cnt = 0, i = 0; cnt < num_trb_frames; cnt++) {
		pcie_trb_buf_swap_to_le(((u8 *)buf + i));
		i += (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN);
	}

#ifdef QS_UNIT_TEST_DEBUG
	for (i = 0; i < (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN); i++)
		trb_print("0x%x ", *((u8 *)buf + i));
	trb_print("\n");
#endif

	/* Calling user if write function, this is blocking call */
	hyd_status = trb_userif_write(file, subsys_src_id, subsys_block_src_id, hw->tag_cnt, (void *)qs_tx, hw->trb_uif);
	if (hyd_status != TRB_STATUS_SUCCESS) {
		trb_imp_print("In %s(): failed hyd_status = %x\n", __func__, hyd_status);
		kfree(buf);
		kfree(qs_tx);
		FUNC_OUT();
		return -ETIMEDOUT;
	}

	kfree(buf);
	kfree(qs_tx);
	if (hw->logger_file != file)
		trb_imp_print("%s: Exit file = %p\n", __func__, file);
	retval = count;
#ifdef QS_PROFILING
	do_gettimeofday(&Tcnt_Et);
	tx_cnt_usec_elapsed = USECS_ELAPSED(Tcnt_St, Tcnt_Et);
	total_tx_cnt_usec_elapsed += tx_cnt_usec_elapsed;
	tx_cnt++;
#endif
	FUNC_OUT();
	return retval;
}


ssize_t pcie_trb_read(struct file *file, char __user *buffer,
		      size_t count, loff_t *pos)
{
	struct pcie_trb_hwinfo  *hw = file->private_data;
	unsigned int            ret = 0;
	unsigned int            ret2 = 0;
	long                    timeout;
	unsigned char           subsys_block_src_id  = 0x0;
	int                     num_trb_frames = 0;
	struct pcietrb_timeouts timeouts;
	unsigned char           is_it_for_logger  = 0x0;

#ifdef QS_PROFILING
	long                    rx_cnt_usec_elapsed = 0;
	static long             rx_cnt = 0x0;
#endif

#ifdef QS_PROFILING
	do_gettimeofday(&Rcnt_St);
#endif

	FUNC_IN();
	trb_print("%s: file=%p\n", __func__, file);
	if (*pos) {
		FUNC_OUT();
		return -ESPIPE;
	}
	if (!hw || !buffer) {
		FUNC_OUT();
		return -ENODEV;
	}

	if (hw->logger_file != file)
		trb_imp_print("%s: file=%p\n", __func__, file);
#ifdef APP_16BYTE_READ
	num_trb_frames = (count / (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN));
#else
	num_trb_frames = (count / (MAX_TRB_PACKET_LEN));
#endif
	trb_imp_print("In %s(), count = %zd, num_trb_frames = %d\n", __func__, count, num_trb_frames);
	/* Get sub-system block source ID */
	subsys_block_src_id = get_trb_subsys_block_src_id(&hw->trb_uif->open_app_list, file);
	/* Sets either Logger or Application Flag */
	if (hw->logger_file != file)
		is_it_for_logger = 0x0;
	else
		is_it_for_logger = 0x1;
	ret = copy_recv_transactions(hw, file, buffer, subsys_block_src_id, hw->trb_uif, num_trb_frames, is_it_for_logger);
	num_trb_frames = num_trb_frames - ret;
#ifdef APP_16BYTE_READ
	ret *= (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
#else
	ret *= (MAX_TRB_PACKET_LEN);
#endif
	trb_imp_print("In %s(), ret = %d, count = %zd, num_pending_trb_frames = %d\n", __func__, ret, count, num_trb_frames);

	get_trb_timeouts(&hw->trb_uif->open_app_list, file, &timeouts);
	if (timeouts.read_timeout <= 0x0) {
		trb_print("In %s(): Assigning the default read timeout\n", __func__);
		timeouts.read_timeout = PCIE_TRB_READ_TIMEOUT;
	}
	if (ret < count) {
		timeout = wait_event_interruptible_timeout(hw->wait_data, (0), timeouts.read_timeout);
		if (timeout > 0) {
			trb_imp_print("Got Valid Data in wait_event_interruptible()\n");
			ret2 = copy_recv_transactions(hw, file, (buffer + ret), subsys_block_src_id, hw->trb_uif, num_trb_frames, is_it_for_logger);
#ifdef APP_16BYTE_READ
			ret2 *= (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
#else
			ret2 *= (MAX_TRB_PACKET_LEN);
#endif
			trb_imp_print("In %s(), ret = %d, ret2 = %d, count = %zd\n", __func__, ret, ret2, count);
		} else if (timeout == 0) {
			trb_imp_print("Timeout happened in wait_event_interruptible()\n");
			ret2 = copy_recv_transactions(hw, file, (buffer + ret), subsys_block_src_id, hw->trb_uif, num_trb_frames, is_it_for_logger);
#ifdef APP_16BYTE_READ
			ret2 *= (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
#else
			ret2 *= (MAX_TRB_PACKET_LEN);
#endif
			trb_imp_print("In %s(), ret = %d, ret2 = %d, count = %zd\n", __func__, ret, ret2, count);
		} else if (timeout < 0) {
			trb_imp_print("interrupted by signal in wait_event_interruptible() 2\n");
			return -ERESTARTSYS;
		}
	}
	ret += ret2;
	trb_imp_print("In %s(), exit, ret = %d\n", __func__, ret);


#ifdef QS_PROFILING
	do_gettimeofday(&Rcnt_Et);
	rx_cnt_usec_elapsed = USECS_ELAPSED(Rcnt_St, Rcnt_Et);
	total_rx_cnt_usec_elapsed += rx_cnt_usec_elapsed;
	rx_cnt++;
#endif
	if (0 == ret) {
		FUNC_OUT();
		return -ETIMEDOUT;
	} else {
		FUNC_OUT();
		return ret;
	}
}


long pcie_trb_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct pcie_trb_hwinfo *hw = file->private_data;
	int                    ret = 0;
	void __user            *p = (void __user *)arg;

#ifdef QS_PROFILING
	struct timeval         ioctl_St, ioctl_Et;
	long                   usec_elapsed = 0;
#endif

#ifdef QS_PROFILING
	do_gettimeofday(&ioctl_St);
#endif

	FUNC_IN();
	trb_print("%s:Enter cmd=%x\n", __func__, cmd);
	switch (cmd) {
	case IOCTL_PRINT_PCIET_BAR0_SPACE:
		trb_print("IOCTL_PRINT_PCIET_BAR0_SPACE\n");
		if (hw)
			print_bar0_regs(hw);
		break;

	case IOCTL_PCIETRB_REGISTER_LOGGER:
		trb_print("IOCTL_PCIETRB_REGISTER_LOGGER: (%d)\n", cmd);
		ret = pcietrb_register_logger(hw, file);
		break;

	case IOCTL_PCIETRB_UNREGISTER_LOGGER:
		trb_print("IOCTL_PCIETRB_UNREGISTER_LOGGER: (%d)\n", cmd);
		ret = pcietrb_unregister_logger(hw);
		break;

	case IOCTL_PCIETRB_READ_REGISTER_VAL:
		trb_print("IOCTL_PCIETRB_READ_REGISTER_VAL: (%d)\n", cmd);
		ret = pcietrb_read_bar_register(hw, p);
		break;

	case IOCTL_PCIETRB_GET_TRB_DEVICE_TYPE:
		trb_print("IOCTL_PCIETRB_GET_TRB_DEVICE_TYPE: (%d)\n", cmd);
		ret = pcietrb_get_trb_device_type(hw, p);
		break;

#ifdef QS_RCVLIST_UNIT_TEST
	case IOCTL_PCIETRB_GET_RECV_BUF_LIST_CNT:
		trb_print("IOCTL_PCIETRB_GET_RECV_BUF_LIST_CNT: (%d)\n", cmd);
		ret = get_rcv_buff_list_cnt(hw);
		break;
#endif

	case IOCTL_PCIETRB_SET_TIMEOUTS:
		trb_print("IOCTL_PCIETRB_SET_TIMEOUTS: (%d)\n", cmd);
		ret = pcietrb_set_timeouts(hw, file, p);
		break;

	default:
		FUNC_OUT();
		return -ENOTTY;
	}
#ifdef QS_PROFILING
	do_gettimeofday(&ioctl_Et);
	usec_elapsed = USECS_ELAPSED(ioctl_St, ioctl_Et);
	total_ioctl_cnt_usec_elapsed += usec_elapsed;
	ioctl_cnt++;
#endif
	FUNC_OUT();
	return ret;
}


/* function expects hw->io_mutex to be hold by caller */
static int pcietrb_free_queue(struct list_head *q)
{
	struct list_head     *tmp;
	struct list_head     *p;
	struct trb_rx_buffer *rx_buf;

	FUNC_IN();
	trb_print("Enter %s:\n", __func__);
	for (p = q->next; p != q; ) {
		rx_buf = list_entry(p, struct trb_rx_buffer, buff_list);

		kfree(rx_buf->buf);
		tmp = p->next;
		list_del(p);
		kfree(rx_buf);
		p = tmp;
	}
	trb_print("Exit %s:\n", __func__);
	FUNC_OUT();

	return 0;
}


/* function expects hw->io_mutex to be hold by caller */
int pcietrb_free_buffers(struct pcie_trb_hwinfo *hw)
{
	FUNC_IN();
	trb_print("Enter %s:\n", __func__);
	pcietrb_free_queue(&hw->blockio_recv_buff_list);
	trb_userif_free_open_app_list(&hw->trb_uif->open_app_list);
	trb_print("Exit %s:\n", __func__);
	FUNC_OUT();
	return 0;
}


static int pcietrb_register_logger(struct pcie_trb_hwinfo *hw, struct file *file)
{
	int retval;

	if (hw) {
		/* check if logger is running */
		if (0 == hw->is_logger_running) {
			/* Set the TrB Logger running flag */
			hw->is_logger_running = 1;
			hw->logger_file = file;
			retval = 0;
		} else
			return -1;
	} else
		retval = -ENODEV;
	return retval;
}

static int pcietrb_unregister_logger(struct pcie_trb_hwinfo *hw)
{
	int retval;

	if (hw) {
		/* check if logger is running */
		if (1 == hw->is_logger_running) {
			/* Clear the TrB Logger running flag */
			hw->is_logger_running = 0;
			hw->logger_file = NULL;
			retval = 0;
		} else
			return -1;
	} else
		retval = -ENODEV;
	return retval;
}

static int pcietrb_get_trb_device_type(struct pcie_trb_hwinfo *hw, void __user *arg)
{
	int retval = 0;

	trb_print("%s: Enter \n", __func__);

	if (copy_to_user(arg, (void *)&trb_device_type, sizeof(Trb_Device_Type_t)))
		return -EFAULT;

	return retval;
}

static int pcietrb_read_bar_register(struct pcie_trb_hwinfo *hw, void __user *arg)
{
	int                      retval = 0;
	struct pcietrb_ioctl_reg reg;

	trb_print("%s: Enter \n", __func__);
	if (copy_from_user(&reg, arg, sizeof(struct pcietrb_ioctl_reg)))
		return -EFAULT;

	switch (reg.bar_number) {
	case PCIE_TRB_BAR0:
		if (reg.offset > PCIE_TRB_BAR0_MAX_REG_OFFSET)
			return -EINVAL;
		reg.val = pciet_read_0(hw, reg.offset);
		break;

	case PCIE_TRB_BAR2:
#ifndef MURPHY_TBRIDGE
		if (reg.offset > PCIE_TRB_BAR2_MAX_REG_OFFSET)
			return -EINVAL;
		reg.val = pciet_read_2(hw, reg.offset);
#else
		return -EINVAL;
#endif
		break;

	default:
		return -EINVAL;
	}

	if (copy_to_user(arg, (void *)&reg, sizeof(struct pcietrb_ioctl_reg)))
		return -EFAULT;

	trb_print("%s: Exit reg.val = 0x%x\n", __func__, reg.val);
	return retval;
}


static int pcietrb_set_timeouts(struct pcie_trb_hwinfo *hw, struct file *file, void __user *arg)
{
	int                     retval = 0;
	struct pcietrb_timeouts timeouts;

	trb_print("%s: Enter \n", __func__);
	if (copy_from_user(&timeouts, arg, sizeof(struct pcietrb_timeouts)))
		return -EFAULT;

	trb_print("In %s(): write_timeout = %d, drop_packet_timeout = %d, read_timeout = %d\n", __func__, timeouts.write_timeout, timeouts.drop_packet_timeout, timeouts.read_timeout);
	set_trb_timeouts(&hw->trb_uif->open_app_list, file, &timeouts);
	trb_print("%s: Exit \n", __func__);
	return retval;
}


unsigned int pcie_trb_poll(struct file *filp, poll_table *wait)
{
	unsigned int           mask = 0;
	struct pcie_trb_hwinfo *hw;
	unsigned char          subsys_block_src_id  = 0x0;
	int                    cnt = 0x0;
	unsigned char          is_it_for_logger = 0x0;

#ifdef QS_PROFILING
	long                   pw_usec_elapsed;
	static long            pw_total_usec_elapsed = 0x0;
	static long            Pw_cnt = 0x0;
	long                   usec_elapsed = 0;
	static long            total_usec_elapsed = 0x0;
	long                   poll_cnt_usec_elapsed = 0;
	static long            poll_cnt = 0x0;
#endif

	FUNC_IN();
#ifdef QS_PROFILING
	do_gettimeofday(&Pcnt_St);
#endif
	hw = filp->private_data;

	if (hw == NULL) {
		FUNC_OUT();
		return POLLERR;
	}

	/* Get sub-system block source ID */
	subsys_block_src_id = get_trb_subsys_block_src_id(&hw->trb_uif->open_app_list, filp);
	/* Sets either Logger or Application Flag */
	if (hw->logger_file != filp)
		is_it_for_logger = 0x0;
	else
		is_it_for_logger = 0x1;
	cnt = rcv_buff_poll(hw, is_it_for_logger, subsys_block_src_id, filp);
	/* only wait if no data is available */
	if (cnt == 0) {
#ifdef QS_PROFILING
		do_gettimeofday(&PollWait_St);
#endif
		poll_wait(filp, &hw->wait_data, wait);
#ifdef QS_PROFILING
		do_gettimeofday(&PollWait_Et);
		pw_usec_elapsed = USECS_ELAPSED(PollWait_St, PollWait_Et);
		pw_total_usec_elapsed += pw_usec_elapsed;
		Pw_cnt++;
#endif
		cnt = rcv_buff_poll(hw, is_it_for_logger, subsys_block_src_id, filp);
	}

	if (cnt == 0)
		trb_imp_print("In %s(): No data available mask = %d\n", __func__, mask);
	else
		mask |= POLLIN | POLLRDNORM;

	trb_print("Exit %s(): mask = %d\n", __func__, mask);
	if (hw->logger_file != filp)
		trb_imp_print("Exit %s(): mask = %d\n", __func__, mask);

#ifdef QS_PROFILING
	do_gettimeofday(&Pcnt_Et);
	poll_cnt_usec_elapsed = USECS_ELAPSED(Pcnt_St, Pcnt_Et);
	total_poll_cnt_usec_elapsed += poll_cnt_usec_elapsed;
	poll_cnt++;
#endif
	FUNC_OUT();
	return mask;
}


/* Returns the number of transactions read */
static int copy_recv_transactions(struct pcie_trb_hwinfo *hw, struct file *file, void *rcv_buf, unsigned char subsys_block_src_id, struct trb_uif_struct *trb_uif, int num_trb_frames, unsigned char is_it_for_logger)
{
	struct trb_rx_buffer *rx_buf = NULL;
	unsigned int         i = 0x0;
	unsigned int         cnt = 0x0;
	int                  j;
	int                  k;
	int                  txnReceived;
	unsigned char        subsys_block_dst_id;
        unsigned char        subsys_dst_id;
        unsigned char        tag;
        int                  read_filter = 0x0;
        int                  read_filter_rcvd = 0x0;

        read_filter = get_trb_read_filter(&hw->trb_uif->open_app_list, file);
	trb_print("In %s() , num_trb_frames = %d\n", __func__, num_trb_frames);
	read_lock(&hw->rw_lock);
	/* Check whether it is for Logger or Application */
	if (is_it_for_logger == 0x0) {
		list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
			if (rx_buf) {
				txnReceived = rx_buf->txnReceived;
				for (k = 0, j = 0; k < txnReceived; k++) {
                                        /* Sniffer stream should not receive older transactions before it was opened */
                                        if (0 == hw->is_logger_running) {
                                            rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_LOGGER;
                                        }
                                        subsys_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_DST_ID_INDEX)) & 0x0F);
					subsys_block_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_BLOCK_DST_ID_INDEX)) >> 4);
                                        tag = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_TAG_INDEX)) & 0x0F);
                                        read_filter_rcvd = (subsys_dst_id << 8) | (subsys_block_dst_id << 4) | (tag & TRB_TAG_MASK);
                                        /* (Sub-system source ID + Sub-system block source ID + Tag) = (Sub-system destination ID + Sub-system block destination ID + Tag) */
                                        /*
                                           Removed the Tag check to work for raw transactions.
                                           So, with the raw interface, the library user is free to do reads and writes in any order.
                                        */
                                        if (( ( read_filter & 0xFF0 ) == ( read_filter_rcvd & 0xFF0) )
					    &&
					    /* buffer is not yet given to application */
					    (0x0 == ((rx_buf)->isbufserved[k] & TRB_BUF_GIVEN_TO_APPLICATION))
					    ) {
						/* Copy the receive buffer to user mode */
#ifdef APP_16BYTE_READ
						if (copy_to_user((rcv_buf + i), ((u8 *)rx_buf->buf + j), (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN)))
#else
						if (copy_to_user((rcv_buf + i), ((u8 *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN), (MAX_TRB_PACKET_LEN)))
#endif
						{
							trb_imp_print("In %s():copy_to_user failed\n", __func__);
							break; //return -EFAULT;
						}
#ifdef APP_16BYTE_READ
						i += MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN;
#else
						i += MAX_TRB_PACKET_LEN;
#endif
						//block_io->rx_buf_len++;
						//block_io->rx_buf_len = cnt;
						cnt++;

						/* Given this buffer to application */
						rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_APPLICATION;
						rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_LOGGER;
						/* If copied all the transactions ? */
						if (num_trb_frames == cnt)
							//printk("After Copy to user , breaking\n");
							break;
					}
					j += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
				}
				/* If copied all the transactions ? */
				if (num_trb_frames == cnt)
					//printk("After Copy to user , breaking\n");
					break;
			} else
				break;
		}
	} else {
		list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
			if (rx_buf) {
				txnReceived = rx_buf->txnReceived;
				for (k = 0, j = 0; k < txnReceived; k++) {
                                        subsys_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_DST_ID_INDEX)) & 0x0F);
                                        /* For Sniffer: copy only transactions whose destination subsystem is not the TBridge subsystem ID */
                                        if (
                                             ( subsys_dst_id != tbridge_subsys_id )
                                             &&
					     /* buffer is not yet given to logger */
					     (0x0 == ((rx_buf)->isbufserved[k] & TRB_BUF_GIVEN_TO_LOGGER))
					   )
                                           {
						//printk("Before Copy to user \n");
						/* Copy the receive buffer to user mode */
#ifdef APP_16BYTE_READ
						if (copy_to_user((rcv_buf + i), ((u8 *)rx_buf->buf + j), (MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN)))
#else
						if (copy_to_user((rcv_buf + i), ((u8 *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN), (MAX_TRB_PACKET_LEN)))
#endif
						{
							trb_imp_print("In %s():copy_to_user failed\n", __func__);
							break; //return -EFAULT;
						}
#ifdef APP_16BYTE_READ
						i += MAX_TRB_PACKET_LEN + HTTB_TIMESTAMP_LEN;
#else
						i += MAX_TRB_PACKET_LEN;
#endif
						cnt++;
						/* Given this buffer to logger */
						rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_LOGGER;
						rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_APPLICATION;
						/* If copied all the transactions ? */
						if (num_trb_frames == cnt)
							//printk("After Copy to user , breaking\n");
							break;
					}
					j += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
				}
				/* If copied all the transactions ? */
				if (num_trb_frames == cnt)
					//printk("After Copy to user , breaking\n");
					break;
			} else
				break;
		}
	}
	read_unlock(&hw->rw_lock);
	trb_imp_print("In %s(): cnt = %d \n", __func__, cnt);
	return cnt;
}

static int rcv_buff_poll(struct pcie_trb_hwinfo *hw, unsigned char is_it_for_logger, unsigned char subsys_block_src_id, struct file *file)
{
	struct trb_rx_buffer *rx_buf = NULL;
	unsigned int         cnt = 0x0;
	int                  txnReceived;
	int                  i;
	int                  j;
	unsigned char        subsys_block_dst_id;
	int                  k;
        unsigned char        subsys_dst_id;
        unsigned char        tag;
        int                  read_filter = 0x0;
        int                  read_filter_rcvd = 0x0;

        read_filter = get_trb_read_filter(&hw->trb_uif->open_app_list, file);
	read_lock(&hw->rw_lock);
	/* Check whether it is for Logger or Application */
	if (is_it_for_logger == 0x0) {
		list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
			if (rx_buf) {
				txnReceived = (rx_buf)->txnReceived;
				for (i = 0, j = 0; i < txnReceived; i++) {
                                        subsys_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_DST_ID_INDEX)) & 0x0F);
					subsys_block_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_BLOCK_DST_ID_INDEX)) >> 4);
                                        tag = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_TAG_INDEX)) & 0x0F);
                                        read_filter_rcvd = (subsys_dst_id << 8) | (subsys_block_dst_id << 4) | (tag & TRB_TAG_MASK);
                                        if (( ( read_filter & 0xFF0 ) == ( read_filter_rcvd & 0xFF0) )
					    &&
					    /* buffer is not yet given to application */
					    (0x0 == ((rx_buf)->isbufserved[i] & TRB_BUF_GIVEN_TO_APPLICATION))
					) {
						cnt++;
						break;
					}
					j += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
				}
				if (cnt > 0)
					break;
			} else
				break;
		}
        } else {
			list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
				if (rx_buf) {
					txnReceived = (rx_buf)->txnReceived;
				        for (k = 0, j = 0; k < txnReceived; k++) {
                                            subsys_dst_id = ((*((unsigned char *)rx_buf->buf + j + HTTB_TIMESTAMP_LEN + TRB_SUBSYSTEM_DST_ID_INDEX)) & 0x0F);
                                            /* For Sniffer: copy only transactions whose destination subsystem is not the TBridge subsystem ID */
                                            if (
                                                 ( subsys_dst_id != tbridge_subsys_id )
                                                 &&
					         /* buffer is not yet given to logger */
					         (0x0 == ((rx_buf)->isbufserved[k] & TRB_BUF_GIVEN_TO_LOGGER))
					       )
                                               {
							cnt++;
							break;
                                               }
					       j += (HTTB_TIMESTAMP_LEN + MAX_TRB_PACKET_LEN);
				        }
					if (cnt > 0)
					    break;
                                } else {
				    break;
                                }
			}
         }
			trb_imp_print("In %s(): cnt = %d \n", __func__, cnt);
	read_unlock(&hw->rw_lock);
	return cnt;
}

/* Returns the number of transactions read */
static void mark_for_delete_sniffer_transactions(struct pcie_trb_hwinfo *hw, struct file *file)
{
	struct trb_rx_buffer *rx_buf = NULL;
	int                  k;
	int                  txnReceived;

	read_lock(&hw->rw_lock);

        list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
	        if (rx_buf) {
	                txnReceived = rx_buf->txnReceived;
			for (k = 0; k < txnReceived; k++) {
                                rx_buf->isbufserved[k] |= TRB_BUF_GIVEN_TO_LOGGER;
                        }
                }
        }

	read_unlock(&hw->rw_lock);
}

#ifdef QS_RCVLIST_UNIT_TEST
static int get_rcv_buff_list_cnt(struct pcie_trb_hwinfo *hw)
{
	struct trb_rx_buffer *rx_buf = NULL;
	unsigned int         cnt = 0x0;

	read_lock(&hw->rw_lock);
	list_for_each_entry((rx_buf), &hw->blockio_recv_buff_list, buff_list) {
		if (rx_buf)
			cnt++;
		else
			break;
	}
	trb_imp_print("In %s(): rcv_buff_list_cnt = %d \n", __func__, cnt);
	read_unlock(&hw->rw_lock);
	return cnt;
}
#endif
