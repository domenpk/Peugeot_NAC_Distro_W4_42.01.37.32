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

static struct vuc_data sys_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_SYS_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_SYS_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_SYS_PQLEN,
	.rxbuflen = CONFIG_CONTI_VUCDEV_SYS_BUFLEN,
	.name = "vuc_sys",
	.driver_name = "vuc_rtp",
};

static void sys_vuc_release(struct device *dev)
{
        cdbg_dbg_vuc("VUCBUS", "vuc_sys release");
}

static struct device sys_vuc_dev = {
	.bus = &vuc_bus_type,
	.platform_data = &sys_data,
	.release = sys_vuc_release,
};

int __init sys_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&sys_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&sys_vuc_dev));
	}

	return ret;
}

void sys_vuc_exit(void)
{
	vuc_dev_unregister(&sys_vuc_dev);
}

