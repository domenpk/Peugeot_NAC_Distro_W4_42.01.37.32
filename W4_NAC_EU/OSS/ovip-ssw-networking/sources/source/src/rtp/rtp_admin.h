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

#ifndef _RTP_ADMIN_H
#define _RTP_ADMIN_H

#include <linux/module.h>
#include <linux/sched.h>
#include <linux/workqueue.h>
#include <linux/timer.h>
#include <linux/wait.h>
#include <asm/atomic.h>
#include <inc/rtp_common.h>
#include <inc/conti_config.h>
#include <inc/conti_dbg.h>

#include "rtp_registration.h"
#include "rtp_parser.h"
#include "rtp_encoder.h"


int rtp_admin_init(void);

void rtp_admin_parser(unsigned char afn, unsigned int len, char payload[]);

void rtp_admin_resync(const char *cause);
int rtp_admin_wait_for_ack(void);
int rtp_admin_send_ack(unsigned char ifn, int channel_id);
int rtp_admin_send_nack(int channel_id);

int rtp_admin_check_ifn(unsigned char curr_ifn,int channel_id);
int rtp_admin_get_ofn(void);
void rtp_admin_cleanup(void);
unsigned long get_retries_received(void);
unsigned long get_resyncs(void);
int rtp_admin_get_crc_type(void);
void rtp_admin_set_crc_type(int crc_type_new);

#endif


