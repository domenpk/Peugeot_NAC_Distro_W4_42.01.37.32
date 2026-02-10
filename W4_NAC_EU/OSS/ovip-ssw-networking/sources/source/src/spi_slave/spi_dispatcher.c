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

#include "spi_dispatcher.h"
#include <inc/rtp_mon.h>
#include <inc/perf_rb.h>

void rtp_dispatch_data(unsigned char *msg_buffer, unsigned int msg_size )
{
	int pqmgrRet;
	pqmgrRet = pqmgr_write(	rtp_get_receive_group(),
						rtp_priority_generation( msg_buffer[RTP_FRAME_FC_INDEX],
											 	 msg_buffer[RTP_FRAME_CHNLID_INDEX]),
							msg_buffer,
							msg_size,
							true );
	timestamp_rb_update(msg_buffer,msg_size,_PQMGR_RECEIVE_WRITE_STEP);
	if (pqmgrRet != msg_size) {
	    /* we should have a print here for error cases */
#ifndef RTP_MON_REMOVED
	    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_RECEIVE_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
	}

}


