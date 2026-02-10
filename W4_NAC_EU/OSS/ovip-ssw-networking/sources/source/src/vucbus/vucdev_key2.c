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

/* vuc_dev2 data*/
DEFINE_MUTEX(vuc_key2_count_lock);
static int 	vuc_key2_count = 0;

static struct vuc_data key2_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_KEY2_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_KEY2_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_KEY2_PQLEN,
	.rxbuflen = CONFIG_CONTI_VUCDEV_KEY2_BUFLEN,
	.name = "vuc_key2",
	.driver_name = "vuc_rtp",
};

static void key2_vuc_release(struct device *dev)
{
        cdbg_dbg_vuc("VUCBUS", "vuc_key2 release");
}

static struct device key2_vuc_dev = {
	.bus = &vuc_bus_type,
	.platform_data = &key2_data,
	.release = key2_vuc_release,
};

int __init key2_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&key2_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&key2_vuc_dev));
	}

	return 0;
}

void key2_vuc_exit(void)
{
	vuc_dev_unregister(&key2_vuc_dev);
}


void key2_vuc_inc_instance(void)
{
	mutex_lock(&vuc_key2_count_lock);
	vuc_key2_count ++;
	mutex_unlock(&vuc_key2_count_lock);
	cdbg_dbg_vuc(MOD_TAG, "key2_vuc_inc_instance: %d",vuc_key2_count);
}

void key2_vuc_dec_instance(struct rtp_device *rtpdev_key2)
{
	mutex_lock(&vuc_key2_count_lock);
	if(vuc_key2_count > 0)
	{
		vuc_key2_count--;
	}

	if(vuc_key2_count == 0)
	{
		int fifo_len = 0;
		mb();
		fifo_len = kfifo_len(&(rtpdev_key2->rx.buf.channel_kfifo));
		cdbg_dbg_vuc(MOD_TAG, "vuc_key2 has no instances, clearing %d messages: ", fifo_len);
		down(&(rtpdev_key2->rx.sem));
		shpFlushChannel( rtp_get_msg_pools(), &(rtpdev_key2->rx.buf.channel_kfifo) );
		rtpdev_key2->rx.buf.flag = BUF_EMPTY;
		up(&(rtpdev_key2->rx.sem));
	}
	cdbg_dbg_vuc(MOD_TAG, "key2_vuc_dec_instance: %d",vuc_key3_count);
	mutex_unlock(&vuc_key2_count_lock);
}

bool key2_vuc_get_status(void)
{
	bool result = true;
	mutex_lock(&vuc_key2_count_lock);
	if(vuc_key2_count == 0)
	{
		result = false;
	}
	mutex_unlock(&vuc_key2_count_lock);
	cdbg_dbg_vuc(MOD_TAG, "key3_vuc_get_status: %d",vuc_key2_count);
	return result;
}

