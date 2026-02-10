/*
 *       Copyright (c) Continental AG and subsidiaries 2012.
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

#ifndef _DISTRIB_PUBLIC_H
#define _DISTRIB_PUBLIC_H

#include <inc/vuc.h>
#include <inc/rtp.h>
int distrib_init(void);
int distrib_up(struct rtp_device *rtpdev, char *buf, unsigned int len, bool blocking);
int distrib_down(struct vuc_data *vucdata, const char *buff, int len, bool blocking );

#endif
