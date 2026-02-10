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

#include <linux/kmod_tracing.h>
#include <inc/distrib_public.h>
#include "distrib_private.h"

#include <inc/stl_public.h>

#define RTP_DIRECTION 1
#define STL_DIRECTION 0

/****************************************************************************
* Function : distrib_init
*--------------------------------------------------------------------------
* Description : launches RTP and STL initialisers
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   : void
* OUT  : to be confirmed
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012		: 	 Creation
***************************************************************************/
int distrib_init(void)
{
	int retrtp, retval = 0;
	retrtp = rtp_init();
	if (retrtp < 0) {
	    kmod_trace(KERN_WARNING "VUCBUS - Distrib rtp init failed !");
        printk(KERN_WARNING "VUCBUS - Distrib rtp init failed !");
	    retval = retrtp;
	}
	/*
	else {
	    retstl = stl_init();
	    if (retstl < 0) {
	        kmod_trace(KERN_WARNING "VUCBUS - Distrib stl init failed !");
            printk(KERN_WARNING "VUCBUS - Distrib stl init failed !");
	        retval = retstl;
	    }
	}*/
	kmod_trace(KERN_WARNING "VUCBUS - [PR:4739] Distrib STL init disabled !");    
	return retval;
}

/****************************************************************************
* Function : distrib_down
*--------------------------------------------------------------------------
* Description : function writing message from vuc to lower levels (RTP or STL).
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   : vucdata => device information; buff => message to use as payload; count => size of message
* OUT  : 0 => no message sent ; -ENOSPC FIFO is full ; -ERESTARTSYS system restart request detected
*--------------------------------------------------------------------------
* 	Date        	:    History
* 29 aug 2012		: 	 Creation
***************************************************************************/
int distrib_down(struct vuc_data *vucdata, const char *buff, int len, bool blocking )
{
	int retval = 0;
	if( choose_distribution(buff) == RTP_DIRECTION )
	{
		retval = (len > CONFIG_CONTI_RTP_MAX_PAYLOAD_LENGTH)? 0:len;
		if (retval==0)
			return retval;
		retval = rtp_write( (unsigned char *)buff, len, blocking );
	}
	else
	{
		kmod_trace(KERN_WARNING "VUCBUS - [PR:4739] distrib_down stl_write:: STL init disabled !");
		/* PR:MRNEVSgp#4739 */
		/* retval = stl_write( (unsigned char *)buff, len, blocking ); */
		retval = len;
	}
	return retval;
}

/****************************************************************************
* Function : distrib_up
*--------------------------------------------------------------------------
* Description : just a plug to rtp_read
*     			written when foreseeing possible future evolutions regards to RTP/STL
* --------------------------------------------------------------------------
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012		: 	 Creation
***************************************************************************/
int distrib_up(struct rtp_device *rtpdev, char *buf, unsigned int len, bool blocking)
{
	return rtp_read(rtpdev, buf, len, blocking);
}

/****************************************************************************
* Function : choose_distribution
*--------------------------------------------------------------------------
* Description : function for identifying destination of data
*     			returns choice between RTP/STL
* --------------------------------------------------------------------------
* IN   : vucdata => device information
* OUT  : RTP_DIRECTION ; STL_DIRECTION
*--------------------------------------------------------------------------
* 	Date        	:    History
* 29 aug 2012		: 	 Creation
***************************************************************************/
int choose_distribution(const char *buff)
{
	/* toggle_dest=1 ==> RTP_DIRECTION
	 * toggle_dest=0 ==> STL_DIRECTION
	 * In order to define the destination of the current frame,
	 * the application uses the second bit of the Channel ID byte:
	 * -	Value “1”: frame to be sent on SPI (VUC-RTP)
	 * -	Value “0”: frame to be sent on USB (RAP-J2-STL)
	 */
	#if 0
	return STL_DIRECTION;
	#endif
	return ((buff[/*STL_CHANNEL_ID_INDEX*/0]&0x40)==0x40)? RTP_DIRECTION:STL_DIRECTION;
}
