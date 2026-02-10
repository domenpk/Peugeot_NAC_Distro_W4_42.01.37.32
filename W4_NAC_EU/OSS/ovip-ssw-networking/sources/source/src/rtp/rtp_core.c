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
 *  22.06.2016      Sergiu Leu              Add vuc_key3 (MRNEVSgp#24792)
 *  30.08.2014      George Nechifor         Removed spy special handling
 *  26.06.2014		Cosmin Vrinceanu		Removed creation of different instances of VUC_CAN device (OvipRbt#15986)
 *  01.04.2013		Marian Postevca			Implementation of canspy
 *  22.01.2013		Marian Postevca			Moved the call to copy_to_user inside rtp_read, no extra step.
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include <linux/kmod_tracing.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <inc/pqmgr.h>
#include <linux/kthread.h>
#include <inc/rtp.h>
#include <inc/rtp_common.h>
#include <inc/rtp_can_spy.h>
#include <linux/delay.h>
#include <inc/sharedpool.h>
#include <linux/kfifo.h>
#include <linux/uaccess.h>
#include <inc/rtp_mon.h>
#include "rtp_admin.h"
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <inc/latency_rb.h>

#define MOD_TAG		"RTP_CORE"
#define MASK_DESTINATION_BIT			0xBF
#define SET_PROTID_BITS					0xC0
#define CHANNEL_ID_MASK					0x3F

#define	RTP_BIG_POOL_MESSAGE_COUNT			32
#define	RTP_SMALL_POOL_MESSAGE_COUNT		16
#define	CLIENT_MSG_POOL_BUFFER_SIZE		(32*1024)

static struct pqmgr_group *g_receive_group = NULL;
static struct pqmgr_group *g_transmit_group = NULL;
static struct pqmgr_group *g_pre_transmit_group = NULL;

struct task_struct *rtp_write_ts;
static struct timer_list boot_time_in_sec;

static SHARED_POOL_MAP	g_client_msg_pool;
static unsigned char g_client_msg_pool_buffer[CLIENT_MSG_POOL_BUFFER_SIZE];	/* WARNING if you change the pool size, the message number in each pool must be reevaluated */

static void increment_second(long unsigned);
static int rtp_create_group( struct pqmgr_group **pq_group, const char *rtp_group_name );
int rtp_write_thread(void *data);


static unsigned long userdata_frames_sent=0;
static unsigned long time_since_boot=0;
static bool rtp_client_data_is_avail( struct rtp_device *rtpdev );

#ifdef LATENCY_RB
#define RTP_CORE_NODE_NAME		"RTP_CORE"
#define RTP_CORE_EVENT_COUNT 5
static char *g_rtp_core_event_table[RTP_CORE_EVENT_COUNT] =
{
	"RTP_CORE_WRITE_DATA",
	"RTP_CORE_WROTE_DATA",
	"RTP_CORE_SLEEP",
	"RTP_CORE_WOKEUP",
	"RTP_CORE_ENCODED"
};

typedef enum
{
	RTP_CORE_WRITE_DATA = 0,
	RTP_CORE_WROTE_DATA,
	RTP_CORE_SLEEP,
	RTP_CORE_WOKEUP,
	RTP_CORE_ENCODED
}RTP_PARSER_EVENT;

int g_rtp_core_event_node = -1;
#endif

SHARED_POOL_MAP *rtp_get_msg_pools( void )
{
	return &g_client_msg_pool;
}

static int rtp_create_group( struct pqmgr_group **pq_group, const char *rtp_group_name )
{
	int ret_val = -1;
	int queue_ret = 0;

	*pq_group = pqmgr_create_group_dynamic(PQMGR_SHARED_POOL_SIZE, rtp_group_name, rtp_group_name );
	if( *pq_group != NULL )
	{
		queue_ret = pqmgr_add_queue_to_group(*pq_group,RTP_ADMIN_PRIO,CONFIG_CONTI_QUEUE_SIZE);
		if( queue_ret >= 0 )
		{
			queue_ret = pqmgr_add_queue_to_group(*pq_group,PQMGR_HIGH_PRIO,CONFIG_CONTI_QUEUE_SIZE);
			if( queue_ret >= 0 )
			{
				queue_ret = pqmgr_add_queue_to_group(*pq_group,PQMGR_STRD_PRIO,CONFIG_CONTI_QUEUE_SIZE);
			}
		}
		if( queue_ret < 0 )
		{
			pqmgr_remove_group(pq_group);
		}
		else
		{
			ret_val = 0;
		}
	}
	return ret_val;
}

static bool rtp_client_data_is_avail( struct rtp_device *rtpdev )
{
	bool ret_value = false;

	down(&(rtpdev->rx.sem));
	if( rtpdev->rx.buf.flag == BUF_FILLED )
	{
		ret_value = true;
	}
	up(&(rtpdev->rx.sem));

	return ret_value;
}

struct pqmgr_group * rtp_get_receive_group( void )
{
	return g_receive_group;
}

struct pqmgr_group * rtp_get_transmit_group( void )
{
	return g_transmit_group;
}

struct pqmgr_group * rtp_get_pre_transmit_group( void )
{
	return g_pre_transmit_group;
}

unsigned int rtp_priority_generation(const unsigned char frame_control, const unsigned char channel_id)
{
	unsigned int retval = 0U;

	if( frame_control & RTPADMIN_PRIORITY_MASK )
	{
		cdbg_dbg_spi(MOD_TAG, "RTP Admin priority genereted");
		retval = PQMGR_ADMIN_PRIO;
	}
	else
	{
		cdbg_dbg_spi(MOD_TAG, "User data Frame, must check Channel ID field");
		if( channel_id & PQMGR_CHNNEL_ID_HIGH_PRIOMASK )
		{
			cdbg_dbg_spi(MOD_TAG, "High priority genereted");
			retval = PQMGR_HIGH_PRIO ;
		}
		else
		{
			cdbg_dbg_spi(MOD_TAG, "Standard priority genereted");
			retval = PQMGR_STRD_PRIO;
		}
	}

	return	retval;
}

int rtp_init(void)
{
	int retValue = 0;
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 3 };

#ifdef LATENCY_RB
	g_rtp_core_event_node = latency_rb_add_node(RTP_CORE_EVENT_COUNT,RTP_CORE_NODE_NAME,g_rtp_core_event_table);
#endif

	if( 0 != shpInit( rtp_get_msg_pools(),
					  g_client_msg_pool_buffer,
					  RTP_BIG_POOL_MESSAGE_COUNT,
					  RTP_SMALL_POOL_MESSAGE_COUNT,
					  "rtp_client_msg_pool") )
	{
		retValue = -1;
		kmod_trace(KERN_ERR"rtp_init: cannot start shared pool, exiting\n");
	}
	else
	{
		retValue = rtp_create_group(&g_transmit_group, "rtp_transmit_group");
		if( retValue >= 0 )
		{
			retValue = rtp_create_group(&g_receive_group, "rtp_receive_group");
			if( retValue >= 0 )
			{
				retValue = rtp_create_group(&g_pre_transmit_group, "rtp_pre_transmit_group");
			}
		}

		if( retValue < 0 )
		{
			pqmgr_remove_group(&g_transmit_group);
			pqmgr_remove_group(&g_receive_group);
			pqmgr_remove_group(&g_pre_transmit_group);
		}
		else
		{
			setup_timer(&boot_time_in_sec, increment_second, 0);

			mod_timer(&boot_time_in_sec, jiffies + msecs_to_jiffies(1000));

			rtp_canspy_init( true );

			rtp_parser_init();

			retValue = rtp_admin_init();
			if (retValue)
				cdbg_err_rtp(MOD_TAG, "rtp_admin_init() failed");

			rtp_write_ts = kthread_run(rtp_write_thread, NULL, "rtp_write_thread");
			if(IS_ERR(rtp_write_ts))
			{
				printk(KERN_ERR"ntw: cannot create rtp_write_thread\n");
			}
			else
			{
				if( sched_setscheduler(rtp_write_ts, SCHED_FIFO, &param) )
				{
					printk(KERN_ERR"ntw: cannot set rtp_write_thread scheduling policy\n");
				}
			}

			rtp_reg_init();
		}
	}
	return retValue;
}


// buf - contains payload only
int rtp_read(struct rtp_device *rtpdev, char *buf, unsigned int len, bool blocking)
{  
	int 	bytes_read = 0;
	int 	ret = 0;

	if (rtpdev != NULL)
	{
		if(blocking)
		{
			do
			{
				ret = wait_event_interruptible_timeout( rtpdev->rx.wait_q,
						                                rtp_client_data_is_avail(rtpdev) == true,
														msecs_to_jiffies(WAIT_EVENT_TIMEOUT) );
				if( ret == -ERESTARTSYS )
				{
					break;
				}
			}while( ret <= 0 );

			if (ret == -ERESTARTSYS )
			{
				cdbg_dbg_rtp(MOD_TAG, "wait event interrupted!!!");
				return -ERESTARTSYS;
			}
		}

		down(&(rtpdev->rx.sem));

		if (rtpdev->rx.buf.flag == BUF_FILLED)
		{
			if( CONFIG_CONTI_VUCDEV_CANSPY_PROTID == rtpdev->channel_id )
			{
				bytes_read = rtp_canspy_pop_message( buf, len, true );
				if( bytes_read > 0 )
				{
					rtpdev->rx.buf.flag = BUF_EMPTY;
				}
			}
			else
			{
                bytes_read = shpReadMessage( rtp_get_msg_pools(), buf, len, &( rtpdev->rx.buf.channel_kfifo ), true );
                if( shpCheckMessageAvailable( &( rtpdev->rx.buf.channel_kfifo ) ) < 0 )
                {
                    rtpdev->rx.buf.flag = BUF_EMPTY;
                }
			}
		}
		up(&(rtpdev->rx.sem));
	}
	else
	{
		cdbg_err_rtp(MOD_TAG, "rtpdev structure is NULL.");
		bytes_read = -ENODEV;
	}

	return bytes_read;
}

const int rtpdev_ptr_size = sizeof(struct rtp_device *);

unsigned int rtp_write( unsigned char *buf, unsigned int len, bool blocking )
{
	unsigned int bytes_written = 0;
	unsigned int  wprio = RTP_STRD_PRIO;
	bool can_continue = true;
	unsigned int channel_id = 0U;

	if( true == blocking )
	{
		if(rtp_encoder_wait_on_disable() == -ERESTARTSYS)
		{ // Block writing to pre_transmit group while encoder is disabled
			can_continue = false;
		}
	}
	else
	{
		if( false == rtp_encoder_is_enabled() )
		{
			can_continue = false;
		}
	}

	if( true == can_continue )
	{
		/* Channel ID and Priority of Message transmitted into The first byte of The Payload,
		 * from User_data write procedure
		 */
		channel_id = buf[0] & CHANNEL_ID_MASK;
		if(buf[0] & RTP_CHNNEL_ID_HIGH_PRIOMASK)
		{
			wprio = RTP_HIGH_PRIO ;
		}
		else
		{
			wprio = RTP_STRD_PRIO ;
		}

		/* Mask destination bit */
		buf[0] = buf[0] & MASK_DESTINATION_BIT;

		if(( CONFIG_CONTI_VUCDEV_KEY2_PROTID == channel_id ) || ( CONFIG_CONTI_VUCDEV_KEY3_PROTID == channel_id ))
		{
			buf[0] =( buf[0] & SET_PROTID_BITS ) | CONFIG_CONTI_VUCDEV_KEY_PROTID;
		}
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_core_event_node, RTP_CORE_WRITE_DATA);
#endif
		bytes_written = pqmgr_write( rtp_get_pre_transmit_group(), wprio, buf, len, blocking );
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_core_event_node, RTP_CORE_WROTE_DATA);
#endif
		if (bytes_written != len) {
#ifndef RTP_MON_REMOVED
		    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_PRETRANS_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
		}
	}
	return bytes_written;
}

