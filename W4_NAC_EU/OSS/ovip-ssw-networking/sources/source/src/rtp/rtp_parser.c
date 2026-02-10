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

#include "rtp_parser.h"
#include "inc/rtp_mon.h"
#include <linux/kthread.h>
#include <inc/perf_rb.h>
#include <inc/conti_dbg.h>
#include <linux/sched.h>
#include <linux/sched/rt.h>
#include <linux/kmod_tracing.h>
#include <inc/latency_rb.h>
#define MOD_TAG  "RTP_PARSER"
#define RTPP_E	 KERN_ERR"rtpp: "

static int parser_state;
struct task_struct *rtp_parser_ts;	
static char rtp_parser_buf[RTP_ONEFRAME];
static int dispatchFailFlag;
static unsigned long userdata_frames_received=0;
static unsigned long nack_frames_received=0;

#ifdef LATENCY_RB
#define RTP_PARSER_NODE_NAME		"RTP_PARSER"
#define RTP_PARSER_EVENT_COUNT 8
static char *g_rtp_parser_event_table[RTP_PARSER_EVENT_COUNT] =
{
	"RTP_PRS_SLEEP",
	"RTP_PRS_WOKEUP",
	"RTP_PRS_SPY_DISPATCH",
	"RTP_PRS_CANSPY_DISPATCH",
	"RTP_PRS_ADMIN_PARSER",
	"RTP_PRS_ADMIN_CHECK",
	"RTP_PRS_DISPATCH",
	"RTP_PRS_NACK"
};

typedef enum
{
	RTP_PRS_SLEEP = 0,
	RTP_PRS_WOKEUP,
	RTP_PRS_SPY_DISPATCH,
	RTP_PRS_CANSPY_DISPATCH,
	RTP_PRS_ADMIN_PARSER,
	RTP_PRS_ADMIN_CHECK,
	RTP_PRS_DISPATCH,
	RTP_PRS_NACK
}RTP_PARSER_EVENT;

static int g_rtp_parser_event_node = -1;
#endif

void rtp_parser_init(void)
{
	struct sched_param 		param = { .sched_priority = MAX_RT_PRIO - 3 };

#ifdef LATENCY_RB
	g_rtp_parser_event_node = latency_rb_add_node(RTP_PARSER_EVENT_COUNT,RTP_PARSER_NODE_NAME,g_rtp_parser_event_table);
#endif
	rtp_parser_set_state(DISABLE);
	rtp_parser_ts = kthread_run(rtp_parser, NULL, "rtp_parser");
	if(IS_ERR(rtp_parser_ts))
	{
		printk(KERN_ERR"ntw: cannot create rtp_parser\n");
	}
	else
	{
		if( sched_setscheduler(rtp_parser_ts, SCHED_FIFO, &param) )
		{
			printk(KERN_ERR"ntw: cannot set rtp_parser scheduling policy\n");
		}
	}
}

int rtp_parser_get_crc(unsigned int len, char msg[])
{
	int tmp_crc_type,i;
	unsigned int checksum = 0;

	tmp_crc_type = rtp_admin_get_crc_type();
	if (XOR_CRC == tmp_crc_type)
	{
		for (i = 0; i <= len; i++)
		{
			checksum = checksum ^ msg[i];
		}
	}
	else
	{
		if (SUM_CRC == tmp_crc_type)
		{
			for (i = 0; i <= len; i++)
			{
				checksum += msg[i];
			}
			checksum = ApplyTag(checksum);
		}
	}
	return checksum;
}

int rtp_parser(void *data)
{
	int checksum_index = 0, protocol_id = 0;
	unsigned int total_checksum = 0, frame_len = 0, overhead = 0;
	int retval =0;
	int i;
	int dispatchStatus;
	int buflen;
	int cpt;int cpt2;
	int channel_id;

	while (1)
	{
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_SLEEP);
#endif
		frame_len = pqmgr_read( rtp_get_receive_group(), rtp_parser_buf, RTP_ONEFRAME, NULL);
#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_WOKEUP);
#endif

		timestamp_rb_update(rtp_parser_buf,frame_len,_PQMGR_RECEIVE_READ_STEP);
		channel_id = rtp_parser_buf[RTP_CHANNEL_ID_INDEX];
#if defined(CONFIG_ENABLE_SPY)
		if( frame_len > 0 )
		{
			//send the data to the spy device for debugging
			rtp_spy_dispatch(frame_len,rtp_parser_buf, SPY_RX, SPY_RTP);
		}
#endif

#ifdef LATENCY_RB
		latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_SPY_DISPATCH);
