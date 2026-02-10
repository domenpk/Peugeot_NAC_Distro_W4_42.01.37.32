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
#include <linux/kmod_tracing.h>
#include "rtp_admin.h"
#include "inc/rtp_mon.h"

#include <linux/rtc.h>
#include <inc/perf_rb.h>

#define MOD_TAG	"RTP_ADMIN"
#define RTPADM_TAG      "rtpadm:"
#define MAX_ADMIN_SIZE	5
#define RTPADM_D        KERN_DEBUG RTPADM_TAG
#define RTPADM_I        KERN_INFO RTPADM_TAG
#define RTPADM_W        KERN_WARNING RTPADM_TAG
#define RTPADM_E        KERN_ERR RTPADM_TAG


static struct timer_list rtp_interval_timer, rtp_timeout_timer, fresh_sync_timer;

static void unfreshing_sync_callback(unsigned long data);
static void rtp_admin_timer_callback(unsigned long data);
static void rtp_admin_timeout_callback(unsigned long data);
static bool rtp_admin_get_sending_sync( void );

DEFINE_SPINLOCK(ifn_lock);
DEFINE_SPINLOCK(ofn_lock);

static unsigned long ifn_flag;
static unsigned long ofn_flag;

static unsigned char exp_ifn;
static unsigned char curr_ofn;
static int ack_type = 0;

static int wait_sync_response = 0;
static bool sync_completed = false;
static bool  is_freshly_synced = false;

static int timer_shutdown = 0;

static struct work_struct admin_work;
static struct workqueue_struct *admin_wq;

static void rtp_admin_process_sync_work(struct work_struct *admin_work);
static unsigned long retry_frames_received=0;
static unsigned long resyncs_performed=0;
static u8 g_admin_data[MAX_ADMIN_SIZE];

static atomic_t g_sync_started;
static atomic_t crc_type = ATOMIC_INIT(NOTSET_CRC);

DECLARE_WAIT_QUEUE_HEAD(wait_q);

static bool rtp_check_ack_type( void );

void rtp_admin_set_sending_sync(bool sending_sync )
{
	int value = 0;

	if( true == sending_sync )
	{
		value = 1;
	}
	atomic_set(&g_sync_started, value);
}

static bool rtp_admin_get_sending_sync( void )
{
	bool retValue = 0;
	int value = 0;

	value = atomic_read(&g_sync_started);
	if( 0 == value )
	{
		retValue = false;
	}
	else
	{
		retValue = true;
	}
	return retValue;
}

int rtp_admin_init(void)
{
	int retValue = 0;
	
	atomic_set(&g_sync_started, 0);

	spin_lock_irqsave(&ifn_lock, ifn_flag);
	exp_ifn = 0;
	spin_unlock_irqrestore(&ifn_lock, ifn_flag);
	
	spin_lock_irqsave(&ofn_lock, ofn_flag);
	curr_ofn = 0;
	spin_unlock_irqrestore(&ofn_lock, ofn_flag);
    	kmod_trace(RTPADM_D"rtp admin init   ! \n");
	rtp_encoder_init();
	
	admin_wq = create_workqueue("rtp_admin");
	if (admin_wq) {
		INIT_WORK(&admin_work, rtp_admin_process_sync_work);
	}

	setup_timer(&fresh_sync_timer, unfreshing_sync_callback, 0);
	setup_timer(&rtp_interval_timer, rtp_admin_timer_callback, 0);
	setup_timer(&rtp_timeout_timer, rtp_admin_timeout_callback, 0);
	
	return retValue;
}