int rtp_write_thread(void *data)
{
	int bytes_read, bytes_written = 0;
	static unsigned char work_buffer[CONFIG_CONTI_MAX_PAYLOAD_LENGTH];
	unsigned int prio;
	int warn_count = 0;

	cdbg_info(MOD_TAG, "RTP write thread is started.");

	while(1)
	{
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_core_event_node, RTP_CORE_SLEEP);
#endif
		bytes_read = pqmgr_read( rtp_get_pre_transmit_group(), work_buffer, CONFIG_CONTI_RTP_MAX_PAYLOAD_LENGTH, &prio);
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_core_event_node, RTP_CORE_WOKEUP);
#endif
		if(bytes_read > 0)
		{

			while((bytes_written = rtp_encoder_non_admin( prio, bytes_read, work_buffer)) <= 0)
			{
#ifdef LATENCY_RB
				latency_rb_mark_event(g_rtp_core_event_node, RTP_CORE_ENCODED);
#endif
				if(bytes_written == -ECOMM)
				{
					warn_count++;
					ssleep(1);
				}
				else
				{
					if(warn_count)
					{
						cdbg_warn(MOD_TAG,"Retry %d times to write to rtp encoder while synchronizing.",warn_count);
						warn_count = 0;
					}
					cdbg_warn(MOD_TAG,"Fail to write to rtp_encoder, bytes_written: %d",bytes_written);
				}
			}

			if (bytes_written>0)
				userdata_frames_sent++;

			if(warn_count)
			{
				//cdbg_warn(MOD_TAG,"Retry %d times to write to rtp encoder while synchronizing.",warn_count);
				warn_count = 0;
			}
		}
		if(kthread_should_stop())
				break;
	}
	return 0;
}

int rtp_cleanup(void)
{
	rtp_canspy_deinit();

	kthread_stop(rtp_write_ts);
	rtp_admin_cleanup();
	rtp_parser_cleanup();

	return 0;
}

unsigned long get_frames_sent(void)
{
	return userdata_frames_sent;
}

unsigned long get_time_since_boot(void)
{
	return time_since_boot;
}
static void increment_second(long unsigned data)
{
	time_since_boot++;
	mod_timer(&boot_time_in_sec, jiffies + msecs_to_jiffies(1000));
	rtp_mon_trigger_read();
}


