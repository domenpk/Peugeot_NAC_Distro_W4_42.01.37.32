/*
 *       Copyright (c) Continental AG and subsidiaries 2010.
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

static struct vuc_data swl_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_SWL_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_SWL_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_SWL_PQLEN,
	.rxbuflen = CONFIG_CONTI_VUCDEV_SWL_BUFLEN,
	.name = "vuc_swl",
	.driver_name = "vuc_rtp",
};



static void swl_vuc_release(struct device *dev)
{
    cdbg_dbg_vuc("VUCBUS", "vuc_swl release");
}

static struct device swl_vuc_dev = {
	.bus = &vuc_bus_type,	
	//.driver_data = &swl_data,
	.platform_data = &swl_data,
	.release = swl_vuc_release,
};

int __init swl_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&swl_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&swl_vuc_dev));
	}

	return ret;
}

void swl_vuc_exit(void)
{
	vuc_dev_unregister(&swl_vuc_dev);
}