#endif
		protocol_id=rtp_parser_buf[RTP_FRAME_INDEX] & 0xE0;
		protocol_id=protocol_id>>5;
		if ((protocol_id == RTP_SYNC_FRAME_OVIP) && (NOTSET_CRC == rtp_admin_get_crc_type()))
		{
			if (rtp_parser_buf[RTP_ADMIN_PAYLOAD_INDEX] == rtp_parser_buf[RTP_FRAME_INDEX])
			{
				rtp_admin_set_crc_type(XOR_CRC);
			}
			if (rtp_parser_buf[RTP_ADMIN_PAYLOAD_INDEX] == ApplyTag(rtp_parser_buf[RTP_FRAME_INDEX]))
			{
				rtp_admin_set_crc_type(SUM_CRC);
			}
			printk(KERN_INFO"Set CRC to %d\n", rtp_admin_get_crc_type());

		}
		if ((protocol_id == RTP_SYNC_FRAME_OVIP)||(protocol_id == RTP_ACK_FRAME_OVIP)||(protocol_id == RTP_NACK_FRAME_OVIP))//EMA20120719
		{
			overhead =   SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE + CHECKSUM_BYTE;
			if (protocol_id == RTP_NACK_FRAME_OVIP) nack_frames_received++;
		}
		else
		{
	    	//collect only the CAN messages and send them to the circular buffer
			if( ( channel_id & RTP_GET_REALCHNLID ) == CONFIG_CONTI_VUCDEV_CAN_PROTID )
			{
				rtp_canspy_dispatch(frame_len, rtp_parser_buf, SPY_RX );
			}
#ifdef LATENCY_RB
			latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_CANSPY_DISPATCH);
