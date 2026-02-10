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
 *	History:
 *  Date         	Author           		Reason
 *  02.03.2015		Marian Postevca			Moved the msleep(WRITE_TIMEOUT) to the error branch, so as not to sleep when the message was sent successfully
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include "stl_private.h"
#include "stl_parser.h"
#include <inc/stl_public.h>
#include <linux/fs.h>
#include <linux/file.h>
#include <inc/acm.h>
#include <inc/rtp_mon.h>
#include <linux/kmod_tracing.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>

#define MOD_TAG		"STL_CORE"
#define ACM_RETRY_INTERVAL 	400
#define WRITE_TIMEOUT		2
#define CHANNEL_MASK		0x3F

struct task_struct *stl_write_ts;
struct task_struct *stl_receive_ts;
static int is_ACM_on = 0;

static struct pqmgr_group *g_receive_group = NULL;
static struct pqmgr_group *g_pre_transmit_group = NULL;


struct semaphore g_acm_lock;
struct delayed_work g_stl_init_work;
static struct workqueue_struct *g_workqueue = NULL;

static int stl_create_workqueue( void );
static void stl_init_work(struct work_struct *work);
static int stl_create_group( struct pqmgr_group **pq_group, const char * stl_group_name );

static int stl_create_group( struct pqmgr_group **pq_group, const char * stl_group_name )
{
	int ret_val = -1;
	int queue_ret = 0;

	*pq_group = pqmgr_create_group_dynamic(PQMGR_SHARED_POOL_SIZE, stl_group_name, stl_group_name);
	if( *pq_group != NULL )
	{
		queue_ret = pqmgr_add_queue_to_group(*pq_group,PQMGR_HIGH_PRIO,CONFIG_CONTI_QUEUE_SIZE);
		if( queue_ret >= 0 )
		{
			queue_ret = pqmgr_add_queue_to_group(*pq_group,PQMGR_STRD_PRIO,CONFIG_CONTI_QUEUE_SIZE);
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

/***************************************************************************
* Function : stl_init
*--------------------------------------------------------------------------
* Description : function writing message from buffer to STL
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   : void
* OUT  :
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012		: 	 Creation
***************************************************************************/
int stl_init(void)
{
	int retValue = 0;

	retValue = stl_create_group(&g_receive_group, "stl_receive_group");
	if( retValue >= 0 )
	{
		retValue = stl_create_group(&g_pre_transmit_group, "stl_pre_transmit_group");
	}

	if( retValue < 0 )
	{
		pqmgr_remove_group(&g_receive_group);
		pqmgr_remove_group(&g_pre_transmit_group);
	}
	else
	{
		retValue = stl_create_workqueue();
		if( 0 == retValue )
		{
			sema_init(&g_acm_lock,1);
			INIT_DELAYED_WORK(&g_stl_init_work, stl_init_work);
			queue_delayed_work(g_workqueue, &g_stl_init_work, msecs_to_jiffies(ACM_RETRY_INTERVAL));
		}
	}
	return retValue;
}

struct pqmgr_group * stl_get_receive_group( void )
{
	return g_receive_group;
}

struct pqmgr_group * stl_get_pre_transmit_group( void )
{
	return g_pre_transmit_group;
}

static int stl_create_workqueue( void )
{
	int rc = 0;

	g_workqueue = create_workqueue("stl_queue");
	if(!g_workqueue)
	{
	    kmod_trace(KERN_ERR"stl: Cannot create workqueue,exiting\n");
		rc = -ENOMEM;
	}

	return rc;
}

static void stl_init_work(struct work_struct *work)
{
	static int counter = 0;
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 2 };

	down(&g_acm_lock);
	counter++;
	cdbg_err_stl(MOD_TAG, "STL section entered");
	if( conti_acm_is_ready() < 0 )
	{
		up(&g_acm_lock);
		queue_delayed_work(g_workqueue, &g_stl_init_work, msecs_to_jiffies(ACM_RETRY_INTERVAL));
		if( counter == 20 )
		{
		    kmod_trace(KERN_ERR "stl: COULD NOT OPEN ACM, retrying... \n");
            printk(KERN_ERR "stl: COULD NOT OPEN ACM, retrying... \n");
			counter = 0;
		}
	}
	else
	{
	    kmod_trace(KERN_DEBUG "stl: opened ACM \n");
        printk(KERN_INFO "stl: opened ACM \n");
		is_ACM_on=1;
		cdbg_err_stl(MOD_TAG, "ACMfile Opening achieved");

		cdbg_err_stl(MOD_TAG, "serial port extracted!");

		stl_write_ts = kthread_run(stl_write_thread  , NULL, "stl_write_thread" );
		if(IS_ERR(stl_write_ts))
		{
			printk(KERN_ERR"ntw: cannot create stl_write_thread\n");
		}
		else
		{
			if( sched_setscheduler(stl_write_ts, SCHED_FIFO, &param) )
			{
				printk(KERN_ERR"ntw: cannot set stl_write_thread scheduling policy\n");
			}
		}

		cdbg_err_stl(MOD_TAG, "stl receive thread launch ...");
		stl_receive_ts = kthread_run(stl_receive_thread, NULL, "stl_receive_thread");
		if(IS_ERR(stl_receive_ts))
		{
			printk(KERN_ERR"ntw: cannot create stl_receive_thread\n");
		}
		else
		{
			if( sched_setscheduler(stl_receive_ts, SCHED_FIFO, &param) )
			{
				printk(KERN_ERR"ntw: cannot set stl_receive_thread scheduling policy\n");
			}
		}

		up(&g_acm_lock);
	}
}
/****************************************************************************
* Function : stl_write_thread
*--------------------------------------------------------------------------
* Description : function writing message from buffer to STL
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   :
* 	data => device information;
* OUT  :
* 	>0 => length of sent message;
* 	0 => no message sent ;
* 	-ENOSPC FIFO is full ;
* 	-ERESTARTSYS system restart request detected
*--------------------------------------------------------------------------
* 	Date        	:    History
* 29 aug 2012		: 	 Creation
***************************************************************************/
int stl_write_thread(void *data)
{
	int bytes_read, bytes_written = 0;
	int cpt;
	int cannot_write = 0;
	static unsigned char work_buffer[CONFIG_CONTI_MAX_PAYLOAD_LENGTH];

	cdbg_info(MOD_TAG, "STL write thread is started.");

	while(1) {
		cdbg_err_stl(MOD_TAG, "stl write thread: going to read in pretx!");
		bytes_read = pqmgr_read( stl_get_pre_transmit_group(), work_buffer, CONFIG_CONTI_STL_MAX_PAYLOAD_LENGTH, NULL );
		cdbg_info(MOD_TAG, "in stl_write_thread: pqmgr_read returns %d",bytes_read );
		cdbg_err_stl(MOD_TAG, "pqmgr read stlpretx buf len=%d: ",bytes_read);
		for (cpt=0;cpt<bytes_read;cpt++)
		{
			cdbg_err_stl(MOD_TAG, "[%d]=0%02x ",cpt,work_buffer[cpt]);
		}
		cdbg_err_stl(MOD_TAG, "stl write thread: back from stl pre tx read%d!",bytes_read);
		if(bytes_read > 0)
		{
			cdbg_err_stl(MOD_TAG, "stl write thread: found sth and stl encoding!");
			do
			{
				bytes_written = stl_encoder( bytes_read, work_buffer );
				if( bytes_written < 0 )
				{
					if ( 0 == cannot_write )
					{
						kmod_trace(KERN_ERR"stl: cannot write data to ACM\n");
						cannot_write = 1;
					}
					msleep(WRITE_TIMEOUT);
				}

			}while(-1 == bytes_written);//it seems that we cannot write this message, better to retry than to lose this message
            /* increment messages sent in rtp_monitor */

			rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_SENT, work_buffer[0] & CHANNEL_MASK);
			cannot_write = 0;
		}

		if(kthread_should_stop())
			break;
	}
	return 0;
}

/****************************************************************************
* Function : stl_write
*--------------------------------------------------------------------------
* Description : function writing message from buffer to STL pre transmit queue
*     			returns status of this action
* --------------------------------------------------------------------------
* IN   :
* 	vucdata => device information;
* 	buff => message to use as payload;
* 	len => size of message
* OUT  :
* 	>0 => length of sent message;
* 	0 => no message sent ;
* 	-ENOSPC FIFO is full ;
* 	-ERESTARTSYS system restart request detected
*--------------------------------------------------------------------------
* 	Date        	:    History
* 29 aug 2012		: 	 Creation
***************************************************************************/
unsigned int stl_write( unsigned char *buf, unsigned int len, bool blocking )
{
	int retval = 0;
	unsigned int  wprio = RTP_STRD_PRIO;

	down(&g_acm_lock);
	if (is_ACM_on==1)
	{
		up(&g_acm_lock);

		/* Channel ID and Priority of Message transmitted into The first byte of The Payload,
		 * from User_data write procedure
		 */
		if(buf[0] & RTP_CHNNEL_ID_HIGH_PRIOMASK)
		{
			wprio = RTP_HIGH_PRIO;
		}
		else
		{
			wprio = RTP_STRD_PRIO;
		}

		retval = pqmgr_write(stl_get_pre_transmit_group(), wprio, buf, len, blocking );
		cdbg_err_stl(MOD_TAG, "stl_write pqmgr_write done\n");
		if (retval != len)
		{
#ifndef RTP_MON_REMOVED
		    rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_PQMGR_STL_PRETRANS_MESSAGES_LOST);
#endif /* RTP_MON_REMOVED */
		    cdbg_info(MOD_TAG, "FIFO is FULL or NOMEM\n");
		}
	}
	else
	{
		up(&g_acm_lock);
	}
	return retval;
}
/****************************************************************************
* Function : stl_send_data
*--------------------------------------------------------------------------
* Description : Writes the data in databuf to USB ACM driver
*
* --------------------------------------------------------------------------
* IN   : none
* OUT  : none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 14.12.2012	  	:	 Creation
****************************************************************************/

int stl_send_data( unsigned char *databuf, int bufferLength )
{
	return conti_acm_write(databuf,bufferLength);
}

/****************************************************************************
* Function : stl_receive_thread
*--------------------------------------------------------------------------
* Description : continuous scan of usb data for writing it in stl reveive queue
* --------------------------------------------------------------------------
* IN   : 	none
* OUT  : 	none
*--------------------------------------------------------------------------
* 	Date        	:    History
* 04 sep 2012	  	:	 Creation
*
****************************************************************************/
int stl_receive_thread(void *data)
{
	int len = 0;
	static unsigned char stl_frame[STL_ONEFRAME];
	int ret = 0;

	kmod_trace(KERN_DEBUG"stl: starting stl_parser\n");
	ret = stl_init_parser();
	if( ret >= 0 )
	{
		while(!kthread_should_stop())
		{
			len=conti_acm_read( stl_frame, STL_ONEFRAME );
			if( len > 0 )
			{
				stl_load_with_data(stl_frame, len);
			}
		}
	}
	else
	{
	    kmod_trace(KERN_ERR"stl: failed to load stl_parser\n");
	}
	return 0;
}