int rtp_admin_start_sync(void)
{
	int retValue = 0, intervalTimer = 0, timeoutTimer = 0;

	kmod_trace(RTPADM_I"Start Synchronization");
	
	spin_lock_irqsave(&ifn_lock, ifn_flag);
	exp_ifn = 0;
	spin_unlock_irqrestore(&ifn_lock, ifn_flag);
	
	spin_lock_irqsave(&ofn_lock, ofn_flag);
	curr_ofn = 0;
	spin_unlock_irqrestore(&ofn_lock, ofn_flag);

	intervalTimer = mod_timer(&rtp_interval_timer, jiffies + msecs_to_jiffies(CONFIG_RTP_SYNC_INTERVAL));
	if (intervalTimer)
	{
	    kmod_trace(RTPADM_I"Reset interval timer to expire in %dms.", CONFIG_RTP_SYNC_INTERVAL);
	}
	else
	{
	    kmod_trace(RTPADM_I"Start interval timer to expire in %dms", CONFIG_RTP_SYNC_INTERVAL);
	}
	timeoutTimer = mod_timer(&rtp_timeout_timer, jiffies + msecs_to_jiffies(CONFIG_RTP_SYNC_TIMEOUT * 1000));
	if (timeoutTimer)
	{
	    kmod_trace(RTPADM_I"Reset timeout timer to expire in %dms",CONFIG_RTP_SYNC_TIMEOUT * 1000);
	}
	else
	{
	    kmod_trace(RTPADM_I"Start timeout timer to expire in %dms",CONFIG_RTP_SYNC_TIMEOUT * 1000);
	}
	return retValue;
}

static void rtp_admin_process_sync_work(struct work_struct *admin_work)
{
	static unsigned int counter = 0;
	int retadmin=0;

	//we need to send a new sync frame only if the last one was sent already
	if( false == rtp_admin_get_sending_sync())
	{
		wait_sync_response = 1;
		cdbg_dbg_rtp(MOD_TAG, "sync process  !");
		pqmgr_flush_group(rtp_get_transmit_group());
		retadmin=rtp_encoder_admin(RTP_SYNC_FRAME_OVIP, 0);

		if(retadmin == 0)
		{
		    kmod_trace(RTPADM_W"Failed to send Admin SYNC frame.");
		}
		else
		{
		    kmod_trace(RTPADM_D"[%s]:[%u]: Admin SYNC frame RTP_ADMIN_LEN 0x%02x RTP_SYNC_FRAME_OVIP<<5 0x%02x\n",__func__,__LINE__,0,RTP_SYNC_FRAME_OVIP<<5);
		}

		if(counter)
		{
		    kmod_trace(RTPADM_W"Frame retried for %d times",counter);
		}

		counter++;
	}
}

void rtp_admin_process_sync(void)
{
	int retValue = 0;

	retValue = queue_work(admin_wq, &admin_work);
	if (retValue == 0) {
	    kmod_trace(RTPADM_W"Work is already on queue!");
	}
}

static void rtp_admin_timer_callback(unsigned long data)
{
	int retValue;
	struct timespec ts;
	struct rtc_time tm;

	getnstimeofday(&ts);
	rtc_time_to_tm(ts.tv_sec, &tm);

	if (!timer_shutdown) {
		retValue = mod_timer(&rtp_interval_timer, jiffies + msecs_to_jiffies(CONFIG_RTP_SYNC_INTERVAL));
		if (retValue)
                {	kmod_trace(RTPADM_D"%02d:%02d:%02d.%09lu >> Reset interval timer to expire in %dms.",
					tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec,
					CONFIG_RTP_SYNC_INTERVAL);
		}
		else
                {	kmod_trace(RTPADM_D"%02d:%02d:%02d.%09lu >> Start interval timer to expire in %dms.",
					tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec,
					CONFIG_RTP_SYNC_INTERVAL);
		}
		rtp_admin_process_sync();
	} else {
                rtp_admin_cleanup();
                wait_sync_response = 0;
	}
}

static void rtp_admin_timeout_callback(unsigned long data)
{
	if(timer_shutdown)
	{
	    kmod_trace(RTPADM_D"RTP interval timer already requested to shutdown. RTP timeout timer cancelled.");
	} else {
	    kmod_trace(RTPADM_D"RTP synchronization timeout callback is set to shutdown");
		timer_shutdown = 1;
		/* timeout when syncing, report error */
		rtp_mon_increment_indicator(RTP_INDICATOR_SYNC_TIMEOUT);
	}
}

static void unfreshing_sync_callback(unsigned long data)
{
	is_freshly_synced = false;
}

