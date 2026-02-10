/*
 * Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.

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
/*
 * Linux interface to the event log.
 *
 * The log is presented as text in /proc/driver/card_event_log.
 */

#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <hydra/types.h>

#include "../hif/sdio/card_event_log.h"

#ifdef HYDRA_CARD_DEBUG_EVENT_LOG

static void *card_event_log_start(struct seq_file *s, loff_t *pos)
{
	OS_UNUSED_PARAMETER(s);

	return card_event_log_get_entry(*pos);
}

static void *card_event_log_next(struct seq_file *s, void *v, loff_t *pos)
{
	OS_UNUSED_PARAMETER(s);
	OS_UNUSED_PARAMETER(v);

	(*pos)++;
	return card_event_log_get_entry(*pos);
}

static void card_event_log_stop(struct seq_file *s, void *v)
{
	OS_UNUSED_PARAMETER(s);
	OS_UNUSED_PARAMETER(v);
}

static int card_event_log_show(struct seq_file *s, void *v)
{
	struct card_event_entry *e = v;

	seq_printf(s, "%6u[%7lu.%03lu]: ",
		   e->seq_num, e->time_ms / 1000, e->time_ms % 1000);

	switch (e->type) {
	case CARD_EVENT_INIT:
		seq_printf(s, "init\n");
		break;
	case CARD_EVENT_TEST1:
		seq_printf(s, "CARD_EVENT_TEST1 value=%d\n", e->value);
		break;
	case CARD_EVENT_DEEP_SLEEP:
		seq_printf(s, "deep sleep state %c\n", e->value);
		break;
	case CARD_EVENT_INT_CALL:
		seq_printf(s, "intr callback F%d\n", e->value);
		break;
	case CARD_EVENT_INT_ACK:
		seq_printf(s, "intr ack F%d\n", e->value);
		break;
	case CARD_EVENT_INT_MASK:
		seq_printf(s, "intr mask 0x%02x\n", e->value);
		break;
	case CARD_EVENT_INT_DSR:
		seq_printf(s, "intr dsr F%d\n", e->value);
		break;
	case CARD_EVENT_STATUS_BUF:
		seq_printf(s, "status buffer F%d, head %d, tail %d, non-acked %d\n", e->value, e->data[0], e->data[1], e->data[2]);
		break;
	case CARD_EVENT_STATUS_ENTRY:
		seq_printf(s, "status entry ss %d, type %d\n", e->value, e->data[0]);
		break;
	case CARD_EVENT_RUN_CALL:
		seq_printf(s, "run callback F%d\n", e->value);
		break;
	case CARD_EVENT_IO_REQ:
		seq_printf(s, "io callback F%d, dir %s, status %d\n",
			e->value, (e->data[0] == HYDRA_Q_TO_HOST ? "t-h" : "f-h"), e->data[1]);
		break;
	case CARD_EVENT_IO_BUF:
		seq_printf(s, "io buffer F%d, dir %s, addr %d, len %d, ptr 0x%0x\n",
			e->value, (e->data[0] == HYDRA_Q_TO_HOST ? "t-h" : "f-h"), e->data[1], e->data[2], e->data[3]);
		break;
	case CARD_EVENT_IO_EVENT:
		seq_printf(s, "events 0x%08x, saved 0x%x, run 0x%02x, pending %d\n", e->value, e->data[0], e->data[1], e->data[2]);
		break;
	case CARD_EVENT_PANIC_INFO:
		seq_printf(s, "curator panic info ID 0x%04x, diatribe 0x%04x\n",
			e->value, e->data[0]);
		break;
	case CARD_EVENT_REWIND:
		seq_printf(s, "rewind handle 0x%x\n", e->value);
		break;
	case CARD_EVENT_FREQ:
		seq_printf(s, "bus freq %d\n", e->value);
		break;
	case CARD_EVENT_ACTIVE:
		seq_printf(s, "bus %s\n", e->value ? "active" : "idle");
		break;
	case CARD_EVENT_WAKE:
		seq_printf(s, "sleep %s, count %d\n", (e->value ? "forbid" : "permit"), e->data[0]);
		break;
	case CARD_EVENT_RESET:
		seq_printf(s, "reset\n");
		break;
	case CARD_EVENT_WAKEUP_TIMEOUT:
		seq_printf(s, "wakeup timeout 0x%x 0x%x 0x%x\n", e->value, e->data[0], e->data[1]);
		break;
	case CARD_EVENT_SETUP:
		seq_printf(s, "func F%d %s\n", e->value, (e->data[0] ? "setup" : "shutdown"));
		break;
	}

	/* Display any stored payload data */
	if (card_event_log_has_data(e)) {
		unsigned int i;

		for (i = 0; i < e->data_length; i++) {
			if ((i % 16) == 0)
				seq_printf(s, "                     0x%04X:", i);

			seq_printf(s, " %02X", card_event_log_get_data(e, i));

			if ((i % 16) == 15)
				seq_putc(s, '\n');
		}
		if ((i % 16) != 0)
			seq_putc(s, '\n');
			/* Indicate truncation */
			if (e->real_length > e->data_length)
				seq_printf(s, "                     ...\n");
	}

	return 0;
}

static const struct seq_operations card_event_log_seq_ops = {
	.start = card_event_log_start,
	.next  = card_event_log_next,
	.stop  = card_event_log_stop,
	.show  = card_event_log_show,
};

static int card_event_log_proc_open(struct inode *inode, struct file *file)
{
	int ret;
	OS_UNUSED_PARAMETER(inode);

	ret = seq_open(file, &card_event_log_seq_ops);
	return ret;
}

static const struct file_operations card_event_log_proc_ops = {
	.owner = THIS_MODULE,
	.open  = card_event_log_proc_open,
	.read  = seq_read,
	.llseek = seq_lseek,
	.release = seq_release,
};

#define HYDRA_EVENT_LOG_NAME "driver/hydra_sdio_event_log"

void card_os_event_log_init(void)
{
	struct proc_dir_entry *proc_entry;
	char                  path[32];

	snprintf(path, sizeof(path), HYDRA_EVENT_LOG_NAME);
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0)
	proc_entry = create_proc_entry(path, 0444, NULL);
	if (proc_entry)
		proc_entry->proc_fops = &card_event_log_proc_ops;
#else
	proc_entry = proc_create(path, 0444, NULL,&card_event_log_proc_ops);
#endif
}

void card_os_event_log_deinit(void)
{
	char path[32];

	snprintf(path, sizeof(path), HYDRA_EVENT_LOG_NAME);
	remove_proc_entry(path, NULL);
}

#endif /* #ifdef HYDRA_CARD_DEBUG_EVENT_LOG */
