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

 /**
 *  History:
 *  Date         	Author           		Reason
 *  26.06.2014		Cosmin Vrinceanu		Removed creation of different instances of VUC_CAN device (OvipRbt#15986)
 */

#include <linux/kmod_tracing.h>
#include "rtp_encoder.h"
#include "inc/rtp_mon.h"

#include <linux/rtc.h>
#include <inc/latency_rb.h>

#define MOD_TAG		"RTP_ENCODER"
#define RTPE_TAG	"rtp_e:"
#define RTPE_D        KERN_DEBUG RTPE_TAG
#define RTPE_I        KERN_INFO RTPE_TAG
#define RTPE_W        KERN_WARNING RTPE_TAG
#define RTPE_E        KERN_ERR RTPE_TAG

static struct semaphore sem_admin_write;
static struct semaphore sem_nonadmin_write;
static struct semaphore sem_admin;
static struct semaphore sem_nonadmin;
static struct semaphore sem_nonadmin_plus;
static atomic_t encoder_state = ATOMIC_INIT(DISABLE);
static char rtp_encoder_buf_admin[RTP_ONEFRAME];
static char rtp_encoder_buf_nonadmin[RTP_ONEFRAME];
static int count_retry=0;
static int rtp_encoder(char rtp_encoder_buf[], char channel_id, unsigned int msg_len, char msg[], char fn, char prio);
static int rtp_internal_encoder_admin(char rtp_encoder_buf[], char channel_id, char fn, char prio);
//static int is_admin_frame;
static unsigned long mytime=0;//EMA20120709
static unsigned long retry_frames_sent=0;
static unsigned long nack_frames_sent=0;

static bool rtp_encoder_check_state( void );
static atomic_t last_sent_message_channel = ATOMIC_INIT(0);

DECLARE_WAIT_QUEUE_HEAD(wait_q_nonadmin);

#ifdef LATENCY_RB
#define RTP_ENCODER_NODE_NAME		"RTP_ENCODER"
#define RTP_ENCODER_EVENT_COUNT 13
static char *g_rtp_encoder_event_table[RTP_ENCODER_EVENT_COUNT] =
{
	"RTP_ENCODER_ADMIN_START",
	"RTP_ENCODER_ADMIN_WROTE",
	"RTP_ENCODER_ADMIN_SPY_DISPATCH",
	"RTP_ENCODER_NONADMIN_STOP",
	"RTP_ENCODER_NONADMIN_WROTE_1",
	"RTP_ENCODER_NONADMIN_SPY_DISPATCH_1",
	"RTP_ENCODER_NONADMIN_WRITE",
	"RTP_ENCODER_NONADMIN_WROTE_2",
	"RTP_ENCODER_NONADMIN_SPY_DISPATCH_2",
	"RTP_ENCODER_NONADMIN_CANSPY_DISPATCH",
	"RTP_ENCODER_NONADMIN_WAIT_FINISHED",
	"RTP_ENCODER_WAIT_DISABLE",
	"RTP_ENCODER_WAITED_DISABLE"
};

typedef enum
{
	RTP_ENCODER_ADMIN_START = 0,
	RTP_ENCODER_ADMIN_WROTE,
	RTP_ENCODER_ADMIN_SPY_DISPATCH,
	RTP_ENCODER_NONADMIN_STOP,
	RTP_ENCODER_NONADMIN_WROTE_1,
	RTP_ENCODER_NONADMIN_SPY_DISPATCH_1,
	RTP_ENCODER_NONADMIN_WRITE,
	RTP_ENCODER_NONADMIN_WROTE_2,
	RTP_ENCODER_NONADMIN_SPY_DISPATCH_2,
	RTP_ENCODER_NONADMIN_CANSPY_DISPATCH,
	RTP_ENCODER_NONADMIN_WAIT_FINISHED,
	RTP_ENCODER_WAIT_DISABLE,
	RTP_ENCODER_WAITED_DISABLE
}RTP_ENCODER_EVENT;

static int g_rtp_encoder_event_node = -1;
#endif

