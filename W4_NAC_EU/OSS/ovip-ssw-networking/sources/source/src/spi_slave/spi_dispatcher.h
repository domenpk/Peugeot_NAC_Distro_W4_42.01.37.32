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

#ifndef __SPI_DISPATCHER_H__
#define __SPI_DISPATCHER_H__


#include <linux/types.h>
#include <linux/kthread.h>
#include <linux/spinlock.h>
#include <inc/pqmgr.h>
#include <inc/conti_dbg.h>
#include <inc/conti_config.h>
#include <inc/rtp_common.h>
#include <inc/rtp.h>

void rtp_dispatch_data(unsigned char *msg_buffer, unsigned int msg_size );
#endif
