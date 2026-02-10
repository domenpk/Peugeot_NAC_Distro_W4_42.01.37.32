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

#ifndef VUC_H
#define VUC_H

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/types.h>
#include <inc/rtp.h>
#include <inc/conti_dbg.h>
#include <inc/conti_config.h>

struct vuc_data {
	unsigned char prio;
	unsigned int pq_len;
	const char *name;
	const char *driver_name;

	/* Private elements */
	struct device *class_dev;
	struct cdev chr_dev;
	int minor;

	/* Used for RTP device */
	unsigned char channel_id;
	unsigned int rxbuflen;
	struct rtp_device *rtpdev;	
};

extern struct bus_type vuc_bus_type;
extern int vuc_dev_register(struct device *dev);
extern void vuc_dev_unregister(struct device *dev);

int  vuc_init(void);
void vuc_exit(void);

int  aud_vuc_init(void);
void aud_vuc_exit(void);

int  blu_vuc_init(void);
void blu_vuc_exit(void);

int  can_vuc_init(void);
void can_vuc_exit(void);

int  canspy_vuc_init(void);
void canspy_vuc_exit(void);

int  dab_vuc_init(void);
void dab_vuc_exit(void);

int  dabserv_vuc_init(void);
void dabserv_vuc_exit(void);

int  dia_vuc_init(void);
void dia_vuc_exit(void);

int  ecnr_vuc_init(void);
void ecnr_vuc_exit(void);

int  err_vuc_init(void);
void err_vuc_exit(void);

int  key_vuc_init(void);
void key_vuc_exit(void);
void key_vuc_inc_instance(void);
void key_vuc_dec_instance(struct rtp_device*);
bool key_vuc_get_status(void);

int  key2_vuc_init(void);
void key2_vuc_exit(void);
void key2_vuc_inc_instance(void);
void key2_vuc_dec_instance(struct rtp_device*);
bool key2_vuc_get_status(void);

int  key3_vuc_init(void);
void key3_vuc_exit(void);
void key3_vuc_inc_instance(void);
void key3_vuc_dec_instance(struct rtp_device*);
bool key3_vuc_get_status(void);

int  lvds_vuc_init(void);
void lvds_vuc_exit(void);

int  pro_vuc_init(void);
void pro_vuc_exit(void);

int  rad_vuc_init(void);
void rad_vuc_exit(void);

int  sel_vuc_init(void);
void sel_vuc_exit(void);

int  spy_vuc_init(void);
void spy_vuc_exit(void);

int  swl_vuc_init(void);
void swl_vuc_exit(void);

int  sys_vuc_init(void);
void sys_vuc_exit(void);

int  test_vuc_init(void);
void test_vuc_exit(void);

int  pers_vuc_init(void);
void pers_vuc_exit(void);

int  tra_vuc_init(void);
void tra_vuc_exit(void);

int  amp_vuc_init(void);
void amp_vuc_exit(void);
int  usbvbus_vuc_init(void);
void usbvbus_vuc_exit(void);

int  lcev_vuc_init(void);
void lcev_vuc_exit(void);

int  engsnd_vuc_init(void);
void engsnd_vuc_exit(void);

#endif