void rtp_admin_parser(unsigned char afn, unsigned int len, char payload[])
{
	int retValue = 0;
	unsigned char clean_afn = afn & 0x1F;
	char  frame_type = afn>>5;

	switch(frame_type)
	{
		case RTP_SYNC_FRAME_OVIP:
			if (!((sync_completed == true)&&(is_freshly_synced == true )))
			{
				timer_shutdown = 1;
				if ((sync_completed == false)&&(wait_sync_response == 1))
				{
					sync_completed = true;
					kmod_trace(RTPADM_I"RTP sync completed\n");
                    			printk(KERN_INFO"RTP sync completed\n");
					// Start timer : incoming Sync frames will be discarded during first 750ms
					del_timer_sync(&fresh_sync_timer);
					is_freshly_synced = true;
					setup_timer(&fresh_sync_timer, unfreshing_sync_callback, 0);
					mod_timer(&fresh_sync_timer,jiffies + msecs_to_jiffies(CONFIG_RTP_UNFRESHING_SYNC_INTERVAL));
				}
				pqmgr_flush_group(rtp_get_transmit_group());
				cdbg_notice(MOD_TAG, "RTP sync completed\n");
				cdbg_dbg_rtp(MOD_TAG, "(1) curr_ofn = %d, exp_ifn = %d", curr_ofn, exp_ifn);
				spin_lock_irqsave(&ifn_lock, ifn_flag);
				exp_ifn = 0;
				spin_unlock_irqrestore(&ifn_lock, ifn_flag);
				spin_lock_irqsave(&ofn_lock, ofn_flag);
				curr_ofn = 0;
				spin_unlock_irqrestore(&ofn_lock, ofn_flag);
				cdbg_dbg_rtp(MOD_TAG, "(2) curr_ofn = %d, exp_ifn = %d", curr_ofn, exp_ifn);
				// Let's make the timeout timer expire immediately when sync is completed.
				retValue = mod_timer(&rtp_timeout_timer, jiffies + msecs_to_jiffies(1));
				if (retValue)
					cdbg_dbg_rtp(MOD_TAG, "Reset timeout timer to expire in %dms", 1);
				rtp_parser_set_state(ENABLE);
				rtp_encoder_set_state(ENABLE);
				cdbg_dbg_rtp(MOD_TAG, "wait_sync_response : 0%02x\n",wait_sync_response);
				if(wait_sync_response == 0)
				{
					rtp_admin_resync("VuC");
					kmod_trace(RTPADM_I"Enter wait_sync_response");
				}
				else
				{
					wait_sync_response = 0;
				}
			}
			break;


		case RTP_ACK_FRAME_OVIP:
			cdbg_info(MOD_TAG, "ACK received!!");
		    rtp_mon_increment_channel_indicator(RTP_CHAN_IND_ACK_RCVD, rtp_encoder_get_last_sent_message_channel());
			if(!sync_completed)
			{
				kmod_trace(RTPADM_I"Sync in progress... previous ACK frame discarded");
				break;
			}
			spin_lock_irqsave(&ofn_lock, ofn_flag);
			if (curr_ofn != clean_afn)
			{
				if ((clean_afn == (unsigned char)(curr_ofn - 1))&&(clean_afn != 0x1F) )
				{
					ack_type = 0;
				}
				else
				{
					if ((clean_afn == 0x1F)&&(0x00 == curr_ofn))
					{
						ack_type = 0;
					}
					else
					{
						ack_type = 2;
					}
				}
				kmod_trace(RTPADM_E"Received incorrect ACK frame. curr_ofn = %d, afn = %d, clean_afn = %d", curr_ofn, afn,clean_afn);
			}
			else
			{
				ack_type = 1;
			}
			if( len == MAX_ADMIN_SIZE )
			{
				memcpy(g_admin_data,payload,len);
			}
			wake_up(&wait_q);
			spin_unlock_irqrestore(&ofn_lock, ofn_flag);

			break;

		case RTP_NACK_FRAME_OVIP:
			// received NACK frame
		    rtp_mon_increment_channel_indicator(RTP_CHAN_IND_NACK_RCVD, rtp_encoder_get_last_sent_message_channel());
		    /*rtp_spy_dump("VUC sent NACK");*/
			if(!sync_completed)
			{
			    kmod_trace(RTPADM_I"Sync in progress... previous NACK frame discarded");
				break;
			}
			spin_lock_irqsave(&ofn_lock, ofn_flag);
			ack_type = 2;
			if( len == MAX_ADMIN_SIZE )
			{
				memcpy(g_admin_data,payload,len);
			}
			kmod_trace(RTPADM_E"Received NACK frame");
			wake_up(&wait_q);
			spin_unlock_irqrestore(&ofn_lock, ofn_flag);

			break;

		default:
			break;
	}
}

