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

/**
 * History:
 *  Date         	Author           		Reason
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 */

#ifndef _STL_PRIVATE_H
#define _STL_PRIVATE_H

#include <linux/module.h>
#include <linux/sched.h>
#include <inc/pqmgr.h>
#include <linux/kthread.h>
#include <inc/rtp.h>
#include <inc/rtp_common.h>
#include <linux/delay.h>
#include "../rtp/rtp_admin.h"

void stl_dispatch_data(unsigned char *buf, unsigned int frame_len);
int stl_write_thread(void *data);
int stl_encoder(unsigned int msg_len, char msg[]);
struct pqmgr_zone *pqmgr_get_stl_pretx_zone(void);
int stl_send_data( unsigned char *databuf, int bufferLength );
int stl_receive_thread(void *data);
#endif
