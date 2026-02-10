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
 *  18.08.2016      Sergiu Leu				(MRNEVSgp#25855) commtest: vuc_test receiving correction
 *  22.06.2016      Sergiu Leu              Add vuc_key3 (MRNEVSgp#24792)
 *  06.02.2015		Dan Dulman				Changed delay test message format (OvipRbt#18729)
 *  13.11.2014      Dan Dulman              Merged parallel versions
 *  30.08.2014      George Nechifor         Changed rtp_spy message handling and added spy_dump for rtp error cases
 *  06.08.2014		Dan Dulman				Added timestamp if the delays test message is sent over the communication test channel (OvipRbt#18729)
 *  26.06.2014		Cosmin Vrinceanu		Removed creation of different instances of VUC_CAN device (OvipRbt#15986)
 *  01.04.2013		Marian Postevca			Implementedted dispatch function for can spy device
 *  22.01.2013		Marian Postevca			Added rtp_spy_dispatch for transmiting data to vuc_spy
 *  30.11.2012   	Marian Postevca  		Take over
 */

#include <linux/kmod_tracing.h>
#include <linux/time.h>
#include "rtp_dispatcher.h"

#include <inc/conti_dbg.h>
#include <inc/rtp_can_spy.h>
#include <inc/sharedpool.h>
#include <inc/rtp_mon.h>
#include <inc/perf_rb.h>
#include <inc/latency_rb.h>
#include <inc/vuc.h>

#define RTP_DISP_I        KERN_INFO"rtpdisp: "
#define RTP_DISP_W        KERN_WARNING"rtpdisp: "
#define RTP_DISP_E        KERN_ERR"rtpdisp: "

#define MOD_TAG		"RTP_DISPATCHER"

#define RTP_OVERHEAD    	(SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE + CHECKSUM_BYTE)
#define RTP_PAYLOAD_START_INDEX	(SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE)

/* Networking test commands - chapter 21 in OVIP_SE_IRD_0171_MessagesCatalog document */
#define CMD_NTW_ECHO_TEST			0x00
#define SCMD_NTW_PERF				0x03
#define SCMD_NTW_PERF_DELAY			0x01	/* this one does not need to be documented in the above reference */

/* Indices relative to RTP_CHANNEL_ID_INDEX */
#define INDEX_CMD_NTW				1
#define INDEX_SCMD_NTW				2
#define INDEX_SCMD_NTW_PERF_TYPE	7
#define INDEX_NTW_DELAY_T4L			22
#define INDEX_NTW_DELAY_T4H			23


/* vuc_key */
#define DEV_IS_USING                true

static int rtp_dispatch_trace( SHARED_POOL_MAP * const pool_map,
                     const unsigned char * const message,
                     const u16 msg_length,
                     struct kfifo *channel_kfifo, int channel_id );

int rtp_dispatch(unsigned int len, char payload[], int is_stl_data )
{
	int retValue = SUCCESS, channel_id;
	struct rtp_device *rtpdev = NULL;
        cdbg_dbg_rtp(MOD_TAG, "RTP_DISPATCHER, [%s]:[%u] \n",__func__,__LINE__);

/* Affichage des user data pour le test d'integration avec le NEC */
#ifdef CONFIG_CONTI_DEBUG_DBG_RTP
#else
/* Affichage des user data pour le test d'integration avec le NEC */
        //userdata_display_display_msg(len, prot_id, payload); //EMA20120608 commented
#endif
/* Fin d'affichage des user data pour le test d'integration avec le NEC */
	
	channel_id = payload[RTP_CHANNEL_ID_INDEX] & RTP_GET_REALCHNLID ;
	
	rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_RCVD, channel_id);

	rtpdev = rtp_get_device(channel_id);
	
	if (rtpdev != NULL)
	{
		if(channel_id == CONFIG_CONTI_VUCDEV_KEY_PROTID)
		{
			struct rtp_device *rtpdev_key2 = NULL;
			struct rtp_device *rtpdev_key3 = NULL;

			rtpdev_key2 = rtp_get_device(CONFIG_CONTI_VUCDEV_KEY2_PROTID);
			rtpdev_key3 = rtp_get_device(CONFIG_CONTI_VUCDEV_KEY3_PROTID);

			/* vuc_key */
			/* rtpdev == vuc_key */
			down(&(rtpdev->rx.sem));
			if( rtp_dispatch_trace( rtp_get_msg_pools(),
									payload + RTP_CHANNEL_ID_INDEX,
									len - (STL_HEADER_SIZE + STL_CRC_SIZE),
									&( rtpdev->rx.buf.channel_kfifo ),
									channel_id ) > 0 )
			{
				rtpdev->rx.buf.flag = BUF_FILLED;
				printk("ntw: vuc_key stl is %d\n", is_stl_data);
				wake_up_interruptible(&(rtpdev->rx.wait_q));
			}
			else
			{
				kmod_trace(RTP_DISP_E"can't write to channel = 0x%x", CONFIG_CONTI_VUCDEV_KEY_PROTID);
				retValue = FAIL;
			}
			up(&(rtpdev->rx.sem));
			/* vuc_key2 */
			if(DEV_IS_USING == key2_vuc_get_status())
			{
				if (NULL != rtpdev_key2)
				{
					down(&(rtpdev_key2->rx.sem));
					/* for shadow key devices pseudo-channel_id must be used */
					if( rtp_dispatch_trace( rtp_get_msg_pools(),
											payload + RTP_CHANNEL_ID_INDEX,
											len - (STL_HEADER_SIZE + STL_CRC_SIZE),
											&( rtpdev_key2->rx.buf.channel_kfifo ),
											CONFIG_CONTI_VUCDEV_KEY2_PROTID ) > 0 )
					{
						rtpdev_key2->rx.buf.flag = BUF_FILLED;
						wake_up_interruptible(&(rtpdev_key2->rx.wait_q));
						rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_RCVD, CONFIG_CONTI_VUCDEV_KEY2_PROTID);
					}
					else
					{
						kmod_trace(RTP_DISP_E"can't write to channel = 0x%x", CONFIG_CONTI_VUCDEV_KEY2_PROTID);
					}
					up(&(rtpdev_key2->rx.sem));
				}
				else
				{
					rtp_mon_atomic_inc_channel_messages_lost(CONFIG_CONTI_VUCDEV_KEY2_PROTID);
				}
			}
            /* vuc_key3 */
			if(DEV_IS_USING == key3_vuc_get_status())
			{
				if (NULL != rtpdev_key3)
				{
					down(&(rtpdev_key3->rx.sem));
					/* for shadow key devices pseudo-channel_id must be used */
					if( rtp_dispatch_trace( rtp_get_msg_pools(),
											payload + RTP_CHANNEL_ID_INDEX,
											len - (STL_HEADER_SIZE + STL_CRC_SIZE),
											&( rtpdev_key3->rx.buf.channel_kfifo ),
											CONFIG_CONTI_VUCDEV_KEY3_PROTID ) > 0 )
					{
						rtpdev_key3->rx.buf.flag = BUF_FILLED;
						wake_up_interruptible(&(rtpdev_key3->rx.wait_q));
						rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_RCVD, CONFIG_CONTI_VUCDEV_KEY3_PROTID);
					}
					else
					{
						kmod_trace(RTP_DISP_E"can't write to channel = 0x%x", CONFIG_CONTI_VUCDEV_KEY3_PROTID);
					}
					up(&(rtpdev_key3->rx.sem));
				}
				else
				{
					rtp_mon_atomic_inc_channel_messages_lost(CONFIG_CONTI_VUCDEV_KEY3_PROTID);
				}
			}
		}/*(channel_id == CONFIG_CONTI_VUCDEV_KEY_PROTID)*/
		else
		{
			down(&(rtpdev->rx.sem));
			/* if the message is sent over the communication test channel and message id is the one for delays measurement, add the t4 delay */
			if(channel_id == CONFIG_CONTI_VUCDEV_TEST_PROTID)
			{
				/* make sure that message is long enough to save the timestamps and that the correct command was sent */
				if ((len > RTP_CHANNEL_ID_INDEX + INDEX_NTW_DELAY_T4H) && (CMD_NTW_ECHO_TEST == payload[RTP_CHANNEL_ID_INDEX + INDEX_CMD_NTW])
					&& (SCMD_NTW_PERF == (int)payload[RTP_CHANNEL_ID_INDEX + INDEX_SCMD_NTW])
					&& (SCMD_NTW_PERF_DELAY == (int)payload[RTP_CHANNEL_ID_INDEX + INDEX_SCMD_NTW_PERF_TYPE]))
				{
					unsigned int t4 = 0;
					struct timespec ttms;
					getrawmonotonic(&ttms);
					t4 = 1000U * ttms.tv_sec + ttms.tv_nsec / 1000000U;
					payload[RTP_CHANNEL_ID_INDEX+INDEX_NTW_DELAY_T4L] = (char)(t4 & 0xFFU);
					payload[RTP_CHANNEL_ID_INDEX+INDEX_NTW_DELAY_T4H] = (char)((t4 >> 8) & 0xFFU);
				}
			}

			if( rtp_dispatch_trace( rtp_get_msg_pools(),
									payload + RTP_CHANNEL_ID_INDEX,
									len - (STL_HEADER_SIZE + STL_CRC_SIZE),
									&( rtpdev->rx.buf.channel_kfifo ),
									channel_id ) <= 0 )
			{
				int i = 0;
				kmod_trace(RTP_DISP_E"can't write to channel = 0x%x",channel_id);
				kmod_trace(RTP_DISP_E"can't write message:\t");
				for( i = 0; i < len; i++ )
				{
					kmod_trace(RTP_DISP_E"%02X",payload[i]);
				}
				kmod_trace(RTP_DISP_E"-----------------------------");
				retValue = FAIL;
			}
			else
			{
				rtpdev->rx.buf.flag = BUF_FILLED;
				if( is_stl_data == 0 )
				{
					/* for the moment STL data is not inserted in perf_rb(too big) */
					timestamp_rb_update(payload,len,_RECEIVED_BY_CLIENT);
				}
				wake_up_interruptible(&(rtpdev->rx.wait_q));
			}
			up(&(rtpdev->rx.sem));
		}
	}/*(rtpdev == NULL)*/
	else
	{
		rtp_mon_atomic_inc_channel_messages_lost(channel_id);
	}
	return retValue;
}

#if defined(CONFIG_ENABLE_SPY)
void rtp_spy_dispatch(unsigned int len, char payload[], char isRxData, char isRTPData )
{
	int channel_id = CONFIG_CONTI_VUCDEV_SPY_PROTID;
	struct rtp_device *rtpdev;
	unsigned int spy_payload_len = len;
	static char spy_frame[SPY_OVERHEAD + MAX_SPY_PAYLOAD];
	static ntw_spy_header *spy_header = (ntw_spy_header *)&spy_frame;
	int msg_ret = 0;

	cdbg_dbg_rtp(MOD_TAG, "rtp_spy_dispatch, [%s]:[%u] \n",__func__,__LINE__);

	rtpdev = rtp_get_device(channel_id);

	rtp_mon_increment_channel_indicator(RTP_CHAN_IND_FRAME_RCVD, channel_id);

	if( rtpdev != NULL )
	{
		down(&(rtpdev->rx.sem));

		spy_payload_len = len;
        if (spy_payload_len > MAX_SPY_PAYLOAD) {
            spy_payload_len = MAX_SPY_PAYLOAD;
        }
		/* free space in the shp */
        msg_ret = 0;
		while ((!shpSpaceAvailForMsg( rtp_get_msg_pools(), spy_payload_len + SPY_OVERHEAD, &( rtpdev->rx.buf.channel_kfifo ) )) &&
		       (shpCheckMessageAvailable(&( rtpdev->rx.buf.channel_kfifo )) == 0) &&
		       msg_ret >= 0) {
		    msg_ret = shpReadMessage( rtp_get_msg_pools(), spy_frame, SPY_OVERHEAD + MAX_SPY_PAYLOAD, &( rtpdev->rx.buf.channel_kfifo ), false);
		    if (msg_ret >= 0) {
		        rtp_mon_atomic_inc_channel_messages_lost(channel_id);
		    }
		}

		memcpy(spy_frame + SPY_OVERHEAD, payload, spy_payload_len);
		spy_header->is_rx = isRxData;
		spy_header->is_rtp = isRTPData;
		spy_header->frame_ts = jiffies_to_msecs(jiffies - INITIAL_JIFFIES);

		if( rtp_dispatch_trace( rtp_get_msg_pools(), spy_frame, spy_payload_len + SPY_OVERHEAD, &( rtpdev->rx.buf.channel_kfifo ), CONFIG_CONTI_VUCDEV_SPY_PROTID ) > 0 )
        {
		    rtpdev->rx.buf.flag = BUF_FILLED;
            wake_up_interruptible(&(rtpdev->rx.wait_q));
        }
        up(&(rtpdev->rx.sem));
	}
	else
	{
	    rtp_mon_atomic_inc_channel_messages_lost(channel_id);
        cdbg_err_rtp(MOD_TAG, "rtpdev structure is NULL");
	}
}

#define SPY_FORMAT_LEN 1024
#define HEX_BYTE_LEN 5
#define MS_IN_SEC 1000
#define SEC_IN_MIN 60
#define MS_IN_MIN (SEC_IN_MIN * MS_IN_SEC)
#define MIN_IN_HOUR 60
#define MS_IN_HOUR (MIN_IN_HOUR * MS_IN_MIN)

void rtp_spy_dump(const char *reason)
{
    int channel_id = CONFIG_CONTI_VUCDEV_SPY_PROTID;
    struct rtp_device *rtpdev;
    int msg_ret = 0;
    int i;

    static char spy_frame[SPY_OVERHEAD + MAX_SPY_PAYLOAD];
    static ntw_spy_header *spy_header = (ntw_spy_header *)&spy_frame;
    static char spy_message[SPY_FORMAT_LEN];
    unsigned long message_ms;
    char hex_byte[HEX_BYTE_LEN];
    int messages_found = 0;

    if (NULL != reason) {
        kmod_trace(RTP_DISP_W"Dumping rtp_spy buf reason %s", reason);
    }
    else {
        kmod_trace(RTP_DISP_W"Dumping rtp_spy buf");
    }

    timestamp_dump_all_entries(spy_message,SPY_FORMAT_LEN);
#ifdef LATENCY_RB
    latency_print_all_nodes();
#endif
    rtpdev = rtp_get_device(channel_id);

    if (rtpdev != NULL) {
        down(&(rtpdev->rx.sem));

        while ((shpCheckMessageAvailable(&( rtpdev->rx.buf.channel_kfifo )) == 0) &&
               (msg_ret >= 0)) {
            msg_ret = shpReadMessage( rtp_get_msg_pools(), spy_frame, SPY_OVERHEAD + MAX_SPY_PAYLOAD, &( rtpdev->rx.buf.channel_kfifo ), false);
            if (msg_ret > SPY_OVERHEAD) {
                message_ms = spy_header->frame_ts;
                snprintf(spy_message, SPY_FORMAT_LEN, "%02lu:%02lu:%02lu:%03lu", message_ms / MS_IN_HOUR, message_ms / MS_IN_MIN % MIN_IN_HOUR,
                                                                             message_ms / MS_IN_SEC % SEC_IN_MIN, message_ms % MS_IN_SEC);
                if (spy_header->is_rtp) {
                    strlcat(spy_message, " RTP", SPY_FORMAT_LEN);
                }
                else {
                    strlcat(spy_message, " STL", SPY_FORMAT_LEN);
                }

                if (spy_header->is_rx) {
                    strlcat(spy_message, " RX", SPY_FORMAT_LEN);
                }
                else {
                    strlcat(spy_message, " TX", SPY_FORMAT_LEN);
                }

                for (i = SPY_OVERHEAD; i < msg_ret; i++) {
                    snprintf(hex_byte, HEX_BYTE_LEN, " %02x", spy_frame[i]);
                    strlcat(spy_message, hex_byte, SPY_FORMAT_LEN);
                }

                kmod_trace(RTP_DISP_W"%s", spy_message);
                messages_found++;
            }
        }
        if (0 == messages_found) {
            kmod_trace(RTP_DISP_W"No messages in rtp_spy to dump");
        }

        snprintf(spy_message, SPY_FORMAT_LEN, "RTP_TRANSMIT_GROUP_LENGTH = %d", rtp_mon_get_tx_length());
        kmod_trace(RTP_DISP_W"%s", spy_message);
        up(&(rtpdev->rx.sem));
    }
    else {
        kmod_trace(RTP_DISP_W"rtp_spy dev is null");
    }
}
#endif

void rtp_canspy_dispatch(unsigned int len, char payload[], char isRxData )
{
	int channel_id;
	struct rtp_device *rtpdev;
	int ret;

	//The data is comming in with an rtp header and a checksum,
	//don't need to send these bytes,only the payload
	ret = rtp_canspy_push_message( payload + RTP_PAYLOAD_START_INDEX, len - RTP_OVERHEAD, isRxData );
	if( ret > 0 )
	{
		channel_id = CONFIG_CONTI_VUCDEV_CANSPY_PROTID;

		rtpdev = rtp_get_device(channel_id);

		if( rtpdev != NULL )
		{
			down(&(rtpdev->rx.sem));
			rtpdev->rx.buf.flag = BUF_FILLED;
			wake_up_interruptible(&(rtpdev->rx.wait_q));
			up(&(rtpdev->rx.sem));
		}
		else
		{
			cdbg_err_rtp(MOD_TAG, "rtpdev structure is NULL");
		}
	}
}

static int rtp_dispatch_trace( SHARED_POOL_MAP * const pool_map,
                     const unsigned char * message,
                     const u16 msg_length,
                     struct kfifo *channel_kfifo, int channel_id )
{
    int channel_free_space, channel_index;
    int ret_val = shpWriteMessage( pool_map, message, msg_length, channel_kfifo );
    channel_index = rtp_get_device_index(channel_id);
    channel_free_space = kfifo_avail( channel_kfifo );
    if (ret_val == msg_length) {
        if ((channel_index >= 0) && (channel_index < MAX_NUM_CHANNELS))
        {
            rtp_mon_atomic_update_space_avail(RTP_BUF_IND_DEVICE_FREE_SPACE + channel_index, channel_free_space);
        }
        else
        {
            kmod_traceL(RTP_DISP_W"Channel index out of bounds %d from %x in %s magic %02X%02X", channel_index, channel_id, pool_map->pool_name, message[0], message[1] );
        }
    }
    else {
        if ((channel_index >= 0) && (channel_index < MAX_NUM_CHANNELS))
        {
            rtp_mon_atomic_inc_messages_lost(RTP_BUF_IND_DEVICE_FREE_SPACE + channel_index);
        }
        else
        {
            kmod_traceL(RTP_DISP_W"Channel index out of bounds %d from %x in %s magic %02X%02X", channel_index, channel_id, pool_map->pool_name, message[0], message[1] );
        }
    }
    return ret_val;
}
