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

#define IDENT_DATA_LEN 2 //for identification-> is the frame received or transmitted, is it coming from RTP or STL?
#define RX_BUFLEN (((STL_ONEFRAME > RTP_ONEFRAME)? STL_ONEFRAME:RTP_ONEFRAME) + IDENT_DATA_LEN)*2 // to fit two STL frames

static struct vuc_data spy_data = {
	.channel_id = CONFIG_CONTI_VUCDEV_SPY_PROTID,
	.prio = CONFIG_CONTI_VUCDEV_SPY_PRIO,
	.pq_len = CONFIG_CONTI_VUCDEV_SPY_PQLEN,
	.rxbuflen = RX_BUFLEN, 
	.name = "vuc_spy",
	.driver_name = "vuc_rtp",
};



static void spy_vuc_release(struct device *dev)
{
    cdbg_dbg_vuc("VUCBUS", "vuc_spy release");
}

static struct device spy_vuc_dev = {
	.bus = &vuc_bus_type,
	.platform_data = &spy_data,
	.release = spy_vuc_release,
};

int __init spy_vuc_init(void)
{
	int ret;

	ret = vuc_dev_register(&spy_vuc_dev);
	if (ret) {
		cdbg_notice("VUCBUS", "Unable to register %s", dev_name(&spy_vuc_dev));
	}

	return ret;
}

void spy_vuc_exit(void)
{
	vuc_dev_unregister(&spy_vuc_dev);
}