void rtp_encoder_init(void)
{
#ifdef LATENCY_RB
	g_rtp_encoder_event_node = latency_rb_add_node(RTP_ENCODER_EVENT_COUNT,RTP_ENCODER_NODE_NAME,g_rtp_encoder_event_table);
#endif
	sema_init(&sem_admin_write,1);
	sema_init(&sem_nonadmin_write,1);
	sema_init(&sem_admin,1);
	sema_init(&sem_nonadmin,1);
	sema_init(&sem_nonadmin_plus,1);
	rtp_parser_set_state(DISABLE);
}

char rtp_encoder_get_last_sent_message_channel(void)
{
    return (char)atomic_read(&last_sent_message_channel);
}

int rtp_encoder_get_crc(unsigned int len, char msg[], char rtp_frame_no, char rtp_frame_length)
{
	int tmp_crc_type,i;
	unsigned int checksum = 0;

	tmp_crc_type = rtp_admin_get_crc_type();
	if (XOR_CRC == tmp_crc_type)
	{
		for (i = 0; i < len; i++)
		{
			checksum = checksum ^ msg[i];
		}
		checksum = checksum ^ rtp_frame_no ^ rtp_frame_length;
	}
	else
	{
		if (SUM_CRC == tmp_crc_type)
		{
			for (i = 0; i < len; i++)
			{
				checksum += msg[i];
			}
			checksum = checksum + rtp_frame_no + rtp_frame_length;
			checksum = ApplyTag(checksum);
		}
	}
	return checksum;
}

int rtp_encoder_admin(char frame_type, unsigned char frame_number)
{
	int retValue = 0;
        //char clean_fn = msg[0]*32+fn;
        //is_admin_frame=1;
        cdbg_dbg_rtp_enc(MOD_TAG, "encoder admin ! fn is : 0%02x\n",fn);
        if (frame_type == RTP_NACK_FRAME_OVIP) nack_frames_sent++;
        down(&sem_admin);
        /*if (msg[0]==RTP_SYNC_FRAME_OVIP)
        {
            clean_fn = (char)(RTP_SYNC_FRAME_OVIP*32+fn);

            cdbg_dbg_rtp_enc(MOD_TAG, "----- clean_fn 0%02x when fn is : 0%02x \n",clean_fn, fn);

        }
        else
        {
            clean_fn = (char)(msg[0]*32+fn);
        }*/

        retValue = rtp_internal_encoder_admin(rtp_encoder_buf_admin, frame_type, frame_number, RTP_ADMIN_PRIO);//EMA20120503 OVIP customization
	up(&sem_admin);

	return retValue;
}

int rtp_encoder_non_admin( char prio, unsigned int msg_len, char msg[])
{
	int bytes_written = 0;
	unsigned char ofn;
	
	down(&sem_nonadmin_plus);

	if (atomic_read( &encoder_state ) == ENABLE)
	{
		ofn = rtp_admin_get_ofn();
                // 3 byte is FType + Fnumber, but for non admin frame, Ftype == User data == 0x00 then ofn == Fnumber
		//bytes_written = rtp_encoder(rtp_encoder_buf_nonadmin, prot_id, msg_len, msg, ofn, prio);//EMA20120709
		bytes_written = rtp_encoder(rtp_encoder_buf_nonadmin, RTP_UDATA_FRAME_OVIP, msg_len, msg, ofn, prio);
	}
	else
	{
		bytes_written = -ECOMM;
	}

	up(&sem_nonadmin_plus);
	
	return bytes_written;

}

static int rtp_internal_encoder_admin(char rtp_encoder_buf[], char channel_id, char fn, char prio)
{
    unsigned int len = 0, bytes_written = 0;
    int write_ret;

#ifdef LATENCY_RB
	latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_ADMIN_START);
