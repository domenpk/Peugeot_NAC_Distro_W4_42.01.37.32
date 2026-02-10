/*
 * TrB driver - User space interface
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
#include <linux/sched.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/kref.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/version.h>
#include <linux/workqueue.h>
#include <linux/poll.h>
#include <linux/file.h>
#include <linux/cdev.h>
#include <linux/fdtable.h>
#include <linux/fs.h>
#include <linux/delay.h>

#define BOOLEAN bool
#include "hydra/trbapi.h"
#include "quicksilver_ioctls.h"
#include "trb_userspaceif.h"

static int trb_userif_free_app_node(struct list_head *head, struct file *file);
static size_t trb_userif_add_app_node(struct list_head *head, struct file *file, unsigned char subsys_block_src_id, unsigned char tag, int read_filter);
static int trb_userif_mux_send_complete(struct completion *done, int timeout);
static void trb_userif_write_status_cb(void *brdgdrv_ctxt, void *ptr_to_trbbuffer, HYD_STATUS status);
static unsigned char is_read_filter_found(struct file *file, int read_filter, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif);
static unsigned char is_logger_buffeer_found(struct file *file, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif);
static int is_app_waiting_for_this_filter(struct list_head *head, int read_filter);

int trb_userif_open(struct file *file, unsigned int subsys_block_src_id, struct trb_uif_struct *trb_uif)
{
	int                      retval = 0;
	struct trb_open_app_list *open_app_buf;
	HYD_STATUS               hyd_status = TRB_STATUS_GEN_FAILURE;
	size_t                   id_handle;

	if (trb_uif == NULL) {
		retval = -ENODEV;
		goto exit;
	}
	hyd_status = trb_open(&id_handle, trb_uif->trb_device);
	trb_print("After trb_open() hyd_status = %x, trb_user_id = %zx\n", hyd_status, id_handle);

	if (TRB_STATUS_SUCCESS == hyd_status) {
		open_app_buf = kzalloc(sizeof(struct trb_open_app_list), GFP_KERNEL);
		if (!open_app_buf) {
			trb_print("In %s(): cannot allocate buffer\n", __func__);
			retval = -ENOMEM;
			goto exit;
		}
		open_app_buf->file = file;
		open_app_buf->tag = 0x0;
		open_app_buf->id_handle = id_handle;
		open_app_buf->subsys_block_src_id = subsys_block_src_id;
		list_add_tail(&open_app_buf->app_list, &trb_uif->open_app_list);
	} else
		retval = -ENOMEM;
exit:
	return retval;
}

int trb_userif_close(struct file *file, struct trb_uif_struct *trb_uif)
{
	int retval = 0;

	if (trb_uif == NULL) {
		retval = -ENODEV;
		goto exit;
	}

	retval = trb_userif_free_app_node(&trb_uif->open_app_list, file);

exit:
	return retval;
}

/* Frees the application node and Returns the sub system block source id */
static int trb_userif_free_app_node(struct list_head *head, struct file *file)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;
	unsigned int             subsys_block_src_id = TRB_INVALID_SUBSYSTEM_BLOCK_SRC_ID;
	HYD_STATUS               hyd_status = TRB_STATUS_GEN_FAILURE;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);
		tmp = p->next;
		if (file == buf->file) {
			subsys_block_src_id = buf->subsys_block_src_id;
			hyd_status = trb_close(&buf->id_handle);
			trb_print("In %s(): file = %p, id_handle=%zx, hyd_status=%x\n", __func__, file, (buf->id_handle), hyd_status);
			list_del(p);
			kfree(buf);
		}
		p = tmp;
	}
	trb_print("In %s(): subsys_block_src_id = %d\n", __func__, subsys_block_src_id);
	return subsys_block_src_id;
}


static size_t trb_userif_add_app_node(struct list_head *head, struct file *file, unsigned char subsys_block_src_id, unsigned char tag, int read_filter)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;
	size_t                   id_handle = INVALID_TRB_ID_HANDLE;

	trb_print("In %s(): file=%p, srcid=%d, tag=%d, filter=%x\n", __func__, file, subsys_block_src_id, tag, read_filter);
	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		if (file == buf->file) {
			trb_print("In %s(): file = %p\n", __func__, file);
			buf->subsys_block_src_id = subsys_block_src_id;
			buf->tag = tag;
			buf->read_filter = read_filter;
			id_handle = buf->id_handle;
			break;
		}
		tmp = p->next;
		p = tmp;
	}

	return id_handle;
}