#endif
			overhead =   SOF_BYTE + FRAME_CONTROL_BYTE + PAYLOAD_LEN_BYTE + PROT_ID_BYTE + CHECKSUM_BYTE;
			userdata_frames_received++;
		}

		for (i=0;i<=rtp_parser_buf[RTP_LENGTH_INDEX] + overhead;i++)
		{
			cdbg_dbg_rtp_pars(MOD_TAG, "parser received : buf[%d]=0%02x \n",i,rtp_parser_buf[i]);
		}

		if ((frame_len > 0) && ((rtp_parser_buf[RTP_LENGTH_INDEX] + overhead) >= frame_len))
		{
			cdbg_info(MOD_TAG, "OK length : %d>0 and <=%d+%d \n",frame_len,rtp_parser_buf[RTP_LENGTH_INDEX],overhead);
			if (rtp_parser_buf[RTP_LENGTH_INDEX] <= (CONFIG_CONTI_RTP_MAX_PAYLOAD_LENGTH))
			{
				cdbg_info(MOD_TAG, "Ok PAYLOAD_SIZE %d\n",CONFIG_CONTI_RTP_MAX_PAYLOAD_LENGTH);

				total_checksum = rtp_parser_get_crc(rtp_parser_buf[RTP_LENGTH_INDEX] + 1, &rtp_parser_buf[RTP_FRAME_INDEX]);

				checksum_index = RTP_LENGTH_INDEX + rtp_parser_buf[RTP_LENGTH_INDEX]+1;
				cdbg_dbg_rtp_pars(MOD_TAG, "checksum : calculated => 0%02x , received => 0%02x for frame whose payload is %c and checksum index is : %d\n",total_checksum,rtp_parser_buf[checksum_index],rtp_parser_buf[5],checksum_index);
				if (total_checksum == rtp_parser_buf[checksum_index])
				{
				    rtp_mon_increment_indicator(RTP_INDICATOR_CRC_OK);
				    cdbg_dbg_rtp_pars(MOD_TAG, "protocol_id : %d , RTP_SYNC_FRAME_OVIP %d \n",protocol_id,RTP_SYNC_FRAME_OVIP);
					if ((protocol_id == RTP_SYNC_FRAME_OVIP)||(protocol_id ==RTP_ACK_FRAME_OVIP)||(protocol_id ==RTP_NACK_FRAME_OVIP))
					{
						cdbg_dbg_rtp_pars(MOD_TAG, "entering rtp_admin_parser with %d , length %d \n",rtp_parser_buf[RTP_FRAME_INDEX],rtp_parser_buf[RTP_LENGTH_INDEX]);
						buflen=sizeof(rtp_parser_buf)/sizeof(char);
						for (cpt=0;cpt<10;cpt++)
						{
							cdbg_dbg_rtp_pars(MOD_TAG, "rtp_parser_buf[%d]=0%02x \n",cpt,rtp_parser_buf[cpt]);
						}
						rtp_admin_parser(rtp_parser_buf[RTP_FRAME_INDEX], frame_len, rtp_parser_buf);//EMA20120702 RTP_FRAME_INDEX instead of payload index!
#ifdef LATENCY_RB
						latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_ADMIN_PARSER);
#endif
					}
					else
					{
						if (parser_state == ENABLE)
						{
							if (OK == rtp_admin_check_ifn(rtp_parser_buf[RTP_FRAME_INDEX], channel_id & RTP_GET_REALCHNLID ))
							{
#ifdef LATENCY_RB
								latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_ADMIN_CHECK);
#endif
								/* Modification done by Karim after modification of rtp_dispatch prototype */
								dispatchStatus= rtp_dispatch(frame_len, rtp_parser_buf, 0);
#ifdef LATENCY_RB
								latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_DISPATCH);
#endif
								if (FAIL==dispatchStatus)
								{
									cdbg_err_rtp(MOD_TAG, "!!! --- dispatch Failed!....\n");
									dispatchFailFlag=1;
									cdbg_err_rtp(MOD_TAG, "beware, protocol ID : 0%02x :: protocol_id 0%02x\n",rtp_parser_buf[RTP_CHANNEL_ID_INDEX],protocol_id);
									cdbg_err_rtp(MOD_TAG, "checksumcalc :0%02x :: checksumrec :0%02x\n",total_checksum,rtp_parser_buf[checksum_index]);
									buflen=sizeof(rtp_parser_buf)/sizeof(char);
									for (cpt=0;cpt<buflen;cpt++)
									{
										if (0!=rtp_parser_buf[cpt]) cdbg_err_rtp(MOD_TAG, "rtp_parser_buf[%d]=0%02x \n",cpt,rtp_parser_buf[cpt]);
									}
								}
							}
							else
							{
								cdbg_err_rtp(MOD_TAG, "Data is discarded.");
								cdbg_dbg_rtp_pars(MOD_TAG, "rtp_parser_buf frame NOK IFN\n");
								for (cpt2=0;cpt2<(rtp_parser_buf[3]+4);cpt2++)
								{
									cdbg_dbg_rtp_pars(MOD_TAG, "rtp_parser_buf[%d]=0%02x \n",cpt2,rtp_parser_buf[cpt2]);
								}
								cdbg_err_rtp(MOD_TAG, "!!! --- Data is discarded.\n");
							}
						}
						else
						cdbg_warn(MOD_TAG, "RTP synchronization in progress... Data received discarded.");
					}
				}
				else
				{
					rtp_admin_send_nack(channel_id & RTP_GET_REALCHNLID);
#ifdef LATENCY_RB
					latency_rb_mark_event(g_rtp_parser_event_node, RTP_PRS_NACK);
#endif
				cdbg_err_rtp(MOD_TAG, "Checksum %02x is incorrect. Cannot Dispatch!", rtp_parser_buf[checksum_index]);
				rtp_mon_increment_indicator(RTP_INDICATOR_CRC_ERR);
				}
			}
			else
			{
				cdbg_err_rtp(MOD_TAG, "Payload size exceed %d bytes.", CONFIG_CONTI_RTP_MAX_PAYLOAD_LENGTH);
			}

		}
		total_checksum = 0;
		if (kthread_should_stop())
		{
		break;
		}
	}
return retval;
}

void rtp_parser_set_state(int state)
{
	parser_state = state;
        cdbg_dbg_rtp_pars(MOD_TAG, "parser_state = %d", parser_state);
}

void rtp_parser_cleanup(void)
{
	kthread_stop(rtp_parser_ts);
}

int getdispatchFailFlag()
{
    return dispatchFailFlag;
}

unsigned long get_frames_received(void)
{
	return userdata_frames_received;
}

unsigned long get_nacks_received(void)
{
	return nack_frames_received;
}

