/*
 *  LVDS Driver Wave1_5 : Can Gateway
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *   Changes History:
 *   Date              Author                     Reason
 *   13.09.2013        Andrei Zanoaga             first version
 *   18.10.2013        Andrei Zanoaga             added gateway state tracing & size dynamic change
 *   03.02.2014        Andrei Zanoaga             updated gw macros
 *   07.11.2014        Olivia Popa                Merge on WAVE1_5 from SOP2
 */

/* functionality */

#ifndef __LVDS_GATEWAY__
#define __LVDS_GATEWAY__

#define GATE_VERSION                   0x0U

#define UPSTREAM_MAX_FRAME_SIZE        251U
#define UPSTREAM_MAX_DATA_SIZE         244U
#define UPSTREAM_MAX_MSG_SIZE          (0x10U * UPSTREAM_MAX_DATA_SIZE)
#define UPSTREAM_MIN_MSG_SIZE          7

#define LVDS_GATEWAY_MESSAGE                0x01U    /*  VUC -> SOC  */
#define LVDS_GATEWAY_RESPONSE               0x02U    /*  SOC -> SOC  */

#define DIAG_RESPONSE_DISABLED              0x01U
#define DIAG_RESPONSE_DISABLED_CAN_LVDS     0x01U
#define DIAG_RESPONSE_DISABLED_LVDS_CAN     0x02U


#define LVDS_GATEWAY_CHANNEL_ID             0x4FU
#define LVDS_GATEWAY_READY_MSGSIZE          (sizeof(int))
#define LVDS_GATEWAY_READY_TOTALSIZE        ( LVDS_GATEWAY_READY_MSGSIZE+2 )
#define LVDS_GATEWAY_CFRAME_LFRAME          0U
#define LVDS_GATEWAY_KNOWN_CAN_ID_REQUEST   0x0743U      /* OVIP_SE_IRD_0171_MessagesCatalog.docx */
#define LVDS_GATEWAY_KNOWN_CAN_ID_RESPONSE  0x0643U
#define LVDS_GATEWAY_MAX_SEGMENT_NO         0x0FU

/* errors */

#define GATE_ERR_INVALID_PARAMS             -1
#define GATE_ERR_MISSING_UPSTREAM_NET       -2
#define GATE_ERR_READ_VUC_SINGLE            -3      /* unexpected vuc single frame*/
#define GATE_ERR_RDSEGM                     -4
#define GATE_ERR_UNKNOWN_OPCODE             -5
#define GATE_ERR_BAD_FRAME                  -6
#define GATE_ERR_RTP_READ_ERR_SINGLE        -7      /* error on reading from RTP on first frame */
#define GATE_ERR_RTP_READ_ERR_CONSEC        -8      /* error on reading from RTP on consecutive frame */
#define GATE_ERR_READ_VUC_CONSEC            -9      /* unexpected vuc consecutive frame*/
#define GATE_ERR_WRITE_RTP                  -10
#define GATE_ERR_READ_VUC_OVERFLOW          -11
#define GATE_ERR_UNEXPECTED_CAN_ID          -12
#define GATE_ERR_MSG_SIZE_TOO_LARGE         -13
#define GATE_ERR_ICC_INVALID_PARAMS         -14
#define GATE_ERR_ICC_MISSING_UPSTREAM_NET   -15
#define GATE_ERR_ICC_READ_VUC_SINGLE        -16     /* unexpected vuc single frame*/
#define GATE_ERR_ICC_RDSEGM                 -17
#define GATE_ERR_ICC_UNKNOWN_OPCODE         -18
#define GATE_ERR_ICC_BAD_FRAME              -19
#define GATE_ERR_ICC_READ_ERR_SINGLE        -20     /* error on reading from ICC on first frame */
#define GATE_ERR_ICC_READ_ERR_CONSEC        -21      /* error on reading from ICC on consecutive frame */
#define GATE_ERR_ICC_READ_VUC_CONSEC        -22      /* unexpected vuc consecutive frame*/
#define GATE_ERR_ICC_WRITE                  -23
#define GATE_ERR_ICC_READ_VUC_OVERFLOW      -24
#define GATE_ERR_ICC_UNEXPECTED_CAN_ID      -25
#define GATE_ERR_ICC_MSG_SIZE_TOO_LARGE     -26

void lvds_gateway_init(struct work_struct *work);
void lvds_gateway_destroy(void);
void SetGatewayState(bool Enabled);
int   GetGatewayState(void);
int SetGatewayMaxMsgSize(unsigned long newSize);
int GetGatewayMaxMsgSize(void);
void SetGatewayFilter(const GATEWAY_FILTER* Filter);
struct socket* GetIncDiagSocket (void);

typedef enum
{
GW_SEND_READY = 0,
GW_STOPPED,
GW_WAIT_ON_RTP,
GW_SEND_LVDS,
GW_WAIT_LVDS,
GW_SEND_RTP,
GW_INVALID
}eGW_STATE;

#endif

