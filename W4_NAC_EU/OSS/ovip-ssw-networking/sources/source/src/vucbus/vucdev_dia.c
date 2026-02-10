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

static struct vuc_data dia_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_DIA_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_DIA_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_DIA_PQLEN,
	.rxbuflen = CONFIG_CONTI_VUCDEV_DIA_BUFLEN,
	.name = "vuc_dia",
	.driver_name = "vuc_rtp",
};

static void dia_vuc_release(struct device *dev)
{
    cdbg_dbg_vuc("VUCBUS", "vuc_dia release");
}

static struct device dia_vuc_dev = {
	.bus = &vuc_bus_type,	
	//.driver_data = &dia_data,
	.platform_data = &dia_data,
	.release = dia_vuc_release,
};

int __init dia_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&dia_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&dia_vuc_dev));
	}

	return ret;
}

void dia_vuc_exit(void)
{
	vuc_dev_unregister(&dia_vuc_dev);
}

