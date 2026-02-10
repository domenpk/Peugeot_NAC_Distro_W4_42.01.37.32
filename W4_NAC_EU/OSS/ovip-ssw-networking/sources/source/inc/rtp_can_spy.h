#ifndef _RTP_CAN_SPY_H_
#define _RTP_CAN_SPY_H_ 1
/*
 * Copyright (c) Continental AG and subsidiaries 2015.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

extern int rtp_canspy_init( bool useStaticBuffer );
extern int rtp_canspy_push_message( const char *data, const int length, const char isRxData );
extern int rtp_canspy_pop_message( const char *data, const int length, const bool isUserBuffer );
extern void rtp_canspy_deinit( void );
#endif /* _RTP_CAN_SPY_H_  */

