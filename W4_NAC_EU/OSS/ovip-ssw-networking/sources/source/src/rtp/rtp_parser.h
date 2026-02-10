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

#ifndef _RTP_PARSER_H
#define _RTP_PARSER_H

#include <linux/module.h>
#include <linux/slab.h>
#include <inc/pqmgr.h>
#include <inc/rtp_common.h>

#include "rtp_admin.h"
#include "rtp_dispatcher.h"

void rtp_parser_init(void);
int rtp_parser(void *data);
void rtp_parser_set_state(int state);
void rtp_parser_cleanup(void);
int getdispatchFailFlag(void);//EMA20120704 debug
unsigned long get_frames_received(void);
unsigned long get_nacks_received(void);

#endif

