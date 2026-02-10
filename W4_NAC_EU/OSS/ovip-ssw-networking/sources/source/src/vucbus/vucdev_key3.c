/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <inc/vuc.h>

/* vuc_dev3 data*/
DEFINE_MUTEX(vuc_key3_count_lock);
static int 	vuc_key3_count = 0;

static struct vuc_data key3_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_KEY3_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_KEY3_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_KEY3_PQLEN,
	.rxbuflen = CONFIG_CONTI_VUCDEV_KEY3_BUFLEN,
	.name = "vuc_key3",
	.driver_name = "vuc_rtp",
};

static void key3_vuc_release(struct device *dev)
{
        cdbg_dbg_vuc("VUCBUS", "vuc_key3 release");
}

static struct device key3_vuc_dev = {
	.bus = &vuc_bus_type,
	.platform_data = &key3_data,
	.release = key3_vuc_release,
};

int __init key3_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&key3_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&key3_vuc_dev));
	}

	return 0;
}

void key3_vuc_exit(void)
{
	vuc_dev_unregister(&key3_vuc_dev);
}


void key3_vuc_inc_instance(void)
{
	mutex_lock(&vuc_key3_count_lock);
	vuc_key3_count ++;
	mutex_unlock(&vuc_key3_count_lock);
	cdbg_dbg_vuc(MOD_TAG, "key3_vuc_inc_instance: %d",vuc_key3_count);
}

void key3_vuc_dec_instance(struct rtp_device *rtpdev_key3)
{
	mutex_lock(&vuc_key3_count_lock);
	if(vuc_key3_count > 0)
	{
		vuc_key3_count--;
	}

	if(vuc_key3_count == 0)
	{
		int fifo_len = 0;
		mb();
		fifo_len = kfifo_len(&(rtpdev_key3->rx.buf.channel_kfifo));
		cdbg_dbg_vuc(MOD_TAG, "vuc_key3 has no instances, clearing %d messages: ", fifo_len);
		down(&(rtpdev_key3->rx.sem));
		shpFlushChannel( rtp_get_msg_pools(), &(rtpdev_key3->rx.buf.channel_kfifo) );
		rtpdev_key3->rx.buf.flag = BUF_EMPTY;
		up(&(rtpdev_key3->rx.sem));
	}
	cdbg_dbg_vuc(MOD_TAG, "key3_vuc_dec_instance: %d",vuc_key3_count);
	mutex_unlock(&vuc_key3_count_lock);
}

bool key3_vuc_get_status(void)
{
	bool result = true;
	mutex_lock(&vuc_key3_count_lock);
	if(vuc_key3_count == 0)
	{
		result = false;
	}
	mutex_unlock(&vuc_key3_count_lock);
	cdbg_dbg_vuc(MOD_TAG, "key3_vuc_get_status: %d",vuc_key3_count);
	return result;
}

