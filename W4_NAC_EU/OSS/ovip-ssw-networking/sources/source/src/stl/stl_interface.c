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
 *  History:
 *  Date         	Author           		Reason
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include "stl_private.h"
#include <inc/stl_public.h>
#include <inc/rtp_mon.h>
#define MOD_TAG		"STL_INTERFACE"

static unsigned char stl_frame[STL_ONEFRAME];
/****************************************************************************
* Function : void stl_dispatch_data(unsigned char *buf, unsigned int frame_len)
*--------------------------------------------------------------------------
* Description : dispatches the message(located in buf) to a corresponding device
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   :
* 	buf => pointer to the message received from cdc_acm driver
* 	frame_len => the size in bytes of the message
* OUT  :
* 	N/A
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012		: 	 Creation
* 09 jan 2013		:	 The function now just sends the data received
* 						 and doesn't iterate in a while loop
* 12 feb 2014		:	 Removed the frame validation, this is now done inside the parser
***************************************************************************/
void stl_dispatch_data(unsigned char *buf, unsigned int frame_len)
{
	int dispatchStatus;

	dispatchStatus = rtp_dispatch( frame_len,
								   buf,
								   1);
#if defined(CONFIG_ENABLE_SPY)
		rtp_spy_dispatch(frame_len, buf, SPY_RX, SPY_STL);
#endif
}

/****************************************************************************
* Function : stl_encoder
*--------------------------------------------------------------------------
* Description : creates frame and sends it to stl transmit queue
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   :
* 	channel_id => channel corresponding to device;
* 	msg_len => message length;
* 	msg => message to transmit
* OUT  :
* 	>0 => length of sent message;
* 	0 or <0 => no message sent ;
* 	-ENOSPC FIFO is full ;
* 	-ERESTARTSYS system restart request detected
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012		: 	 Creation
* 14.12.2012		:    Removed the code that wrote the message to the transmit queue,
* 						 now the data is written directly to the ACM driver.
***************************************************************************/
int stl_encoder(unsigned int msg_len, char msg[])
{
	int bytes_written = 0, checksum_index = 0;
	unsigned int len = 0, checksum = 0;
	int cpt;

	stl_frame[SOF_INDEX1] = SOF;
	stl_frame[SOF_INDEX2] = SOF;
	stl_frame[STL_LENGTH_INDEX1] = ((msg_len)>>8);
	stl_frame[STL_LENGTH_INDEX2] = (msg_len)&(0xFF);
	memcpy(stl_frame + STL_HEADER_SIZE,msg,msg_len);
	stl_frame[STL_CHANNEL_ID_INDEX] = (msg[0])&(0xBF); // filtering routing bit, which is not to be treated outside of IMX


/******************************/
	for (cpt = STL_LENGTH_INDEX1; cpt < (msg_len + STL_HEADER_SIZE ); cpt++)
			checksum = checksum ^ stl_frame[cpt];
	checksum_index = msg_len + STL_HEADER_SIZE ;
	stl_frame[checksum_index] = checksum;
/******************************/


	len = msg_len;
	len++;//for SOF
	len++;//for SOF
	len++;//for LENGTH1
	len++;//for LENGTH2
	len++;//for CRC

	bytes_written = stl_send_data( stl_frame, len );
	if( bytes_written != len )
	{
		/* if not all bytes were written there was a problem in the USB ACM driver */
	    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_USB_ACM_MESSAGES_LOST);
	    cdbg_err_stl(MOD_TAG, "stl_encoder: cannot write data, expected=%d, wrote=%d", len, bytes_written );
	}
	else
	{
		cdbg_err_stl(MOD_TAG, "stl_encoder: stl_frame len=%d: ",bytes_written);
		for (cpt=0;cpt<len;cpt++)
		{
			cdbg_err_stl(MOD_TAG, "[%d]=0%02x ",cpt,stl_frame[cpt]);
		}
	}

#if defined(CONFIG_ENABLE_SPY)
	rtp_spy_dispatch(len, stl_frame, SPY_TX, SPY_STL);
#endif

	return bytes_written;
}