#endif
    len =   SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE + CHECKSUM_BYTE; /* no other user data */


    rtp_encoder_buf[RTP_SOF_INDEX] = SOF;
    rtp_encoder_buf[RTP_SOF_INDEX + 1] = SOF;
    rtp_encoder_buf[RTP_FRAME_INDEX]=(channel_id<<5) + fn;
    cdbg_dbg_rtp_enc(MOD_TAG, "rtp_encoder_buf[RTP_FRAME_INDEX]=0%02x\n",rtp_encoder_buf[RTP_FRAME_INDEX]);
    rtp_encoder_buf[RTP_LENGTH_INDEX] = 0; /* no user data */


    cdbg_dbg_rtp_enc(MOD_TAG, "rtp_encoder_buf[RTP_LENGTH_INDEX]=0%02x\n",rtp_encoder_buf[RTP_LENGTH_INDEX]);
    if ((RTP_SYNC_FRAME_OVIP == channel_id) && (NOTSET_CRC == rtp_admin_get_crc_type()))
    {
    	rtp_encoder_buf[RTP_ADMIN_PAYLOAD_INDEX] = rtp_encoder_buf[RTP_FRAME_INDEX];
    	write_ret = pqmgr_write( rtp_get_transmit_group(), prio, rtp_encoder_buf, len, true );
    	rtp_encoder_buf[RTP_ADMIN_PAYLOAD_INDEX] = ApplyTag(rtp_encoder_buf[RTP_FRAME_INDEX]);
    	write_ret += pqmgr_write( rtp_get_transmit_group(), prio, rtp_encoder_buf, len, true );
    	rtp_admin_set_sending_sync(true);
    	bytes_written = write_ret;
    }
    else
    {
    	if(XOR_CRC == rtp_admin_get_crc_type())
    	{
    	    rtp_encoder_buf[RTP_ADMIN_PAYLOAD_INDEX] = rtp_encoder_buf[RTP_FRAME_INDEX];
    	}
    	else
    	{
        	if(SUM_CRC == rtp_admin_get_crc_type())
        	{
        	    rtp_encoder_buf[RTP_ADMIN_PAYLOAD_INDEX] = ApplyTag(rtp_encoder_buf[RTP_FRAME_INDEX]);
        	}
    	}

    	cdbg_dbg_rtp_enc(MOD_TAG, "Information used to create this frame : \n");
    	cdbg_dbg_rtp_enc(MOD_TAG, "channel_id %d, msg_len %d, fn 0%02x, prio 0%02x, checksum 0%02x \n",channel_id, msg_len, fn, prio, checksum);
#ifdef CONFIG_CONTI_DEBUG_DBG_RTP_ENC
    	cdbg_buffer_parser(MOD_TAG,"rtp_encoder_buf", rtp_encoder_buf, 0 , checksum_index);
#endif

    	write_ret = pqmgr_write( rtp_get_transmit_group(), prio, rtp_encoder_buf, len, true );
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_ADMIN_WROTE);
#endif
    	if(write_ret == len)
    	{
    	    bytes_written = len;

    	    if( RTP_SYNC_FRAME_OVIP == channel_id )
    	    {
    	        //we set a flag that a sync frame was sent
    	        //we need to do this so as not to write a new sync frame(in rtp_admin_process_sync_work) if the previous one was not sent yet

    	        rtp_admin_set_sending_sync(true);
    	    }
#if defined(CONFIG_ENABLE_SPY)
    	    rtp_spy_dispatch(len, rtp_encoder_buf, SPY_TX, SPY_RTP);
#endif
#ifdef LATENCY_RB
	    latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_ADMIN_SPY_DISPATCH);
#endif
    	}
    	else
    	{
#ifndef RTP_MON_REMOVED
    	    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_TRANS_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
    	}
    }
    return bytes_written;
}
static int rtp_encoder(char rtp_encoder_buf[], char channel_id, unsigned int msg_len, char msg[], char fn, char prio)
{
	int bytes_written = 0, checksum_index = 0, timeout_limit = 0, nack_limit = 0, wait_ack = OK;
	unsigned int overhead = 0, len = 0, checksum = 0;

	struct timespec ts;

#ifdef LATENCY_RB
	latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_STOP);
