/*
 * Linux interface to the SDIO event log.
 *
 * The log is presented as text in /proc/driver/slot%d_event_log.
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
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <sdioemb/cspi.h>
#include "../core/sdio_internal.h"

#ifdef SDIOEMB_DEBUG_EVENT_LOG

static void *sdio_event_log_start(struct seq_file *s, loff_t *pos)
{
	struct sdioemb_slot *slot = s->private;

	return sdio_event_log_get_entry(slot, *pos);
}

static void *sdio_event_log_next(struct seq_file *s, void *v, loff_t *pos)
{
	struct sdioemb_slot *slot = s->private;
	OS_UNUSED_PARAMETER(v);

	(*pos)++;
	return sdio_event_log_get_entry(slot, *pos);
}

static void sdio_event_log_stop(struct seq_file *s, void *v)
{
	OS_UNUSED_PARAMETER(s);
	OS_UNUSED_PARAMETER(v);
}

static int sdio_event_log_show(struct seq_file *s, void *v)
{
	struct sdio_event_entry *e = v;

	seq_printf(s, "%6u[%7lu.%03lu]: ",
		   e->seq_num, e->time_ms / 1000, e->time_ms % 1000);

	switch (e->type) {
	case SDIOEMB_EVENT_CMD:
		if (e->cmd.flags & SDIOEMB_CMD_FLAG_CSPI)
			seq_printf(s, "CSPI cmd:%02x addr: %06x %s: %04x status: %02x resp: %02x\n",
				   e->cmd.cspi.cmd, e->cmd.cspi.addr,
				   e->cmd.cspi.cmd & CSPI_BURST ? "len" : "val", e->cmd.cspi.val,
				   e->cmd.status, e->cmd.cspi.response);
		else
			seq_printf(s, "CMD%02u arg: %08x stat: %02x resp: %08x\n",
				   e->cmd.sdio.cmd, e->cmd.sdio.arg, e->cmd.status, e->cmd.sdio.response.r1);

#if SDIOEMB_DEBUG_DATA_BUFFER_LEN > 0
		if (e->cmd.data.total_length > 0) {
			unsigned int i;

			for (i = 0; i < e->cmd.data.length; i++) {
				if ((i % 16) == 0)
					seq_printf(s, "                     0x%04X:", i);

				seq_printf(s, " %02X", sdio_event_log_get_data(e, i));

				if ((i % 16) == 15)
					seq_putc(s, '\n');
			}
			if ((i % 16) != 0)
				seq_putc(s, '\n');
			if (e->cmd.data.total_length > e->cmd.data.length)
				seq_printf(s, "                     ...\n");
		}
#endif
		break;
	case SDIOEMB_EVENT_CARD_INT:
		seq_printf(s, "card interrupt: %02x\n", e->functions);
		break;
	case SDIOEMB_EVENT_INT_ACKED:
		seq_printf(s, "card interrupt acked: %02x\n", e->functions);
		break;
	case SDIOEMB_EVENT_POWER_ON:
		seq_printf(s, "power on\n");
		break;
	case SDIOEMB_EVENT_POWER_OFF:
		seq_printf(s, "power off\n");
		break;
	case SDIOEMB_EVENT_RESET:
		seq_printf(s, "hard reset\n");
		break;
	case SDIOEMB_EVENT_CLOCK_FREQ:
		seq_printf(s, "clock frequency request: %d kHz\n", e->val / 1000);
		break;
	case SDIOEMB_EVENT_CLOCK_FREQ_SET:
		seq_printf(s, "clock frequency set: %d kHz\n", e->val / 1000);
		break;
        case SDIOEMB_EVENT_EXECUTE_TUNING_REQ:
                seq_printf(s, "clock tuning request, current clock: %d kHz\n", e->val / 1000);
                break;
	}

	return 0;
}

static const struct seq_operations sdio_event_log_seq_ops = {
	.start = sdio_event_log_start,
	.next  = sdio_event_log_next,
	.stop  = sdio_event_log_stop,
	.show  = sdio_event_log_show,
};

static int sdio_event_log_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	ret = seq_open(file, &sdio_event_log_seq_ops);
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0)
	if (!ret)
		((struct seq_file *)file->private_data)->private = PDE(inode)->data;
#else
	if (!ret)
		((struct seq_file *)file->private_data)->private = PDE_DATA(inode);
#endif
	return ret;
}

static const struct file_operations sdio_event_log_proc_ops = {
	.owner = THIS_MODULE,
	.open  = sdio_event_log_proc_open,
	.read  = seq_read,
	.llseek = seq_lseek,
	.release = seq_release,
};

void sdio_os_event_log_init(struct sdioemb_slot *slot)
{
	struct proc_dir_entry *proc_entry;
	char                  path[32];

	snprintf(path, sizeof(path), "driver/slot%d_event_log", slot->priv->id);

#if LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0)
	proc_entry = create_proc_entry(path, 0444, NULL);
	if (proc_entry) {
		proc_entry->data = slot;
		proc_entry->proc_fops = &sdio_event_log_proc_ops;
	}
#else
	proc_entry = proc_create_data(path,0444,NULL,&sdio_event_log_proc_ops,slot);
#endif
}

void sdio_os_event_log_deinit(struct sdioemb_slot *slot)
{
	char path[32];

	snprintf(path, sizeof(path), "driver/slot%d_event_log", slot->priv->id);
	remove_proc_entry(path, NULL);
}

#endif /* #ifdef SDIOEMB_DEBUG_EVENT_LOG */
