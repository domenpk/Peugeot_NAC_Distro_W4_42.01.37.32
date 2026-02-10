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

#ifndef _RTP_ENCODER_H
#define _RTP_ENCODER_H

#include <linux/module.h>
#include <linux/wait.h>
#include <inc/rtp.h>
#include <inc/rtp_common.h>
#include <inc/pqmgr.h>

#include "rtp_admin.h"
#include "rtp_parser.h"//EMA20120704
struct rtp_write_s {
	struct rtp_device *rtpdev;
	char buf[CONFIG_CONTI_MAX_PAYLOAD_LENGTH];
};

union rtp_write_plus_u {
	struct rtp_write_s rtp_write_buf;
	char buf[CONFIG_CONTI_MAX_PAYLOAD_LENGTH + sizeof(struct rtp_device *)];
};

void rtp_encoder_init(void);

int rtp_encoder_admin(char frame_type, unsigned char frame_number);
int rtp_encoder_non_admin( char prio, unsigned int msg_len, char msg[]);
char rtp_encoder_get_last_sent_message_channel(void);
void rtp_encoder_set_state(int state);
int rtp_encoder_wait_on_disable(void);
bool rtp_encoder_is_enabled( void );
unsigned long get_nacks_sent(void);

#endif