#endif
	overhead =   SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE + CHECKSUM_BYTE;

	len = overhead + msg_len;

	rtp_encoder_buf[RTP_SOF_INDEX] = SOF;
	rtp_encoder_buf[RTP_SOF_INDEX + 1] = SOF;

	rtp_encoder_buf[RTP_FRAME_INDEX]=(channel_id<<5) + fn;
	cdbg_dbg_rtp_enc(MOD_TAG, "rtp_encoder_buf[RTP_FRAME_INDEX]=0%02x\n",rtp_encoder_buf[RTP_FRAME_INDEX]);

	if ((channel_id == RTP_SYNC_FRAME_OVIP)||(channel_id == RTP_ACK_FRAME_OVIP)||(channel_id == RTP_NACK_FRAME_OVIP))//EMA20120706
	{
		rtp_encoder_buf[RTP_LENGTH_INDEX] = msg_len;
		cdbg_dbg_rtp_enc(MOD_TAG, "rtp_encoder_buf[RTP_LENGTH_INDEX]=0%02x\n",rtp_encoder_buf[RTP_LENGTH_INDEX]);
	}
	else
	{
		rtp_encoder_buf[RTP_LENGTH_INDEX] = msg_len;
		memcpy(rtp_encoder_buf + RTP_CHANNEL_ID_INDEX, msg, msg_len);
	}

	if ((channel_id == RTP_SYNC_FRAME_OVIP)||(channel_id == RTP_ACK_FRAME_OVIP)||(channel_id == RTP_NACK_FRAME_OVIP))//EMA20120706
	{
		checksum = rtp_encoder_get_crc(msg_len, msg, rtp_encoder_buf[RTP_FRAME_INDEX], rtp_encoder_buf[RTP_LENGTH_INDEX]);
		checksum_index = RTP_ADMIN_PAYLOAD_INDEX + rtp_encoder_buf[RTP_LENGTH_INDEX];//EMA20120703

		rtp_encoder_buf[checksum_index] = checksum;

		cdbg_dbg_rtp_enc(MOD_TAG, "Information used to create this frame : \n");
		cdbg_dbg_rtp_enc(MOD_TAG, "channel_id %d, msg_len %d, fn 0%02x, prio 0%02x, checksum 0%02x \n",channel_id, msg_len, fn, prio, checksum);

		bytes_written = pqmgr_write( rtp_get_transmit_group(), prio, rtp_encoder_buf, len, true );
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_WROTE_1);
#endif
		if( bytes_written == len )
		{
			getnstimeofday(&ts);
			mytime=ts.tv_nsec/1000000-mytime;//EMA20120709 delta time in milliseconds
			cdbg_dbg_rtp_enc(MOD_TAG, "[%s]:[%u]:successfully sent frame to pqmgr. Time since previous sync : %d ms\n",__func__,__LINE__,mytime);
			if( RTP_SYNC_FRAME_OVIP == channel_id )
			{
				//we set a flag that a sync frame was sent
				//we need to do this so as not to write a new sync frame(in rtp_admin_process_sync_work) if the previous one was not sent yet

				rtp_admin_set_sending_sync(true);
			}
#if defined(CONFIG_ENABLE_SPY)
			//send the data to the vuc_spy device
			rtp_spy_dispatch(len, rtp_encoder_buf, SPY_TX, SPY_RTP);
#endif
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_SPY_DISPATCH_1);
#endif
		}
		else
		{
#ifndef RTP_MON_REMOVED
		    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_TRANS_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
		}
	}
	else
	{
		checksum_index = RTP_CHANNEL_ID_INDEX + rtp_encoder_buf[RTP_LENGTH_INDEX];//EMA20120703
        checksum = rtp_encoder_get_crc(msg_len, msg, rtp_encoder_buf[RTP_FRAME_INDEX], rtp_encoder_buf[RTP_LENGTH_INDEX]);
		rtp_encoder_buf[checksum_index] = checksum;

		if (1==getdispatchFailFlag())
		{
			cdbg_dbg_rtp_enc(MOD_TAG, "[%s]:[%u]: RTP USERDATA: This is frame as seen by RTP :\n",__func__,__LINE__);
			cdbg_buffer_parser(MOD_TAG,"rtp_encoder_buf", rtp_encoder_buf, 0 , checksum_index);
			cdbg_dbg_rtp_enc(MOD_TAG, "Information used to create this frame : \n");
			cdbg_dbg_rtp_enc(MOD_TAG, "channel_id %d, msg_len %d, fn 0%02x, prio 0%02x, checksum 0%02x \n",channel_id, msg_len, fn, prio, checksum);
			cdbg_buffer_parser(MOD_TAG,"msg", msg, 0 , sizeof(msg)/sizeof(char)-1);
		}

		do
		{
		    int real_channel_id = rtp_encoder_buf[RTP_CHANNEL_ID_INDEX] & RTP_GET_REALCHNLID;
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_WRITE);
#endif
			bytes_written = pqmgr_write( rtp_get_transmit_group(), prio, rtp_encoder_buf, len, true );
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_WROTE_2);
#endif
			if( bytes_written == len )
			{
			    if (OK == wait_ack) {/* first time */
			        rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_SENT ,real_channel_id);
			    }
			    else {
			        rtp_mon_increment_channel_indicator(RTP_CHAN_IND_RETRY_SENT ,real_channel_id);
			        /*rtp_spy_dump("SOC sent retry");*/
			    }
                atomic_set(&last_sent_message_channel, real_channel_id);
				bytes_written = len;