void rtp_admin_resync(const char *cause)
{
	if (strcmp(cause,"SoC")==0)
	{
		rtp_parser_set_state(DISABLE);
		rtp_encoder_set_state(DISABLE);

		sync_completed = false;
		timer_shutdown = 0;

		rtp_admin_process_sync();

		del_timer_sync(&rtp_interval_timer);
		del_timer_sync(&rtp_timeout_timer);

		setup_timer(&rtp_interval_timer, rtp_admin_timer_callback, 0);
		setup_timer(&rtp_timeout_timer, rtp_admin_timeout_callback, 0);
		rtp_admin_start_sync();
	}
	if (strcmp(cause,"VuC")==0)
	{
		rtp_encoder_admin(RTP_SYNC_FRAME_OVIP, 0);
	}
	kmod_trace(RTPADM_W"RESYNCHRONIZATION Triggered by %s.\n", cause);
	printk(KERN_WARNING"ntw: RESYNCHRONIZATION Triggered by %s.\n", cause);
	/*rtp_spy_dump(cause);*/
	resyncs_performed++;
}

static bool rtp_check_ack_type( void )
{
	bool ret_value = false;

	spin_lock_irqsave(&ofn_lock, ofn_flag);
	kmod_trace(RTPADM_D"check ack = %02x\n",ack_type);
	if( ack_type != 0 )
	{
		ret_value = true;
	}
	spin_unlock_irqrestore(&ofn_lock, ofn_flag);
	return ret_value;
}

int rtp_admin_wait_for_ack(void)
{
	int retValue = 0;
	int ret = 0;

	ret = wait_event_timeout(wait_q, rtp_check_ack_type() == true, msecs_to_jiffies(CONFIG_RTP_FRAME_TIMEOUT));
	if( ret == 0 )
	{
		retValue = TIMEOUT;
		spin_lock_irqsave(&ofn_lock, ofn_flag);
		ack_type = 0;
		spin_unlock_irqrestore(&ofn_lock, ofn_flag);
		kmod_trace(RTPADM_E"Timeout on waiting for ack\n");
	}
	else if( ret < 0 )
	{
		retValue = TIMEOUT;
		spin_lock_irqsave(&ofn_lock, ofn_flag);
		ack_type = 0;
		spin_unlock_irqrestore(&ofn_lock, ofn_flag);
		kmod_trace(RTPADM_E"Received error on wait for ack, error = %d\n",ret);
	}
	else
	{
		spin_lock_irqsave(&ofn_lock, ofn_flag);

	if (ack_type == 1) 
	{
		retValue = OK;
		if (curr_ofn == MAX_FN)
		{
			curr_ofn = 0;
		}
		else
		{
			curr_ofn++;
		}
	}
	else if (ack_type == 2) 
		retValue = NOK;
	else 
		retValue = TIMEOUT;
	
	kmod_trace(RTPADM_D"ack = %d\n", ack_type);
	ack_type = 0;
	
	spin_unlock_irqrestore(&ofn_lock, ofn_flag);

		timestamp_rb_update(g_admin_data,MAX_ADMIN_SIZE,_RECEIVED_BY_CLIENT);
	}
	return retValue;
}

