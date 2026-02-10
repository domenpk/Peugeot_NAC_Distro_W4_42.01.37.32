/*
 *       Copyright (c) Continental AG and subsidiaries 2013.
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
 *  28.04.2016      	Sergiu Leu 			CR:MRNEVSgp#21359 set relevant timestamp: current_ms in rtp_canspy_push_message
 */

#include <linux/kmod_tracing.h>
#include <linux/module.h>
#include <inc/rtp.h>
#include <inc/rtp_common.h>
#include <inc/circular_buffer.h>
#include <inc/rtp_can_spy.h>
#include <asm/uaccess.h>
#include <pub/ICanSpy.h>


#define SET_RXDATA			0x80			//Bit Mask to use the direction bit as an RX, TX indicator
#define SET_TXDATA  		0x7F			//Bit Mask to use the direction bit as an RX, TX indicator

static char	g_isCircularBufferActivated = 0;		//flag that is checked to determine if the circular buffer is activated
static struct circ_buf g_canMessages;
static char g_canCircularBuffer[CIRC_BUFFER_FULL_SIZE];

static DEFINE_SEMAPHORE(event_mutex);

/*! \fn int rtp_canspy_init( bool useStaticBuffer )
    \brief Initializes the canspy mechanism
    \param[in] useStaticBuffer if true a static buffer will be used, if false memory from the heap will be allocated
    \retval -1 in case of error, >0 in case of success
*/
int rtp_canspy_init( bool useStaticBuffer )
{
	int ret = 1;

	if( false == useStaticBuffer )
	{
		ret = circ_buffer_init_use_heap_buffer( &g_canMessages, CIRC_BUFFER_MAX_ENTRIES, CIRC_BUFFER_ENTRY_SIZE );
	}
	else
	{
		ret = circ_buffer_init_use_static_buffer( &g_canMessages, CIRC_BUFFER_MAX_ENTRIES, CIRC_BUFFER_ENTRY_SIZE, g_canCircularBuffer );
	}

	if( ret > 0 )
	{
		g_isCircularBufferActivated = 1;
	}
	else
	{
		memset(&g_canMessages, 0, sizeof(g_canMessages));
	}
	return ret;
}

/*! \fn void rtp_canspy_deinit( void )
    \brief De-Initializes the canspy mechanism
    \param[in] useStaticBuffer if true a static buffer will be used, if false memory from the heap will be allocated
    \retval NONE
*/
void rtp_canspy_deinit( void )
{
	circ_buffer_deinit( &g_canMessages );
	g_isCircularBufferActivated = 0;
}

/*! \fn int rtp_canspy_push_message( const char *data, const int length, const char isRxData )
    \brief 	Adds a new message to thr circular buffer,
    		if the buffer is full the oldest message will be removed to make space for the new one
    \param[in] data Buffer holding the RTP message(stripped of the RTP overhead)
    \param[in] length The length in bytes of the data buffer(without the RTP overhead)
    \param[in] isRxData Flag to specify the direction of the RTP packet
    \retval -1 in case of error, >0 in case of success
*/
int rtp_canspy_push_message( const char *data, const int length, const char isRxData )
{
	int ret = 1;
	struct canmsg_entry canMsg;

	if( NULL == data || length <= 0 || length > MAXIMUM_CAN_MESSAGE_SIZE )
	{
		ret = -EINVAL;
	}
	else if( 0 == g_isCircularBufferActivated )
	{
		ret = -EPERM;
	}
	else if( 1 == g_canMessages.onGoingRead )
	{
		//something is wrong, there is an ongoing read,and someone tried to make a write
	    kmod_trace(KERN_ERR"rtp_canspy_push_message: There is an ongoing read, ignoring write!\n");
		ret = -EIO;
	}
	else
	{
		unsigned int current_ms;
		current_ms = jiffies_to_msecs(jiffies - INITIAL_JIFFIES);
		canMsg.payloadLength = length;
		canMsg.msgTimestamp = current_ms;
		memcpy( canMsg.data, data, length );

		if( 1 == isRxData )
		{
			canMsg.data[0] |= SET_RXDATA;		//the direction bit will be used to show the direction of the packet
												//(bit 1 inside the first byte of the payload)
		}
		else
		{
			canMsg.data[0] &= SET_TXDATA;		//the direction bit will be used to show the direction of the packet
												//(bit 1 inside the first byte of the payload)
		}
		down(&event_mutex);
		ret = circ_buffer_push_message( &g_canMessages, (char*)&canMsg, CIRC_BUFFER_ENTRY_SIZE );
		up(&event_mutex);
	}
	return ret;
}

/*! \fn int rtp_canspy_pop_message( const char *data, const int length, const bool isUserBuffer )
    \brief 	Copies all the entries in the circular buffer in the caller supplied buffer
    \param[out] data Buffer in which all the entries from the circular buffer will be copied
    \param[in] length The length in bytes of the data buffer(must be equal or greater
    				  than the size of the circular buffer plus the size for the index at the start of the buffer
    				  (CIRC_BUFFER_ENTRY_SIZE * CIRC_BUFFER_MAX_ENTRIES + SIZE_OF_ENTRY_COUNT) )
    \param[in] isUserBuffer Flag used to decide if to use copy_to_user or memcpy
    \retval -1 in case of error, >0 in case of success
*/
int rtp_canspy_pop_message( const char *data, const int length, const bool isUserBuffer )
{
	int ret = 1;
	int circRet = 1;
	int nrOfEntriesInsideBuffer = 0;
	int offsetToWrite = SIZE_OF_ENTRY_COUNT;

	if( ( NULL == data ) || ( length < ( CIRC_BUFFER_ENTRY_SIZE * CIRC_BUFFER_MAX_ENTRIES + SIZE_OF_ENTRY_COUNT ) ) )
	{
		ret = -EINVAL;
	}
	else if( 0 == g_isCircularBufferActivated )
	{
		ret = -EPERM;
	}
	else
	{
		down(&event_mutex);
		do
		{
			circRet = circ_buffer_pop_message( &g_canMessages, (char*)(data + offsetToWrite), CIRC_BUFFER_ENTRY_SIZE, isUserBuffer );
			if( circRet > 0 )
			{
				nrOfEntriesInsideBuffer++;
				offsetToWrite += CIRC_BUFFER_ENTRY_SIZE;
			}
			else if( -ENOENT == circRet )
			{
				//no more entries inside the buffer
				//write the total number of entries read and return
				if( false == isUserBuffer )
				{
					memcpy( (void*)data, &nrOfEntriesInsideBuffer, SIZE_OF_ENTRY_COUNT);
				}
				else
				{
					unsigned long copyRet;
					copyRet = copy_to_user((void*)data,&nrOfEntriesInsideBuffer, SIZE_OF_ENTRY_COUNT);
					if( copyRet > 0 )
					{
					    kmod_trace(KERN_ERR"rtp_can_spy: copy to user returned bigger than zero: %lu\n", copyRet );
						circRet = -1;
						ret = -1;
					}
				}

				if( ret != -1 )
				{
					ret = (nrOfEntriesInsideBuffer * CIRC_BUFFER_ENTRY_SIZE) + SIZE_OF_ENTRY_COUNT;
				}

			}
			else
			{
				ret = circRet;
			}
		}while( circRet > 0 );
		up(&event_mutex);
	}
	return ret;
}