#if defined(CONFIG_ENABLE_SPY)
				rtp_spy_dispatch(len, rtp_encoder_buf, SPY_TX, SPY_RTP);
#endif
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_SPY_DISPATCH_2);
#endif
				//collect only the CAN messages and send them to the circular buffer
				if( real_channel_id == CONFIG_CONTI_VUCDEV_CAN_PROTID )
				{
					rtp_canspy_dispatch(len, rtp_encoder_buf, SPY_TX );
#ifdef LATENCY_RB
					latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_CANSPY_DISPATCH);
#endif
				}
			}
			else {
#ifndef RTP_MON_REMOVED
			    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_TRANS_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
			}

			wait_ack = rtp_admin_wait_for_ack(); //EMA20120426 was -->OK;<-- for test
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_NONADMIN_WAIT_FINISHED);
#endif
			if (wait_ack == TIMEOUT) 
			{
				retry_frames_sent++;
				timeout_limit++;
				count_retry++;
				kmod_trace(RTPE_E"timeout, retry_frames = %d, timeout_limit = %d, count_retry = %d\n",retry_frames_sent,timeout_limit,count_retry);
			}
			else if (wait_ack == NOK)
			{
				nack_limit++;
				kmod_trace(RTPE_E"NOK, nack_limit = %d\n",nack_limit);
			}
			/* In case the re-sync occurs, there will be no ACK
			 * received. Thus it needs to stop the loop.
			 */
			if (atomic_read( &encoder_state ) == DISABLE)
			{
				kmod_trace(RTPE_I"encoder disabled,exiting loop\n");
				cdbg_info(MOD_TAG, "rtp_encoder exit due to state DISABLE");
				bytes_written = 0;
				break;
			}
			if ((timeout_limit > CONFIG_RTP_FRAME_RETRIES) || (nack_limit == CONFIG_RTP_NACK_RETRIES))
			{
				kmod_trace(RTPE_E"Retries exceed. timeout_limit = %d, nack_limit = %d", timeout_limit, nack_limit);
				rtp_mon_increment_indicator(RTP_INDICATOR_RESYNC_TRIGGERED);
				rtp_admin_resync("SoC");
				bytes_written = 0;
				break;
			}
		} while ((wait_ack == NOK) || (wait_ack == TIMEOUT));

	}

	return bytes_written;
}


void rtp_encoder_set_state(int state)
{
	atomic_set( &encoder_state, state );

	if (atomic_read( &encoder_state ) == ENABLE)
	{
		mb();
		wake_up(&wait_q_nonadmin);
	}
}

bool rtp_encoder_is_enabled( void )
{
	return( atomic_read( &encoder_state ) == ENABLE );
}

static bool rtp_encoder_check_state( void )
{
	bool ret_value = false;

	mb();
	if( atomic_read( &encoder_state ) == ENABLE )
	{
		ret_value = true;
	}

	return ret_value;
}
int rtp_encoder_wait_on_disable(void)
{
	int ret = 0;
#ifdef LATENCY_RB
	latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_WAIT_DISABLE);
#endif
	do
	{
		ret = wait_event_interruptible_timeout( wait_q_nonadmin,
												rtp_encoder_check_state() == true,
												msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
		if( ret == -ERESTARTSYS)
		{
			break;
		}
	}while( ret <= 0 );
#ifdef LATENCY_RB
	latency_rb_mark_event(g_rtp_encoder_event_node, RTP_ENCODER_WAITED_DISABLE);
#endif
	return ret;
}

unsigned long get_nacks_sent(void)
{
	return nack_frames_sent;
}

unsigned long get_retries_sent(void)
{
	return retry_frames_sent;
}

