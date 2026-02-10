/*
 *       Copyright (c) Continental AG and subsidiaries 2015.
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

#ifndef _RTP_COMMON_H
#define _RTP_COMMON_H


#define SUCCESS             0
#define FAIL                -1

#define ENABLE              1
#define DISABLE             0

#define BUF_EMPTY           0
#define BUF_FILLED          1



#define RTP_ADMIN_PROT_ID   0x00
#define RTP_GET_REALCHNLID 	0x7F

/* #define FRAME_NO_BYTE       1 */
#define FRAME_CONTROL_BYTE       1
#define PROT_ID_BYTE        1
#define PAYLOAD_LEN_BYTE    1
#define CHECKSUM_BYTE       1

#define MAX_FN		    31

enum RTP_ACK_TYPE
{
    TIMEOUT     = -1,
    NOK         = 0,
    OK          = 1
};

enum FRAME_INDEX {
    RTP_SOF_INDEX           = 0,
    RTP_FRAME_INDEX         = 2,
    RTP_LENGTH_INDEX        = 3, /* computed as protocol_id + payload */
    RTP_CHANNEL_ID_INDEX       = 4, 
    RTP_PAYLOAD_INDEX       = 5,
    RTP_ADMIN_PAYLOAD_INDEX       = 4
};


enum ADMIN_FRAME {
    RTP_SYNC_FRAME         = 0x00,
    RTP_ACK_FRAME          = 0x01,
    RTP_NACK_FRAME         = 0x02,
};
enum ADMIN_FRAME_OVIP {
    RTP_SYNC_FRAME_OVIP         = 0x03,/* 0x00, //EMA20120503 OVIP customization */
    RTP_ACK_FRAME_OVIP          = 0x01,/* 0x01, //EMA20120503 OVIP customization */
    RTP_NACK_FRAME_OVIP         = 0x02,/* 0x02, //EMA20120503 OVIP customization */
    RTP_UDATA_FRAME_OVIP        = 0x00 /* EMA20120503 OVIP customization */

};

#define SPY_RX 1
#define SPY_TX 0
#define SPY_RTP 1
#define SPY_STL 0
#endif