unsigned char get_trb_subsys_block_src_id(struct list_head *head, struct file *file)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;
	unsigned char            subsys_block_src_id = TRB_INVALID_SUBSYSTEM_BLOCK_SRC_ID;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		if (file == buf->file) {
			subsys_block_src_id = buf->subsys_block_src_id;
			trb_print("In %s(): subsys_block_src_id = %x\n", __func__, subsys_block_src_id);
			break;
		}
		tmp = p->next;
		p = tmp;
	}

	return subsys_block_src_id;
}


/* It is blocking call , sleeps until MUX calls trb_userif_write_status_cb() */
/* Returns TRB_STATUS_SUCCESS on success; else
 * returns TRB_STATUS_INSUFFICENT_RESOURCE for trb_write_request() failed; els
 * returns TRB_STATUS_GEN_FAILURE for submit failed
 * returns TRB_STATUS_DEVICE_DISCONNECT if the device disconnected */
HYD_STATUS trb_userif_write(struct file *file, unsigned char subsys_src_id, unsigned char subsys_block_src_id, unsigned char tag, void *buf, struct trb_uif_struct *trb_uif)
{
	int          retval = 0x0;
	int          read_filter  = 0x0;
	HYD_STATUS   hyd_status = TRB_STATUS_GEN_FAILURE;
	size_t       id_handle = INVALID_TRB_ID_HANDLE;
	TRB_FRAME_RW trb_frame_rw = { 0 };
	int          timeout = 0x0;

	DECLARE_COMPLETION_ONSTACK(trb_write_done);

	if (trb_uif == NULL)
		return -ENODEV;

	read_filter = (subsys_src_id << 8) | (subsys_block_src_id << 4) | (tag & TRB_TAG_MASK);
	/* Add sub-system block source ID */
	id_handle = trb_userif_add_app_node(&trb_uif->open_app_list, file, subsys_block_src_id, tag, read_filter);
	if (id_handle != INVALID_TRB_ID_HANDLE) {
		//trb_frame_rw.buf = buf;
		trb_frame_rw.pbuffer = (PTRB_BUFF)buf;
		trb_frame_rw.uif_context = &trb_write_done;
		hyd_status = trb_write_request(&id_handle, &trb_frame_rw, (trb_write_status_cb)trb_userif_write_status_cb);
		trb_print("id_handle = %zx, hyd_status = %x\n", id_handle, hyd_status);
		if (TRB_STATUS_SUCCESS == hyd_status) {
			retval = trb_userif_mux_send_complete(&trb_write_done, timeout);
			if (retval) {
				trb_print("%s: error retval = %d \n",
					  __func__, retval);
				hyd_status = TRB_STATUS_GEN_FAILURE;
			} else if (trb_frame_rw.hyd_status != TRB_STATUS_SUCCESS)
				hyd_status = trb_frame_rw.hyd_status;
		}
	} else {
		hyd_status = TRB_STATUS_DEVICE_DISCONNECT;
		trb_print("Error... trb id_handle is NULL \n");
	}

	trb_print("In %s: hyd_status = %x\n", __func__, hyd_status);
	return hyd_status;
}


static int trb_userif_mux_send_complete(struct completion *done, int timeout)
{
	unsigned long expire;
	int           status = -1;

	expire = timeout ? msecs_to_jiffies(timeout) : MAX_SCHEDULE_TIMEOUT;
	if (!wait_for_completion_timeout(done, expire))
		trb_print("%s timed out in %s\n", current->comm, __func__);

	else {
		if (signal_pending(current))
			trb_print("%s: signal pending in %s\n", current->comm, __func__);
		else {
			status = 0;
			trb_print("%s SUCCESS\n", __func__);
		}
	}

	return status;
}