int rtp_admin_send_ack(unsigned char ifn, int channel_id)
{
    int retValue;
	
    retValue = rtp_encoder_admin(RTP_ACK_FRAME_OVIP, ifn);
    if (retValue > 0) {/* Frame sent */
        rtp_mon_increment_channel_indicator(RTP_CHAN_IND_ACK_SENT, channel_id);
    }
    else {
        kmod_trace(RTPADM_W"rtp_encoder_admin(SA) returned %d \n", retValue);
    }
    return retValue;
}

int rtp_admin_send_nack(int channel_id)
{
	unsigned char tmp_exp_ifn;
	int retValue;

    cdbg_notice(MOD_TAG, "RTP is sending a NACK Frame");
	spin_lock_irqsave(&ifn_lock, ifn_flag);
	tmp_exp_ifn = exp_ifn;
	spin_unlock_irqrestore(&ifn_lock, ifn_flag);
	
	retValue = rtp_encoder_admin(RTP_NACK_FRAME_OVIP, tmp_exp_ifn);
	/*rtp_spy_dump("SOC sent NACK");*/
	if (retValue > 0) {/* Frame sent */
	    rtp_mon_increment_channel_indicator(RTP_CHAN_IND_NACK_SENT, channel_id);
    }
	else {
	    kmod_trace(RTPADM_W"rtp_encoder_admin(SN) returned %d \n", retValue);
	}
    return retValue;
}

int rtp_admin_check_ifn(unsigned char curr_ifn, int channel_id)
{
	int retValue = OK;
	unsigned char tmp_exp_ifn;

	unsigned char tmp_curr_ifn = curr_ifn & 0x1F;

	spin_lock_irqsave(&ifn_lock, ifn_flag);
	tmp_exp_ifn = exp_ifn;
	if(tmp_curr_ifn == exp_ifn )
	{
		tmp_exp_ifn = exp_ifn;
		if (exp_ifn == MAX_FN)
		{
			exp_ifn = 0;
		}
		else
		{
			exp_ifn++;
		}
		spin_unlock_irqrestore(&ifn_lock, ifn_flag);
	}
	else
	{
		spin_unlock_irqrestore(&ifn_lock, ifn_flag);
		if ( (curr_ifn == (unsigned char)(exp_ifn - 1)) || ((curr_ifn == 0x1F) &&(((unsigned char)(exp_ifn)) == 0x00)) )
		{
			retry_frames_received++;
			rtp_mon_increment_channel_indicator(RTP_CHAN_IND_RETRY_RCVD, channel_id);
			/*rtp_spy_dump("VUC sent retry");*/
			kmod_trace(RTPADM_E"Received previous frame. curr_ifn = %d, exp_ifn = %d\n",tmp_curr_ifn,exp_ifn);
			tmp_exp_ifn = curr_ifn;
		}
		else 
		{
			kmod_trace(RTPADM_E"Received incorrect frame. curr_ifn = %d, exp_ifn = %d",tmp_curr_ifn,exp_ifn);
		    /*rtp_spy_dump("VUC sent incorrect ifn");*/
		}
		retValue = NOK; // Received incorrect frame
	}

	rtp_admin_send_ack(tmp_exp_ifn, channel_id);

	return retValue;

}


int rtp_admin_get_ofn(void)
{
	unsigned char tmp_ofn;
	
	spin_lock_irqsave(&ofn_lock, ofn_flag);
	tmp_ofn = curr_ofn;
	spin_unlock_irqrestore(&ofn_lock, ofn_flag);
	
	return tmp_ofn;
}

bool rtp_admin_get_sync_state(void)
{
	return sync_completed;
}

void rtp_admin_cleanup(void)
{
	del_timer(&rtp_interval_timer);
	del_timer(&rtp_timeout_timer);
}

unsigned long get_retries_received(void)
{
	return retry_frames_received;
}
unsigned long get_resyncs(void)
{
	return resyncs_performed;
}


int rtp_admin_get_crc_type(void)
{
	int tmp_crc_type;

	tmp_crc_type = atomic_read(&crc_type);

	return tmp_crc_type;
}

void rtp_admin_set_crc_type(int crc_type_new)
{
	atomic_set(&crc_type, crc_type_new);
}