static void trb_userif_write_status_cb(void *brdgdrv_ctxt, void *ptr_to_trbbuffer, HYD_STATUS status)
{
	struct completion *completeit;

	trb_print("In %s() ptr_to_trbbuffer = %p, status = %x \n", __func__, ptr_to_trbbuffer, status);
	if (ptr_to_trbbuffer != NULL && (((TRB_FRAME_RW *)ptr_to_trbbuffer)->uif_context != NULL)) {
		completeit = ((TRB_FRAME_RW *)ptr_to_trbbuffer)->uif_context;
		((TRB_FRAME_RW *)ptr_to_trbbuffer)->hyd_status = status;
		complete(completeit);
	} else
		trb_print("In %s() ptr_to_trbbuffer is NULL \n", __func__);
}


int get_trb_read_filter(struct list_head *head, struct file *file)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;
	int                      read_filter = 0x0;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		if (file == buf->file) {
			read_filter = buf->read_filter;
			break;
		}
		tmp = p->next;
		p = tmp;
	}

	return read_filter;
}


ssize_t trb_userif_read(struct file *file, int read_filter, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif, unsigned char is_it_for_logger, signed long timeout)
{
	int           ret = 0x0;
	unsigned char match_found = 0x0;

	/* If it is not logger */
	if (0x0 == is_it_for_logger) {
		match_found = is_read_filter_found(file, read_filter, buf, trb_uif);
		trb_print("buf;;;=%p, match_found=%d \n", buf, match_found);
		if (match_found == 0x0) {
			set_current_state(TASK_INTERRUPTIBLE);
			schedule_timeout(timeout);
			set_current_state(TASK_RUNNING);
			match_found = is_read_filter_found(file, read_filter, buf, trb_uif);
			if (match_found == 0x0)
				ret = -EAGAIN;
		}
	}
	/* For Logger */
	else {
		match_found = is_logger_buffeer_found(file, buf, trb_uif);
		if (match_found == 0x0) {
			set_current_state(TASK_INTERRUPTIBLE);
			schedule_timeout(timeout);
			set_current_state(TASK_RUNNING);
			match_found = is_logger_buffeer_found(file, buf, trb_uif);
			if (match_found == 0x0)
				ret = -EAGAIN;
		}
	}
	return ret;
}

static unsigned char is_read_filter_found(struct file *file, int read_filter, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif)
{
	unsigned char match_found = 0x0;

	list_for_each_entry((*buf), &trb_uif->recv_buff_list, buff_list) {
		//trb_print("buf->subsys_block_dst_id=%x buf=%p read_filter=%x\n",(*buf)->subsys_block_dst_id,(*buf),(*buf)->read_filter);
		if ((read_filter == (*buf)->read_filter)
		    &&
		    /* buffer is not yet given to application */
		    (0x0 == ((*buf)->is_buf_served & TRB_BUF_GIVEN_TO_APPLICATION))
		    ) {
			match_found = 0x1;
			break;
		}
	}
	return match_found;
}


static unsigned char is_logger_buffeer_found(struct file *file, struct trb_rx_buffer **buf, struct trb_uif_struct *trb_uif)
{
	unsigned char match_found = 0x0;

	list_for_each_entry((*buf), &trb_uif->recv_buff_list, buff_list) {
		if ((TRB_BUFSTAT_READY == (*buf)->status) &&
		    (((*buf)->is_buf_served & TRB_BUF_GIVEN_TO_LOGGER) == 0x0)) {
			match_found = 0x1;
			break;
		}
	}
	return match_found;
}

static int is_app_waiting_for_this_filter(struct list_head *head, int read_filter)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		/* If match found return 1 */
		if (read_filter == buf->read_filter)
			return 1;
		tmp = p->next;
		p = tmp;
	}

	return 0; //filter <-> application match not found
}

void move_the_served_buffer_to_free_list(struct trb_uif_struct *trb_uif, __u8 is_logger_running)
{
	struct trb_rx_buffer *buf = NULL;
	int                  ret = -1;
	struct list_head     *head;
	struct list_head     *tmp;
	struct list_head     *p;
	u8                   is_buf_needs_to_move;

	head = &trb_uif->recv_buff_list;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_rx_buffer, buff_list);
		tmp = p->next;
		ret = -1;
		is_buf_needs_to_move = 0x0;
		if (buf)
			if (TRB_BUFSTAT_READY == buf->status) {
				/* If buffer is not yet given to application */
				if ((buf->is_buf_served & TRB_BUF_GIVEN_TO_APPLICATION) == 0x0)
					/* Check if any application waiting for this buffer */
					ret = is_app_waiting_for_this_filter(&trb_uif->open_app_list, buf->read_filter);

				if (0 == is_logger_running) {
					/* If no match found then move that buffer to free list */
					if ((TRB_BUF_GIVEN_TO_APPLICATION == (buf->is_buf_served & TRB_BUF_GIVEN_TO_APPLICATION)) || (0 == ret))
						is_buf_needs_to_move = 0x1;
				} else {
					if (((TRB_BUF_GIVEN_TO_LOGGER == (buf->is_buf_served & TRB_BUF_GIVEN_TO_LOGGER)) && (0 == ret)) ||
					    ((TRB_BUF_GIVEN_TO_APP_AND_LOGGER == (buf->is_buf_served & TRB_BUF_GIVEN_TO_APP_AND_LOGGER))))
						is_buf_needs_to_move = 0x1;
					/* If only logger is running and buffer is given to logger then move that buffer to free list */
					if ((1 == list_size(&trb_uif->open_app_list)) &&
					    ((TRB_BUF_GIVEN_TO_LOGGER == (buf->is_buf_served & TRB_BUF_GIVEN_TO_LOGGER)))
					    )
						is_buf_needs_to_move = 0x1;
				}

				trb_print("%s:, APP buf=%p, is_buf_served=%d, ret=%d, is_buf_needs_to_move=%d\n", __func__, buf, buf->is_buf_served, ret, is_buf_needs_to_move);
				if (is_buf_needs_to_move) {
					buf->status = TRB_BUFSTAT_AVAILABLE;
					buf->subsys_dst_id = INVALID_SUB_SYS_DST_ID;
					buf->subsys_block_dst_id = INVALID_SUB_SYS_BLOCK_DST_ID;
					buf->read_filter = INVALID_TRB_READ_FILTER;
					buf->is_buf_served = 0x0;
					list_move_tail(&buf->buff_list, &trb_uif->free_buff_list);
					break;
				}
			}
		p = tmp;
	}
}


int trb_userif_free_open_app_list(struct list_head *head)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;

	for (p = head->next; p != head; ) {
		trb_print("In trb_userif_free_open_app_list\n");
		buf = list_entry(p, struct trb_open_app_list, app_list);

		tmp = p->next;
		list_del(p);
		kfree(buf);
		p = tmp;
	}

	return 0;
}

uint list_size(struct list_head *list)
{
	struct list_head *tmp;
	uint             count = 0;

	if (list_empty(list))
		return 0;

	list_for_each(tmp, list) {
		count++;
	}

	return count;
}

void get_trb_timeouts(struct list_head *head, struct file *file, struct pcietrb_timeouts *timeouts)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		if (buf != NULL) {
			if (file == buf->file) {
				timeouts->write_timeout = buf->qs_timeouts.write_timeout;
				timeouts->drop_packet_timeout = buf->qs_timeouts.drop_packet_timeout;
				timeouts->read_timeout = buf->qs_timeouts.read_timeout;
				break;
			}
			tmp = p->next;
			p = tmp;
		} else
			break;
	}
}

void set_trb_timeouts(struct list_head *head, struct file *file, struct pcietrb_timeouts *timeouts)
{
	struct list_head         *tmp;
	struct list_head         *p;
	struct trb_open_app_list *buf;

	for (p = head->next; p != head; ) {
		buf = list_entry(p, struct trb_open_app_list, app_list);

		if (buf != NULL) {
			if (file == buf->file) {
				buf->qs_timeouts.write_timeout = timeouts->write_timeout;
				buf->qs_timeouts.drop_packet_timeout = timeouts->drop_packet_timeout;
				buf->qs_timeouts.read_timeout = timeouts->read_timeout;
				break;
			}
			tmp = p->next;
			p = tmp;
		} else
			break;
	}
}
