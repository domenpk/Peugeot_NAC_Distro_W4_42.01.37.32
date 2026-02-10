/*
 * LVDS Driver Wave1_5 : Can - LVDS Gateway.
 * For more details look to LVDS_Network_Layer design object under LVDS_CAN_GATEWAY.
 *
 * Copyright (c) Continental AG and subsidiaries 2013,2014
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
 *  Changes History:
 *  Date               Author                   Reason
 *  14.10.2015	       Lavinia Dumitru          Takeover Wave1 OvipRbt#42961:SSW:LVDS:Gateway: frame is wrongly send to display in case of not consecutive frames
 *  07.07.2015         Olivia Popa              ICC support
 *  07.11.2014         Olivia Popa              Merge on WAVE1_5 from SOP2
 *  03.11.2014         Mihaela Carp             OvipRbt#24058 : Review findings from lvds_gateway_receive function
 *  25.10.2014         Ionut Lismanu            Improvement of Gateway receive policy (OvipRbt#23520)
 *  29.08.2014         Olivia POPA              Added gateway filter
 *  25.07.2014         Alexandru OANA           Replaced printk with DLT logs
 *  29.04.2014         Alexandru OANA           Discard frames when in COM_OFF
 *  03.02.2014         Andrei Zanoaga           updated to reject unknown vuc frames
 *  09.12.2013         Andrei Zanoaga           minor changes
 *  25.11.2013         Andrei Zanoaga           fixes: fix buffer overflow. changed data format to little endian for size and can id
 *  18.09.2013         Andrei Zanoaga           fixes: configurable max size, raw data init send, discarding of msg, segm upstream
 *  13.09.2013         Andrei Zanoaga           first version
 */

#include <asm/unistd.h>
#include <net/sock.h>
#include <linux/syscalls.h>
#include <linux/net.h>
#include <net/af_unix.h>
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <linux/sched.h>
#include <linux/ioport.h>
#include <linux/init.h>
#include <linux/console.h>
#include <linux/sysrq.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/rational.h>
#include <linux/slab.h>
#include <asm/irq.h>
#include <lvds_timer.h>
#include <lvds_io.h>
#include <mx6_lvds_uart.h>
#include <lvds_msgsch.h>
#include <lvds_touchscreen.h>
#include <linux/kthread.h>
#include <linux/fs.h>
#include <lvds_serial_link.h>
#include "lvds_trace.h"
#include "lvds_gateway.h"

/* start LOG & TRACE */
#define LOG_ID_GATEWAY_SEND                                 ( LOG_START_GATEWAY + 0  )
#define LOG_ID_GATEWAY_RECEIVE                              ( LOG_START_GATEWAY + 1  )

#define LOG_GATE_WRITE_RTP                                  ( LOG_START_GATEWAY + 2  )

#define LOG_ID_GATE_NO_UPSTREAM                             ( LOG_START_GATEWAY + 3 )
#define LOG_ID_GATE_NO_UPSTREAM_TEXT                        "GATE:NO_UPSTREAM"

#define LOG_ID_GATE_UNEXPECTED_FRAME                        ( LOG_START_GATEWAY + 4 )

#define LOG_ID_GATE_UNEXPECTED_FRAME_SIZE                   ( LOG_START_GATEWAY + 5 )

#define LOG_GATE_ERR_WRITE_RTP                              (LOG_START_GATEWAY +  6 )

#define LOG_GATE_UPSTREAM_SEND_ERROR                        ( LOG_START_GATEWAY + 7 )
#define LOG_GATE_UPSTREAM_SEND_ERROR_TEXT                   "GATE:UP_SEND %i "

#define LOG_GATE_DOWNSTREAM_RECV_ERROR                      ( LOG_START_GATEWAY + 8 )
#define LOG_GATE_DOWNSTREAM_RECV_ERROR_TEXT                 "GATE:DWN_RCV %i "

#define LOG_GATE_DOWNSTREAM_SEND_ERROR                      ( LOG_START_GATEWAY + 9 )
#define LOG_GATE_DOWNSTREAM_SEND_ERROR_TEXT                 "GATE:DWN_SND %i "

#define LOG_GATE_UPSTREAM_DISCARDING_MSG                    ( LOG_START_GATEWAY + 10 )
#define LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT               "GATE:DISCARD_MSG"

#define LOG_GATE_UPSTREAM_RECV_ERROR                        ( LOG_START_GATEWAY + 11 )
#define LOG_GATE_UPSTREAM_RECV_ERROR_TEXT                   "GATE:UP_RECV %i "

#define LOG_GATE_UPSTREAM_SEND_READY_ERROR                  ( LOG_START_GATEWAY + 12 )
#define LOG_GATE_UPSTREAM_SEND_READY_ERROR_TEXT             "GATE:RDY_ERR %i "

#define LOG_GATE_UPSTREAM_SENDING                           ( LOG_START_GATEWAY + 13 )
#define LOG_GATE_UPSTREAM_SENDING_TEXT                      "GATE:UP__SENDING"

#define LOG_GATE_DOWNSTREAM_RECV_OK                         ( LOG_START_GATEWAY + 14 )
#define LOG_GATE_DOWNSTREAM_RECV_OK_TEXT                    "GATE:DOWN_RECV__"

#define LOG_GATE_DOWNSTREAM_SENDING                         ( LOG_START_GATEWAY + 15 )
#define LOG_GATE_DOWNSTREAM_SENDING_TEXT                    "GATE:DWN_SENDING"

#define LOG_GATE_MISC_LOGGING                              ( LOG_START_GATEWAY + 16 )
#define LOG_GATE_MISC_LOGGING_CANNOT_CR_WQ_TEXT            "CANNOT_CREATE_WQ"
#define LOG_GATE_MISC_LOGGING_STARTING_CAN_LVDS_GW_TEXT    "STRT_CAN_LVDS_GW"
#define LOG_GATE_MISC_LOGGING_CANNOT_CR_MT_TEXT            "CANNOT_CREATE_MT"

#define LOG_GATE_MSG_NOT_SENT                              ( LOG_START_GATEWAY + 17 )
#define LOG_GATE_MSG_NOT_SENT_TEXT                         "GATE:MSG_NOTSENT"

#define LOG_GATE_ICC                                       ( LOG_START_GATEWAY + 18 )
#define LOG_GATE_ICC_SOCK_CREATE_TEXT                      "GATE:SK_CR   %i "
#define LOG_GATE_ICC_SOCK_CREATE_ERR_TEXT                  "GATE:SKCR_ER %i "
#define LOG_GATE_ICC_SOCK_CNN_ERR_TEXT                     "GT:SK_CNN_ER %i "
#define LOG_GATE_ICC_SOCK_CNN_TEXT                         "GATE:SK_CNN  %i "
#define LOG_GATE_ICC_RTP_CNN_TEXT                          "GATE:RTP_CNN_OK "
#define LOG_GATE_ICC_RTP_CNN_ERR_TEXT                      "GATE:RTP_CNN_ERR"
#define LOG_GATE_ICC_SOCK_BIND_ERR_TEXT                    "GT:SK_BND_ER %i "
#define LOG_GATE_ICC_SOCK_BIND_TEXT                        "GT:SK_BIND   %i "
#define LOG_GATE_ICC_SEND_RAW_RESULT_TEXT                  "GT:SND_RAW_R %i "
#define LOG_GATE_ICC_SEND_RAW_MX_TEXT                      "GT:SND_RAWMX %i "
#define LOG_GATE_ICC_SEND_MX_TEXT                          "GATE:SND_MX  %i "
#define LOG_GATE_ICC_SEND_RESULT_TEXT                      "GATE:SND_RES %i "
#define LOG_GATE_ICC_RECV_RESULT_1ST_TEXT                  "GT:RCV_1RES  %i "
#define LOG_GATE_ICC_RECV_RESULT_2ND_TEXT                  "GT:RCV_2RES  %i "
#define LOG_GATE_ICC_RECV_READ_ERR_SINGLE_TEXT             "GT:READ_ERR_SGL "
#define LOG_GATE_ICC_RECV_ERR_READ_VUC_SINGLE_TEXT         "GT:RD_ER_VUC_SGL"
#define LOG_GATE_ICC_RECV_ERR_UNKNOWN_OPCODE_TEXT          "GT:RD_ER_UKN_OP "
#define LOG_GATE_ICC_RECV_MSG_SIZE_TOO_LARGE_TEXT          "GT:RD_ER_LARGEMS"
#define LOG_GATE_ICC_RECV_ERR_UNEXPECTED_CAN_ID_TEXT       "GT:RD_ER_CAN_ID "
#define LOG_GATE_ICC_RECV_ERR_READ_ERR_CONSEC_TEXT         "GT:RD_ER_RD_CONS"
#define LOG_GATE_ICC_RECV_ERR_BAD_FRAME_TEXT               "GT:RD_ER_BAD_FRM"
#define LOG_GATE_ICC_RECV_ERR_READ_VUC_OVERFLOW_TEXT       "GT:RD_ER_VUC_OVF"
#define LOG_GATE_ICC_RECV_ERR_READ_VUC_CONSEC_TEXT         "GT:RD_ER_VUC_CNS"
#define LOG_GATE_ICC_SOCK_DIAG_CREATE_TEXT                 "GT:SKDG_CR   %i "
#define LOG_GATE_ICC_SOCK_DIAG_CREATE_ERR_TEXT             "GT:SKDG_CRER %i "
#define LOG_GATE_ICC_SOCK_DIAG_CNN_ERR_TEXT                "GT:SKDG_CNER %i "
#define LOG_GATE_ICC_SOCK_DIAG_CNN_TEXT                    "GT:SKDG_CNN  %i "
#define LOG_GATE_ICC_SOCK_DIAG_BIND_ERR_TEXT               "GT:SKDG_BDER %i "
#define LOG_GATE_ICC_SOCK_DIAG_BIND_TEXT                   "GT:SKDG_BIND %i "







/* end log & trace */

#define             GATE_RETRY_INTERVAL                                     10      //ms
#define             GATE_RETRY_INTERVAL_STARTUP                             900     //ms
static int          GATE_MAX_ALLOWED_MSG_SIZE                             = 600;  //bytes
#define             GATE_MAX_ALLOWED_MSG_SIZE_DEFAULT                       600     //bytes
#define             DIAG_RESPONSE_ENABLED                                   0
#define             DIAG_RESPONSE_OPTION_ENABLED                            0



#define  VUC_RTP_DEV                "/dev/vuc_lvds"
/*for ICC test*/
//#define  SOCK_TX                    "/var/run/INC/Radio.txSocket"
//#define  SOCK_RX                    "/var/run/INC/Radio.rxSocket"
//#define  SOCK_DIAG_TX                    "/var/run/INC/Radio.txSocket"
//#define  SOCK_DIAG_RX                    "/var/run/INC/Radio.rxSocket"

/*/dev/vuc_lvds*/
#define  SOCK_TX                    "/var/run/INC/LVDS.txSocket"
#define  SOCK_RX                    "/var/run/INC/LVDS.rxSocket"
/*/dev/vuc_dia*/
#define  SOCK_DIAG_TX                    "/var/run/INC/Diagnosis.txSocket"
#define  SOCK_DIAG_RX                    "/var/run/INC/Diagnosis.rxSocket"

#define  SUN_MAX (sizeof(struct sockaddr_un) - sizeof (sa_family_t))
#define  INVALID_FD_SOCK            (-1)


struct __attribute__ ((__packed__)) lvds_gateway_message
{
    unsigned char  ChnId;
    unsigned char  OpCode;
    unsigned short message_size;
    unsigned char  frame_no_and_last_frame_no;
    unsigned short can_id; /* is sent together with each frame*/

    unsigned char  message[UPSTREAM_MAX_DATA_SIZE];
};  // 251 bytes. WARNING: do not change order.


struct __attribute__ ((__packed__)) lvds_gateway_ready_message
{
    unsigned char   ChnId;
    unsigned char   OpCode;
    unsigned int    versionID;
};

static struct lvds_gateway_message         msg={0};


struct lvds_gateway_settings
{
    atomic_t        Disabled;
    atomic_t        StateChanged;
    unsigned char   GatewayState;           // TODO: make atomic
    unsigned int    GatewayFilter;
    unsigned int    GatewayFilterOption;
    int             (*lvds_gateway_send_raw)(const unsigned char* sendBuf, signed short sendSize);
    int             (*lvds_gateway_send)(const unsigned char* sendBuf,signed short sendSize);
    int             (*lvds_gateway_receive)(unsigned char* recvBuf, signed int* out_recvSizeMax);
};

/* function prototypes  */
static void     lvds_gateway_structure_init(void);
static int      lvds_gateway_send_raw_ICC(const unsigned char* sendBuf, signed short sendSize);
static int      lvds_gateway_send_raw_RTP(const unsigned char* sendBuf, signed short sendSize);
static int      lvds_gateway_send_ICC(const unsigned char* sendBuf,signed short sendSize);
static int      lvds_gateway_send_RTP(const unsigned char* sendBuf,signed short sendSize);
static int      lvds_gateway_receive_ICC(unsigned char* recvBuf, signed int* out_recvSizeMax);
static int      lvds_gateway_receive_RTP(unsigned char* recvBuf, signed int* out_recvSizeMax);
static void     fill_gate_ready(struct lvds_gateway_ready_message *current_msg);
int             lvds_gateway_main(void* EntryParam);
int static inline gate_IsDownstreamDisabled(void);
bool DiagVucSocketConnect(void);

/* end function prototypes */

static struct lvds_gateway_settings can_lvds_gw_instance;

/*socket*/
struct socket *incSocket = NULL;
struct socket *incDiagSocket = NULL;
int fdSock = INVALID_FD_SOCK;
int fdDiagSock = INVALID_FD_SOCK;
bool useICCDiag = false;


/**
 * Define this when testing the ICC.
 */

#define DEBUG_ICC

/**
 * @brief   Inits LVDS gateway structure.
 * @param   none
 * @return  none
 */
static void  lvds_gateway_structure_init(void)
{
    atomic_set(&can_lvds_gw_instance.Disabled,false );
    atomic_set(&can_lvds_gw_instance.StateChanged,true );
    can_lvds_gw_instance.GatewayState = GW_INVALID;
    can_lvds_gw_instance.GatewayFilter = DIAG_RESPONSE_ENABLED;
    can_lvds_gw_instance.GatewayFilterOption = DIAG_RESPONSE_OPTION_ENABLED;
    can_lvds_gw_instance.lvds_gateway_send_raw = &lvds_gateway_send_raw_RTP;
    can_lvds_gw_instance.lvds_gateway_send = &lvds_gateway_send_RTP;
    can_lvds_gw_instance.lvds_gateway_receive = &lvds_gateway_receive_RTP;

}


/**
 * @brief      Sends a raw stream of bytes to VUC via ICC.
 * @param[in]  sendBuf    data to be sent
 * @param[in]  sendSize   data size
 * @return     0 in case of success, gate error code otherwise
 */
static int lvds_gateway_send_raw_ICC(const unsigned char* sendBuf, signed short sendSize)
{
    mm_segment_t    old_fs;
    int werr;
    register int max_icc_size =  sendSize % UPSTREAM_MAX_FRAME_SIZE;
    struct msghdr  msgSkt;
    struct iovec   iov;


    if ((NULL == sendBuf) || (sendSize <= 0 ) || (sendSize > UPSTREAM_MAX_FRAME_SIZE))
    {
        /* incorrect params */
        return GATE_ERR_ICC_INVALID_PARAMS;
    }

    msgSkt.msg_name = 0;
    msgSkt.msg_namelen = 0;
    msgSkt.msg_iov  = &iov;
    msgSkt.msg_iovlen = 1;
    msgSkt.msg_control = NULL;
    msgSkt.msg_controllen = 0;
    msgSkt.msg_flags = MSG_WAITALL;//0/*MSG_DONTWAIT    MSG_WAITALL*/;

    iov.iov_base = (char*)sendBuf;
    iov.iov_len = (__kernel_size_t) max_icc_size;

    old_fs = get_fs();
    set_fs(KERNEL_DS);

    werr = sock_sendmsg(incSocket, &msgSkt, max_icc_size);

    set_fs(old_fs);

#ifdef DEBUG_ICC
    LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SEND_RAW_RESULT_TEXT,werr) ),LOG_MAX(sizeof(LOG_GATE_ICC_SEND_RAW_RESULT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SEND_RAW_MX_TEXT,max_icc_size) ),LOG_MAX(sizeof(LOG_GATE_ICC_SEND_RAW_MX_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
#endif

    if ( max_icc_size  != werr )
    {
        werr =  GATE_ERR_ICC_WRITE;
        LVDS_TRACE(LOG_GATE_WRITE_RTP, LOG_ERROR(LOG_GATE_WRITE_RTP),((const unsigned int*)sendBuf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
    }
    else
    {
        werr = 0;
    }

    return werr;
}
/**
 * @brief      Sends a raw stream of bytes to VUC via RTP.
 * @param[in]  sendBuf    data to be sent
 * @param[in]  sendSize   data size
 * @return     0 in case of success, gate error code otherwise
 */
static int lvds_gateway_send_raw_RTP(const unsigned char* sendBuf, signed short sendSize)
{
    struct file*        PF=NULL;
    mm_segment_t    old_fs;
    int werr;
    register int max_rtp_size =  sendSize % UPSTREAM_MAX_FRAME_SIZE;

    if ((NULL == sendBuf) || (sendSize <= 0 ) || (sendSize > UPSTREAM_MAX_FRAME_SIZE))
    {
        /* incorrect params */
        return GATE_ERR_INVALID_PARAMS;
    }

    PF = filp_open( VUC_RTP_DEV
            ,O_WRONLY
            ,0);

    if( IS_ERR_OR_NULL(PF)  || (NULL == PF->f_op ))
    {
        return GATE_ERR_MISSING_UPSTREAM_NET;
    }

    old_fs = get_fs();
    set_fs(KERNEL_DS);

    werr = PF->f_op->write(PF, (const char*) sendBuf, max_rtp_size  , &PF->f_pos );

    if ( max_rtp_size  != werr )
    {
        werr =  GATE_ERR_WRITE_RTP;
        LVDS_TRACE(LOG_GATE_WRITE_RTP, LOG_ERROR(LOG_GATE_WRITE_RTP),((const unsigned int*)sendBuf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
    }
    else
    {
        werr = 0;
    }

    set_fs(old_fs);
    filp_close(PF,NULL);

    return werr;
}


/**
 * @brief           Sending messages thru gateway with ICC.
 * @param[in]       sendBuf    message buffer
 * @param[in, out]  sendSize   message size
 * @return          0 on success, gate error code otherwise
 */
static int  lvds_gateway_send_ICC(const unsigned char* sendBuf,signed short sendSize)
{
    int crnt_icc_seg,crnt_msg_offset,icc_segments,crnt_send_offset=0,werr,crnt_msg_size;
    mm_segment_t    old_fs;
    struct msghdr   msgSkt;
    struct iovec    iov;

    if ((NULL == sendBuf) || (sendSize <= 0 ) || (sendSize > GATE_MAX_ALLOWED_MSG_SIZE))
    {
        /* incorrect params */
        return GATE_ERR_ICC_INVALID_PARAMS;
    }

    /* calculate number of ICC segments */

    /* ideal number of segments */
    icc_segments =  ( ( (sendSize/UPSTREAM_MAX_DATA_SIZE) + ( (sendSize % UPSTREAM_MAX_DATA_SIZE) == 0 ? 0 : 1) ) -1 ); /* ICC [0..N] SEGMENTS */

    /* maximum possible segments */
    icc_segments = (icc_segments > LVDS_GATEWAY_MAX_SEGMENT_NO) ? (LVDS_GATEWAY_MAX_SEGMENT_NO) : icc_segments ;

    /* compose can frame */
    msg.can_id                  = LVDS_GATEWAY_KNOWN_CAN_ID_RESPONSE;
    msg.OpCode                  = LVDS_GATEWAY_RESPONSE;
    msg.ChnId                   = LVDS_GATEWAY_CHANNEL_ID;
    msg.message_size            = sendSize;            // this sends the incoming size even if this is not possible to be send. This should be a signal to upstream that there is a possible problem with messge validity


    for (crnt_icc_seg=0;crnt_icc_seg<=icc_segments;crnt_icc_seg++ ) /* total = (N+1) segments */
    {
        crnt_msg_size = (crnt_icc_seg < icc_segments ) ? (UPSTREAM_MAX_DATA_SIZE) : (sendSize % UPSTREAM_MAX_DATA_SIZE);

        for (crnt_msg_offset=0;crnt_msg_offset<crnt_msg_size;crnt_msg_offset++)
        {
            msg.message[crnt_msg_offset] = sendBuf[crnt_send_offset++];
        }

        msg.frame_no_and_last_frame_no = (crnt_icc_seg<<4) | (icc_segments);

        /* send message ICC*/

        msgSkt.msg_name = 0;
        msgSkt.msg_namelen = 0;
        msgSkt.msg_iov  = &iov;
        msgSkt.msg_iovlen = 1;  //point to be noted
        msgSkt.msg_control = NULL;
        msgSkt.msg_controllen = 0;
        msgSkt.msg_flags = MSG_WAITALL;//0/*MSG_DONTWAIT*/;

        iov.iov_base = (char*) &msg;
        iov.iov_len = (__kernel_size_t) crnt_msg_size+UPSTREAM_MIN_MSG_SIZE;

        old_fs = get_fs();
        set_fs(KERNEL_DS);

        werr = sock_sendmsg(incSocket, &msgSkt, crnt_msg_size+UPSTREAM_MIN_MSG_SIZE);

        set_fs(old_fs);

#ifdef DEBUG_ICC
        LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SEND_RESULT_TEXT,werr) ),LOG_MAX(sizeof(LOG_GATE_ICC_SEND_RESULT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SEND_MX_TEXT,crnt_msg_size+UPSTREAM_MIN_MSG_SIZE) ),LOG_MAX(sizeof(LOG_GATE_ICC_SEND_MX_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
#endif

        if (crnt_msg_size+UPSTREAM_MIN_MSG_SIZE != werr )
        {
            LVDS_TRACE(LOG_GATE_ERR_WRITE_RTP, LOG_ERROR(LOG_GATE_ERR_WRITE_RTP),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
            return GATE_ERR_ICC_WRITE;
        }

        /* send ok */
        LVDS_TRACE(LOG_ID_GATEWAY_SEND, LOG_DEBUG(LOG_ID_GATEWAY_SEND),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
    }


    return 0;
}


/**
 * @brief           Sending messages thru gateway with RTP.
 * @param[in]       sendBuf    message buffer
 * @param[in, out]  sendSize   message size
 * @return          0 on success, gate error code otherwise
 */
static int  lvds_gateway_send_RTP(const unsigned char* sendBuf,signed short sendSize)
{
    int crnt_rtp_seg,crnt_msg_offset,rtp_segments,crnt_send_offset=0,werr,crnt_msg_size;
    struct file * PF=NULL;
    //static struct lvds_gateway_message msg; /* one thread access only */
    mm_segment_t old_fs;


    if ((NULL == sendBuf) || (sendSize <= 0 ) || (sendSize > GATE_MAX_ALLOWED_MSG_SIZE))
    {
        /* incorrect params */
        return GATE_ERR_INVALID_PARAMS;
    }


    PF = filp_open( VUC_RTP_DEV
            ,O_WRONLY
            ,0);

    if( IS_ERR_OR_NULL(PF) || (NULL == PF->f_op ) )
    {
        return GATE_ERR_MISSING_UPSTREAM_NET;
    }

    /* calculate number of RTP segments */

    /* ideal number of segments */
    rtp_segments =  ( ( (sendSize/UPSTREAM_MAX_DATA_SIZE) + ( (sendSize % UPSTREAM_MAX_DATA_SIZE) == 0 ? 0 : 1) ) -1 ); /* RTP [0..N] SEGMENTS */

    /* maximum possible segments */
    rtp_segments = (rtp_segments > LVDS_GATEWAY_MAX_SEGMENT_NO) ? (LVDS_GATEWAY_MAX_SEGMENT_NO) : rtp_segments ;

    /* compose can frame */
    msg.can_id                  = LVDS_GATEWAY_KNOWN_CAN_ID_RESPONSE;
    msg.OpCode                  = LVDS_GATEWAY_RESPONSE;
    msg.ChnId                   = LVDS_GATEWAY_CHANNEL_ID;
    msg.message_size            = sendSize;            // this sends the incoming size even if this is not possible to be send. This should be a signal to upstream that there is a possible problem with messge validity


    for (crnt_rtp_seg=0;crnt_rtp_seg<=rtp_segments;crnt_rtp_seg++ ) /* total = (N+1) segments */
    {
        crnt_msg_size = (crnt_rtp_seg < rtp_segments ) ? (UPSTREAM_MAX_DATA_SIZE) : (sendSize % UPSTREAM_MAX_DATA_SIZE);

        for (crnt_msg_offset=0;crnt_msg_offset<crnt_msg_size;crnt_msg_offset++)
        {
            msg.message[crnt_msg_offset] = sendBuf[crnt_send_offset++];
        }

        msg.frame_no_and_last_frame_no = (crnt_rtp_seg<<4) | (rtp_segments);

        /* send message to RTP*/
        old_fs = get_fs();
        set_fs(KERNEL_DS);

        werr = PF->f_op->write(PF, (const char*) &msg,  (crnt_msg_size+UPSTREAM_MIN_MSG_SIZE), &PF->f_pos );


        if (crnt_msg_size+UPSTREAM_MIN_MSG_SIZE != werr )
        {
            LVDS_TRACE(LOG_GATE_ERR_WRITE_RTP, LOG_ERROR(LOG_GATE_ERR_WRITE_RTP),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
            set_fs(old_fs);
            filp_close(PF,NULL);
            return GATE_ERR_WRITE_RTP;
        }

        /* send ok */
        LVDS_TRACE(LOG_ID_GATEWAY_SEND, LOG_DEBUG(LOG_ID_GATEWAY_SEND),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
        set_fs(old_fs);
    }

    filp_close(PF,NULL);
    return 0;
}


/**
 * @brief           Receiving messages thru gateway with ICC.
 * @param[in]       recvBuf           message buffer
 * @param[in, out]  out_recvSizeMax   maximum message size
 * @return          0 on success, gate error code otherwise
 * @note
 *      The received message has the next structure( in this order):
 *                  ChnId                       - one byte
 *                  OpCode                      - one byte
 *                  message_size                - two bytes : LSB x 0xFF00, MSB x 0x00FF
 *                  frame_no_and_last_frame_no  - one byte  : current frame x 0xF0, last frame x 0x0F
 *                  can_id                      - two bytes : LSB x 0xFF00, MSB x 0x00FF
 *                  message                     - 1 to 244 bytes
 */
static int lvds_gateway_receive_ICC(unsigned char* recvBuf, signed int* out_recvSizeMax)
{
    int recv_offset=0,msg_offset,current_expected_frame=0,current_received_frame,last_frame=0,current_message_size;
    int msg_decreased_value = 0;
    mm_segment_t    old_fs;
    struct msghdr   msgSkt;
    struct iovec    iov;

    if ( (NULL == recvBuf) || (out_recvSizeMax == NULL))
    {
        /* incorrect params */
        return GATE_ERR_ICC_INVALID_PARAMS;
    }


    memset(&msg,0,sizeof(msg)); /* add padding  */

    msgSkt.msg_name = 0;
    msgSkt.msg_namelen = 0;
    msgSkt.msg_iov  = &iov;
    msgSkt.msg_iovlen = 1;
    msgSkt.msg_control = NULL;
    msgSkt.msg_controllen = 0;
    msgSkt.msg_flags = 0;

    iov.iov_base = (void *) &msg;
    iov.iov_len = (size_t) sizeof(msg);

    old_fs = get_fs();
    set_fs(KERNEL_DS);

    current_message_size = sock_recvmsg(incSocket, &msgSkt, sizeof(msg), MSG_WAITALL);//0/*MSG_DONTWAIT    MSG_WAITALL*/;

    set_fs(old_fs);

#ifdef DEBUG_ICC
    LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_RECV_RESULT_1ST_TEXT,current_message_size) ),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_RESULT_1ST_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
#endif

    /* valid message read ? */
    if (  UPSTREAM_MIN_MSG_SIZE  > current_message_size  )
    {

        if (current_message_size <0 )
        {
#ifdef DEBUG_ICC
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_READ_ERR_SINGLE_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_READ_ERR_SINGLE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
            /* Unexpected RTP error */
            return GATE_ERR_ICC_READ_ERR_SINGLE;
        }
        else
        {
#ifdef DEBUG_ICC
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_READ_VUC_SINGLE_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_READ_VUC_SINGLE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
            /* Unexpected VUC message */
            return GATE_ERR_ICC_READ_VUC_SINGLE;
        }
    }

    /* check opcode for validity */
    if ( msg.OpCode != LVDS_GATEWAY_MESSAGE)
    {
        // These are non segmented message frames that shall be processed imediately */

#ifdef DEBUG_ICC
        LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_UNKNOWN_OPCODE_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_UNKNOWN_OPCODE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
        /* common processing */
        return GATE_ERR_ICC_UNKNOWN_OPCODE;
    }

    if( *out_recvSizeMax < msg.message_size)
    {
#ifdef DEBUG_ICC
        LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_MSG_SIZE_TOO_LARGE_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_MSG_SIZE_TOO_LARGE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
        /*message size too large*/
        return GATE_ERR_ICC_MSG_SIZE_TOO_LARGE;
    }

    if (msg.can_id != LVDS_GATEWAY_KNOWN_CAN_ID_REQUEST )
    {
        // received an unexpected gateway can id request
#ifdef DEBUG_ICC
        LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_UNEXPECTED_CAN_ID_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_UNEXPECTED_CAN_ID_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
        /* nothing more to do in case of error.(dmesg) */
        return GATE_ERR_ICC_UNEXPECTED_CAN_ID;
    }
    else /* read ok */
    {
        LVDS_TRACE(LOG_ID_GATEWAY_RECEIVE, LOG_DEBUG(LOG_ID_GATEWAY_RECEIVE),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

        /* apply endianess conversion */
        *out_recvSizeMax = msg.message_size;

        msg_decreased_value = (int)&msg.message - (int)&msg.ChnId ;
    }

    last_frame             = msg.frame_no_and_last_frame_no & 0x0F;
    current_received_frame = (msg.frame_no_and_last_frame_no & 0xF0) >> 4;

    do
    {
        if ( current_expected_frame != current_received_frame )
        {
            static unsigned int print_buf[4];
            print_buf[0] =  current_received_frame;
            print_buf[1] =  current_expected_frame;
            print_buf[2] =  last_frame;
            print_buf[3] =  *out_recvSizeMax;

            LVDS_TRACE(LOG_ID_GATE_UNEXPECTED_FRAME, LOG_WARNING(LOG_ID_GATE_UNEXPECTED_FRAME),((unsigned int*)print_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
#ifdef DEBUG_ICC
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_BAD_FRAME_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_BAD_FRAME_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
            return GATE_ERR_ICC_BAD_FRAME;
        }

        /* check message size for each frame  */
        if (msg.message_size > UPSTREAM_MAX_MSG_SIZE)
        {
#ifdef DEBUG_ICC
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_READ_VUC_OVERFLOW_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_READ_VUC_OVERFLOW_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
            return GATE_ERR_ICC_READ_VUC_OVERFLOW;
        }

        for ( msg_offset = 0; msg_offset < ( current_message_size - msg_decreased_value ); msg_offset++ )
        {
            recvBuf[recv_offset++] = msg.message[msg_offset];
        }

        memset( &msg, 0, sizeof(msg) ); /* add padding */

        if ( current_received_frame < last_frame )
        {
            msgSkt.msg_name = 0;
            msgSkt.msg_namelen = 0;
            msgSkt.msg_iov  = &iov;
            msgSkt.msg_iovlen = 1;
            msgSkt.msg_control = NULL;
            msgSkt.msg_controllen = 0;
            msgSkt.msg_flags = 0;

            iov.iov_base = (void *) &msg;
            iov.iov_len = (size_t) sizeof(msg);

            old_fs = get_fs();
            set_fs(KERNEL_DS);

            current_message_size = sock_recvmsg(incSocket, &msgSkt, sizeof(msg), MSG_WAITALL);

            set_fs(old_fs);

#ifdef DEBUG_ICC
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_RECV_RESULT_2ND_TEXT,current_message_size) ),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_RESULT_2ND_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
#endif

            if (  UPSTREAM_MIN_MSG_SIZE  >  current_message_size  )
            {
                /* trace error */

                if (current_message_size <0 )
                {
                    /* Unexpected ICC error */
#ifdef DEBUG_ICC
                    LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_READ_ERR_CONSEC_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_READ_ERR_CONSEC_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
                    return GATE_ERR_ICC_READ_ERR_CONSEC;
                }
                else
                {
#ifdef DEBUG_ICC
                    LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_READ_VUC_CONSEC_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_READ_VUC_CONSEC_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
                    /*  Unexpected VUC message */
                    return GATE_ERR_ICC_READ_VUC_CONSEC;
                }
            }
            else    /* message is OK */
            {
                if ( *out_recvSizeMax  !=     msg.message_size)
                {
                    static unsigned int print_buf[4];
                    print_buf[0] =  current_received_frame;
                    print_buf[1] =  last_frame;
                    print_buf[2] =  *out_recvSizeMax;
                    print_buf[3] =  msg.message_size;

                    LVDS_TRACE(LOG_ID_GATE_UNEXPECTED_FRAME_SIZE, LOG_WARNING(LOG_ID_GATE_UNEXPECTED_FRAME_SIZE),((unsigned int*)print_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
                }

                current_received_frame = (msg.frame_no_and_last_frame_no & 0xF0) >> 4;
                //check if frame received is 0 and expected frame is bigger than 0 -> New message, current message is ignored.
                if( ( 0 == current_received_frame ) && ( 0 < current_expected_frame ) )
                {
                    /* discarding frames received because new start message frame was received */
                    LVDS_TRACE(LOG_GATE_UPSTREAM_DISCARDING_MSG, LOG_WARNING(LOG_GATE_UPSTREAM_DISCARDING_MSG),((unsigned int*)LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

                    /* check opcode for validity */
                    if ( msg.OpCode != LVDS_GATEWAY_MESSAGE)
                    {
                        // These are non segmented message frames that shall be processed immediately */
#ifdef DEBUG_ICC
                        LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_UNKNOWN_OPCODE_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_UNKNOWN_OPCODE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
                        /* common processing */
                        return GATE_ERR_ICC_UNKNOWN_OPCODE;
                    }

                    if (msg.can_id != LVDS_GATEWAY_KNOWN_CAN_ID_REQUEST )
                    {
                        // received an unexpected gateway can id request
#ifdef DEBUG_ICC
                        LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RECV_ERR_UNEXPECTED_CAN_ID_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RECV_ERR_UNEXPECTED_CAN_ID_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
#endif
                        /* nothing more to do in case of error.(dmesg) */
                        return GATE_ERR_ICC_UNEXPECTED_CAN_ID;
                    }
                    else /* read ok */
                    {
                        LVDS_TRACE(LOG_ID_GATEWAY_RECEIVE, LOG_DEBUG(LOG_ID_GATEWAY_RECEIVE),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

                        *out_recvSizeMax       = msg.message_size;

                        /* get the last frame number of the new message */
                        last_frame             = msg.frame_no_and_last_frame_no & 0x0F;

                        /* reset the expected frame number with -1, it will be incremented at end of loop and became 0 as intended */
                        current_expected_frame = -1;

                        /* reset offset for receive buffer */
                        recv_offset            = 0;

                        /* clear buffer for new message */
                        memset( recvBuf, 0, sizeof(recvBuf) );
                    }
                }
            }
        }
        current_expected_frame++;

    }while(current_received_frame < last_frame);


    return 0;
}


/**
 * @brief           Receiving messages thru gateway.
 * @param[in]       recvBuf           message buffer
 * @param[in, out]  out_recvSizeMax   maximum message size
 * @return          0 on success, gate error code otherwise
 * @note
 *      The received message has the next structure( in this order):
 *                  ChnId                       - one byte
 *                  OpCode                      - one byte
 *                  message_size                - two bytes : LSB x 0xFF00, MSB x 0x00FF
 *                  frame_no_and_last_frame_no  - one byte  : current frame x 0xF0, last frame x 0x0F
 *                  can_id                      - two bytes : LSB x 0xFF00, MSB x 0x00FF
 *                  message                     - 1 to 244 bytes
 */
static int lvds_gateway_receive_RTP(unsigned char* recvBuf, signed int* out_recvSizeMax)
{
    struct file *PF;
    int recv_offset=0,msg_offset,current_expected_frame=0,current_received_frame,last_frame=0,current_message_size;
    int msg_decreased_value = 0;
    mm_segment_t old_fs;

    if ( (NULL == recvBuf) || (out_recvSizeMax == NULL))
    {
        /* incorrect params */
        return GATE_ERR_INVALID_PARAMS;
    }

    PF = filp_open( VUC_RTP_DEV
            ,O_RDONLY
            ,0);

    if( IS_ERR_OR_NULL(PF)  || (NULL == PF->f_op ) || ( NULL == PF->f_op->read))
    {
        return GATE_ERR_MISSING_UPSTREAM_NET;
    }

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    PF->f_pos=0;
    memset(&msg,0,sizeof(msg)); /* add padding  */
    current_message_size = PF->f_op->read(PF,(char*) &msg, sizeof(msg),&PF ->f_pos);

    /* valid message read ? */
    if (  UPSTREAM_MIN_MSG_SIZE  > current_message_size  )
    {
        //
        set_fs(old_fs);
        filp_close(PF,NULL);

        if (current_message_size <0 )
        {
            /* Unexpected RTP error */
            return GATE_ERR_RTP_READ_ERR_SINGLE;
        }
        else
        {
            /* Unexpected VUC message */
            return GATE_ERR_READ_VUC_SINGLE;
        }
    }

    /* check opcode for validity */
    if ( msg.OpCode != LVDS_GATEWAY_MESSAGE)
    {
        /* close upstream */
        set_fs(old_fs);
        filp_close(PF,NULL);

        // These are non segmented message frames that shall be processed imediately */

        /* common processing */

        return GATE_ERR_UNKNOWN_OPCODE;
    }

    if( *out_recvSizeMax < msg.message_size)
    {
        set_fs(old_fs);
        filp_close(PF,NULL);

        /*message size too large*/
        return GATE_ERR_MSG_SIZE_TOO_LARGE;

    }

    if (msg.can_id != LVDS_GATEWAY_KNOWN_CAN_ID_REQUEST )
    {
        // received an unexpected gateway can id request
        set_fs(old_fs);
        filp_close(PF,NULL); /* nothing more to do in case of error.(dmesg) */
        return GATE_ERR_UNEXPECTED_CAN_ID;
    }
    else /* read ok */
    {
        LVDS_TRACE(LOG_ID_GATEWAY_RECEIVE, LOG_DEBUG(LOG_ID_GATEWAY_RECEIVE),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

        /* apply endianess conversion */
        *out_recvSizeMax = msg.message_size;

        msg_decreased_value = (int)&msg.message - (int)&msg.ChnId ;
    }

    last_frame             = msg.frame_no_and_last_frame_no & 0x0F;
    current_received_frame = (msg.frame_no_and_last_frame_no & 0xF0) >> 4;

    do
    {
        if ( current_expected_frame != current_received_frame )
        {
            static unsigned int print_buf[4];
            print_buf[0] =  current_received_frame;
            print_buf[1] =  current_expected_frame;
            print_buf[2] =  last_frame;
            print_buf[3] =  *out_recvSizeMax;

            LVDS_TRACE(LOG_ID_GATE_UNEXPECTED_FRAME, LOG_WARNING(LOG_ID_GATE_UNEXPECTED_FRAME),((unsigned int*)print_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
            set_fs(old_fs);
            filp_close(PF,NULL);
            return GATE_ERR_BAD_FRAME;
        }

        /* check message size for each frame  */
        if (msg.message_size > UPSTREAM_MAX_MSG_SIZE)
        {
            set_fs(old_fs);
            filp_close(PF,NULL);
            return GATE_ERR_READ_VUC_OVERFLOW;
        }

        for ( msg_offset = 0; msg_offset < ( current_message_size - msg_decreased_value ); msg_offset++ )
        {
            recvBuf[recv_offset++] = msg.message[msg_offset];
        }

        memset( &msg, 0, sizeof(msg) ); /* add padding */

        if ( current_received_frame < last_frame )
        {
            PF->f_pos=0;
            current_message_size = PF->f_op->read(PF,(char*) &msg, sizeof(msg),&PF ->f_pos);
            if (  UPSTREAM_MIN_MSG_SIZE  >  current_message_size  )
            {
                /* trace error */
                set_fs(old_fs);
                filp_close(PF,NULL);

                if (current_message_size <0 )
                {
                    /* Unexpected RTP error */
                    return GATE_ERR_RTP_READ_ERR_CONSEC;
                }
                else
                {
                    /*  Unexpected VUC message */
                    return GATE_ERR_READ_VUC_CONSEC;
                }
            }
            else    /* message is OK */
            {
                if ( *out_recvSizeMax  !=     msg.message_size)
                {
                    static unsigned int print_buf[4];
                    print_buf[0] =  current_received_frame;
                    print_buf[1] =  last_frame;
                    print_buf[2] =  *out_recvSizeMax;
                    print_buf[3] =  msg.message_size;

                    LVDS_TRACE(LOG_ID_GATE_UNEXPECTED_FRAME_SIZE, LOG_WARNING(LOG_ID_GATE_UNEXPECTED_FRAME_SIZE),((unsigned int*)print_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
                }

                current_received_frame = (msg.frame_no_and_last_frame_no & 0xF0) >> 4;
                /* check if frames are consecutive */
                if( current_received_frame - current_expected_frame > 1)
                               {
                               	static unsigned int print_buf[4];
                               	print_buf[0] = current_received_frame;
                               	print_buf[1] = current_expected_frame + 1; /* current_expected_frame = last_current_expected_frame + 1 */
                               	print_buf[2] = last_frame;
                               	print_buf[3] = *out_recvSizeMax;
                               	LVDS_TRACE(LOG_ID_GATE_UNEXPECTED_FRAME, LOG_WARNING(LOG_ID_GATE_UNEXPECTED_FRAME),((unsigned int*)print_buf),MAX_LT_SIZE,LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16));
                               	set_fs(old_fs);
                               	filp_close(PF,NULL);
                               	return GATE_ERR_BAD_FRAME;
                               }
                //check if frame received is 0 and expected frame is bigger than 0 -> New message, current message is ignored.
                if( ( 0 == current_received_frame ) && ( 0 < current_expected_frame ) )
                {
                    /* discarding frames received because new start message frame was received */
                    LVDS_TRACE(LOG_GATE_UPSTREAM_DISCARDING_MSG, LOG_WARNING(LOG_GATE_UPSTREAM_DISCARDING_MSG),((unsigned int*)LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

                    /* check opcode for validity */
                    if ( msg.OpCode != LVDS_GATEWAY_MESSAGE)
                    {
                        /* close upstream */
                        set_fs(old_fs);
                        filp_close(PF,NULL);

                        // These are non segmented message frames that shall be processed immediately */
                        /* common processing */

                        return GATE_ERR_UNKNOWN_OPCODE;
                    }

                    if (msg.can_id != LVDS_GATEWAY_KNOWN_CAN_ID_REQUEST )
                    {
                        // received an unexpected gateway can id request
                        set_fs(old_fs);
                        filp_close(PF,NULL); /* nothing more to do in case of error.(dmesg) */
                        return GATE_ERR_UNEXPECTED_CAN_ID;
                    }
                    else /* read ok */
                    {
                        LVDS_TRACE(LOG_ID_GATEWAY_RECEIVE, LOG_DEBUG(LOG_ID_GATEWAY_RECEIVE),((unsigned int*)&msg),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

                        *out_recvSizeMax       = msg.message_size;

                        /* get the last frame number of the new message */
                        last_frame             = msg.frame_no_and_last_frame_no & 0x0F;

                        /* reset the expected frame number with -1, it will be incremented at end of loop and became 0 as intended */
                        current_expected_frame = -1;

                        /* reset offset for receive buffer */
                        recv_offset            = 0;

                        /* clear buffer for new message */
                        memset( recvBuf, 0, sizeof(recvBuf) );
                    }
                }
            }
        }
        current_expected_frame++;

    }while(current_received_frame < last_frame);

    set_fs(old_fs);
    filp_close(PF,NULL);

    return 0;
}


/**
 * @brief      Gateway ready message.
 * @param[in]  current_msg   current message
 * @return     none
 */
static void fill_gate_ready(struct lvds_gateway_ready_message *current_msg)
{
    int version = GATE_VERSION;
    current_msg->ChnId = LVDS_GATEWAY_CHANNEL_ID ;
    current_msg->OpCode = 0x00 ;
    /* starting from the third member we can actually use those fields for data */
    memcpy( (unsigned char*) &current_msg->versionID ,(char*)&version, LVDS_GATEWAY_READY_MSGSIZE  );
}

/**
 * @brief      Sets gateway state.
 * @param[in]  Enabled   state
 * @return     none
 */
void SetGatewayState(bool Enabled)
{
    if ( true == Enabled )
    {
        atomic_set(&can_lvds_gw_instance.Disabled, false );
    }
    else
    {
        atomic_set(&can_lvds_gw_instance.Disabled, true );
    }

    atomic_set( &can_lvds_gw_instance.StateChanged, true );

}

/**
 * @brief      Sets gateway filter.
 * @param[in]  Enabled   filter
 * @return     none
 */
void SetGatewayFilter(const GATEWAY_FILTER* Filter)
{
    can_lvds_gw_instance.GatewayFilter = Filter->filter;
    can_lvds_gw_instance.GatewayFilterOption = Filter->option;
}

/**
 * @brief   Gets gateway maximum message size.
 * @param   none
 * @return  maximum size
 */
int GetGatewayMaxMsgSize(void)
{
    return GATE_MAX_ALLOWED_MSG_SIZE;
}

/**
 * @brief      Function which is used to set gateway maximum message size.
 * @param[in]  message   new size
 * @return     0 in case of success, -1 otherwise
 */
int SetGatewayMaxMsgSize(unsigned long newSize)
{

    if (( newSize <= UPSTREAM_MAX_MSG_SIZE ) &&  (newSize >= GATE_MAX_ALLOWED_MSG_SIZE_DEFAULT ))
    {
        GATE_MAX_ALLOWED_MSG_SIZE = newSize;
        return 0;
    }

    return -1;

}

/**
 * @brief   Gets gateway state.
 * @param   none
 * @return  gateway state
 */
int GetGatewayState(void)
{
    return can_lvds_gw_instance.GatewayState;
}

struct socket* GetIncDiagSocket (void)
{
    return (useICCDiag==true) ? incDiagSocket : NULL;
}

/**
 * @brief   Gets downstream state.
 * @param   none
 * @return  0 on false
 */
int static inline gate_IsDownstreamDisabled(void)
{
    return (( true == atomic_read(&can_lvds_gw_instance.Disabled)) ||
            ( false == MH_GetNetworkLinkStatus())    ||
            ( false == MH_GetNetworkLCStatus())
    );
}

/**
 * @brief       Runs the thread responsible of receiving and sending messsages back to VUC.
 * @param[in]   EntryParam   not used
 * @return      0 on success
 */
int lvds_gateway_main(void* EntryParam)
{
    DiagMessage dMsg;
    int lvds_error = 0;
    static unsigned char local_buf[UPSTREAM_MAX_MSG_SIZE]={0};

    int local_err = 0;

    dMsg.byteBuffer = local_buf;

    /* message (including segments) is successfully received */

    while ( !kthread_should_stop() )
    {
        // check if gateway is operational

        // TODO: send only once.
        if ( ( true == atomic_read(&can_lvds_gw_instance.StateChanged) )  &&  ( false == atomic_read(&can_lvds_gw_instance.Disabled) ) &&
                (true == MH_GetNetworkLinkStatus())  && (true == MH_GetNetworkLCStatus()) )
        {
            can_lvds_gw_instance.GatewayState = GW_SEND_READY;
            /* inform VUC that we are ready to receive messages */
            fill_gate_ready( (struct lvds_gateway_ready_message *) local_buf );

            local_err = can_lvds_gw_instance.lvds_gateway_send_raw(local_buf,LVDS_GATEWAY_READY_TOTALSIZE);
            if (0 != local_err )
            {
                LVDS_TRACE(LOG_GATE_UPSTREAM_SEND_READY_ERROR, LOG_ERROR(LOG_GATE_UPSTREAM_SEND_READY_ERROR),( makeLog16_12_4(LOG_GATE_UPSTREAM_SEND_READY_ERROR_TEXT,local_err) ),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_SEND_READY_ERROR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                msleep(GATE_RETRY_INTERVAL);
                continue;
            }
            memset(local_buf,0,sizeof(local_buf));

            atomic_set( &can_lvds_gw_instance.StateChanged, false );

        }

        can_lvds_gw_instance.GatewayState = GW_WAIT_ON_RTP;
        /* clear buffers */
        memset(local_buf,0,sizeof(local_buf));
        dMsg.iLength = sizeof(local_buf);   /* will be filled by lvds_gateway_receive */

        /* wait for a request from vuc */
        local_err = can_lvds_gw_instance.lvds_gateway_receive( local_buf  , &dMsg.iLength);
        switch (local_err)
        {
        case 0:
        {
            /* no error */
            break;
        }
        // TODO: handle errors

        default:
        {
            LVDS_TRACE(LOG_GATE_UPSTREAM_RECV_ERROR, LOG_ERROR(LOG_GATE_UPSTREAM_RECV_ERROR),( makeLog16_12_4(LOG_GATE_UPSTREAM_RECV_ERROR_TEXT,local_err) ),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_RECV_ERROR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            msleep(GATE_RETRY_INTERVAL);
            continue;
        }
        }


        if (((can_lvds_gw_instance.GatewayFilterOption & DIAG_RESPONSE_DISABLED_CAN_LVDS) == DIAG_RESPONSE_DISABLED_CAN_LVDS) && ((can_lvds_gw_instance.GatewayFilter & DIAG_RESPONSE_DISABLED) == DIAG_RESPONSE_DISABLED) )
        {
            LVDS_TRACE(LOG_GATE_MSG_NOT_SENT, LOG_DEBUG(LOG_GATE_MSG_NOT_SENT),((unsigned int*)LOG_GATE_MSG_NOT_SENT_TEXT),LOG_MAX(sizeof(LOG_GATE_MSG_NOT_SENT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            msleep(GATE_RETRY_INTERVAL);
            continue;
        }

        /* send request to dgt */

        if (gate_IsDownstreamDisabled())
        {

            /* discarding message received because downstream network is down */
            LVDS_TRACE(LOG_GATE_UPSTREAM_DISCARDING_MSG, LOG_WARNING(LOG_GATE_UPSTREAM_DISCARDING_MSG),((unsigned int*)LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_DISCARDING_MSG_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

            atomic_set( &can_lvds_gw_instance.StateChanged, true ); /* gateway shall change its state from inactive to active */
            continue;
        }

        LVDS_TRACE(LOG_GATE_DOWNSTREAM_SENDING, LOG_DEBUG(LOG_GATE_DOWNSTREAM_SENDING),((unsigned int*)LOG_GATE_DOWNSTREAM_SENDING_TEXT),LOG_MAX(sizeof(LOG_GATE_DOWNSTREAM_SENDING_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        can_lvds_gw_instance.GatewayState = GW_SEND_LVDS;
        lvds_error = gateSendDiagRequest(&dMsg);

        switch(lvds_error)
        {
        case 0:
        {
            /* no errors */
            break;
        }
        // TODO: handle errors
        default:
        {
            LVDS_TRACE(LOG_GATE_DOWNSTREAM_SEND_ERROR, LOG_ERROR(LOG_GATE_DOWNSTREAM_SEND_ERROR),( makeLog16_12_4(LOG_GATE_DOWNSTREAM_SEND_ERROR_TEXT,lvds_error) ),LOG_MAX(sizeof(LOG_GATE_DOWNSTREAM_SEND_ERROR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

            msleep(GATE_RETRY_INTERVAL);
            continue;
        }
        }

        /* clear buffers */
        memset(local_buf,0,sizeof(local_buf));

        /* wait for a response from dgt */
        can_lvds_gw_instance.GatewayState = GW_WAIT_LVDS;

        dMsg.iLength = GATE_MAX_ALLOWED_MSG_SIZE ;
        lvds_error = gateRetriveDiagResponse(&dMsg);

        // TODO: handle errors

        switch(lvds_error)
        {
        case 0:
        {
            LVDS_TRACE(LOG_GATE_DOWNSTREAM_RECV_OK, LOG_DEBUG(LOG_GATE_DOWNSTREAM_RECV_OK),((unsigned int*)LOG_GATE_DOWNSTREAM_RECV_OK_TEXT),LOG_MAX(sizeof(LOG_GATE_DOWNSTREAM_RECV_OK_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            break;
        }
        default:
        {
            LVDS_TRACE(LOG_GATE_DOWNSTREAM_RECV_ERROR, LOG_ERROR(LOG_GATE_DOWNSTREAM_RECV_ERROR),( makeLog16_12_4(LOG_GATE_DOWNSTREAM_RECV_ERROR_TEXT,lvds_error) ),LOG_MAX(sizeof(LOG_GATE_DOWNSTREAM_RECV_ERROR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            msleep(GATE_RETRY_INTERVAL);
            continue;
        }
        }

        if (((can_lvds_gw_instance.GatewayFilterOption & DIAG_RESPONSE_DISABLED_LVDS_CAN) == DIAG_RESPONSE_DISABLED_LVDS_CAN) && ((can_lvds_gw_instance.GatewayFilter & DIAG_RESPONSE_DISABLED) == DIAG_RESPONSE_DISABLED) )
        {
            LVDS_TRACE(LOG_GATE_MSG_NOT_SENT, LOG_DEBUG(LOG_GATE_MSG_NOT_SENT),((unsigned int*)LOG_GATE_MSG_NOT_SENT_TEXT),LOG_MAX(sizeof(LOG_GATE_MSG_NOT_SENT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            msleep(GATE_RETRY_INTERVAL);
            continue;
        }

        /* message (including segments) is successfully received from dgt. send response to vuc */

        LVDS_TRACE(LOG_GATE_UPSTREAM_SENDING, LOG_DEBUG(LOG_GATE_UPSTREAM_SENDING),((unsigned int*)LOG_GATE_UPSTREAM_SENDING_TEXT),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_SENDING_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        can_lvds_gw_instance.GatewayState = GW_SEND_RTP;
        lvds_error = can_lvds_gw_instance.lvds_gateway_send((unsigned char*)local_buf,dMsg.iLength);

        switch(lvds_error)
        {
        case 0:
        {
            break;
        }
        default:
        {
            LVDS_TRACE(LOG_GATE_UPSTREAM_SEND_ERROR, LOG_ERROR(LOG_GATE_UPSTREAM_SEND_ERROR),( makeLog16_12_4(LOG_GATE_UPSTREAM_SEND_ERROR_TEXT,lvds_error) ),LOG_MAX(sizeof(LOG_GATE_UPSTREAM_SEND_ERROR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            msleep(GATE_RETRY_INTERVAL);
            continue;
        }
        }

    }
    return 0;
}

static struct workqueue_struct *s_workqueue = NULL;
/* gate thread */
struct task_struct *GateThd = NULL;

/**
 * @brief       Inits gateway.
 * @param[in]   work   working queue
 * @return      none
 */
void lvds_gateway_init(struct work_struct *work)
{
    /* retry */
    struct file* PF=NULL;
    static struct delayed_work s_gate_init_work;
    int retVal = -1;
    static bool isSockBound = false;
    bool errICC = false;
    struct sockaddr_un  SocketTx;
    struct sockaddr_un  SocketRx;
    fdSock = INVALID_FD_SOCK;
    useICCDiag = false;


    if ( NULL ==  s_workqueue  )
    {
        s_workqueue = create_workqueue("lvds_gq");

        lvds_gateway_structure_init();

        if(!s_workqueue)
        {
            LVDS_TRACE(LOG_GATE_MISC_LOGGING, LOG_ERROR(LOG_GATE_MISC_LOGGING),((unsigned int*)LOG_GATE_MISC_LOGGING_CANNOT_CR_WQ_TEXT),LOG_MAX(sizeof(LOG_GATE_MISC_LOGGING_CANNOT_CR_WQ_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            return;
        }

    }

    if(fdSock < 0)
    {
        fdSock = sock_create(AF_LOCAL, SOCK_DGRAM, 0, &incSocket);
        if( (fdSock < 0))
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_CREATE_ERR_TEXT,fdSock) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_CREATE_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            errICC = true;
        }
        else
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_CREATE_TEXT,fdSock) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_CREATE_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        }
    }

    if(0 <= fdSock)
    {
        memset(&SocketTx, 0, sizeof(struct sockaddr_un));
        SocketTx.sun_family = AF_LOCAL;
        snprintf(SocketTx.sun_path, SUN_MAX, SOCK_TX);


        retVal = incSocket->ops->connect(incSocket, (struct sockaddr*)&SocketTx, sizeof(SocketTx), MSG_DONTWAIT);

        if (retVal < 0)
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_CNN_ERR_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_CNN_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            errICC = true;
        }
        else
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_CNN_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_CNN_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );


            if(!isSockBound)
            {
                //bind incSocket to Rx only once
                memset(&SocketRx, 0, sizeof(struct sockaddr_un));
                SocketRx.sun_family = AF_LOCAL;
                snprintf(SocketRx.sun_path, SUN_MAX, SOCK_RX);

                retVal = incSocket->ops->bind(incSocket,
                                              (struct sockaddr*)(&SocketRx),
                                              sizeof(struct sockaddr_un));

                if (retVal < 0)
                {
                    LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_BIND_ERR_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_BIND_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                    errICC = true;
                }
                else
                {
                    isSockBound = true;
                    errICC = false;
                    can_lvds_gw_instance.lvds_gateway_send_raw = &lvds_gateway_send_raw_ICC;
                    can_lvds_gw_instance.lvds_gateway_receive = &lvds_gateway_receive_ICC;
                    can_lvds_gw_instance.lvds_gateway_send = &lvds_gateway_send_ICC;

                    LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_BIND_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_BIND_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                }
            }
        }
    }


    useICCDiag = DiagVucSocketConnect();

    if (errICC)
    {
        PF = filp_open(VUC_RTP_DEV, O_RDONLY, 0);

        if(!IS_ERR_OR_NULL(PF))
        {
            can_lvds_gw_instance.lvds_gateway_send_raw = &lvds_gateway_send_raw_RTP;
            can_lvds_gw_instance.lvds_gateway_receive = &lvds_gateway_receive_RTP;
            can_lvds_gw_instance.lvds_gateway_send = &lvds_gateway_send_RTP;
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RTP_CNN_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RTP_CNN_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
        else
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),((unsigned int*)LOG_GATE_ICC_RTP_CNN_ERR_TEXT),LOG_MAX(sizeof(LOG_GATE_ICC_RTP_CNN_ERR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
    }

    /* wait until networking driver is available, no ICC nor RTP */
    if ((IS_ERR_OR_NULL(PF)) && (errICC))
    {
        /* log error to DLT */

        LVDS_TRACE(LOG_ID_GATE_NO_UPSTREAM, LOG_ERROR(LOG_ID_GATE_NO_UPSTREAM),((unsigned int*)LOG_ID_GATE_NO_UPSTREAM_TEXT),LOG_MAX(sizeof(LOG_ID_GATE_NO_UPSTREAM_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

        INIT_DELAYED_WORK(&s_gate_init_work,&lvds_gateway_init);
        queue_delayed_work(s_workqueue, &s_gate_init_work, msecs_to_jiffies(GATE_RETRY_INTERVAL_STARTUP));
        return;
    }


    if(!IS_ERR_OR_NULL(PF))
    {
        filp_close(PF,NULL);
    }

    LVDS_TRACE(LOG_GATE_MISC_LOGGING, LOG_DEBUG(LOG_GATE_MISC_LOGGING),((unsigned int*)LOG_GATE_MISC_LOGGING_STARTING_CAN_LVDS_GW_TEXT),LOG_MAX(sizeof(LOG_GATE_MISC_LOGGING_STARTING_CAN_LVDS_GW_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );



    /* Create the schedule manager thread. */
    GateThd = kthread_create(&lvds_gateway_main, NULL, "Lvds_Gate");

    if( NULL != GateThd )
    {
        /* Start the schedule manager thread. */
        wake_up_process(GateThd);
    }
    else
    {
        LVDS_TRACE(LOG_GATE_MISC_LOGGING, LOG_ERROR(LOG_GATE_MISC_LOGGING),((unsigned int*)LOG_GATE_MISC_LOGGING_CANNOT_CR_MT_TEXT),LOG_MAX(sizeof(LOG_GATE_MISC_LOGGING_CANNOT_CR_MT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }

}


bool DiagVucSocketConnect(void)
{
    int retVal = -1;
    struct sockaddr_un  SocketTx;
    bool errICC = false;
    fdDiagSock = INVALID_FD_SOCK;


    if(fdDiagSock < 0)
    {
        fdDiagSock = sock_create(AF_LOCAL, SOCK_DGRAM, 0, &incDiagSocket);
        if( (fdDiagSock < 0))
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_DIAG_CREATE_ERR_TEXT,fdDiagSock) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_DIAG_CREATE_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            errICC = true;
        }
        else
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_DIAG_CREATE_TEXT,fdDiagSock) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_DIAG_CREATE_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        }
    }

    if(0 <= fdDiagSock)
    {
        memset(&SocketTx, 0, sizeof(struct sockaddr_un));
        SocketTx.sun_family = AF_LOCAL;
        snprintf(SocketTx.sun_path, SUN_MAX, SOCK_DIAG_TX);


        retVal = incDiagSocket->ops->connect(incDiagSocket, (struct sockaddr*)&SocketTx, sizeof(SocketTx), MSG_DONTWAIT);

        if (retVal < 0)
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_ERROR(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_DIAG_CNN_ERR_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_DIAG_CNN_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            errICC = true;
        }
        else
        {
            LVDS_TRACE(LOG_GATE_ICC, LOG_DEBUG(LOG_GATE_ICC),( makeLog16_12_4(LOG_GATE_ICC_SOCK_DIAG_CNN_TEXT,retVal) ),LOG_MAX(sizeof(LOG_GATE_ICC_SOCK_DIAG_CNN_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            errICC = false;

        }
    }

    return !errICC;
}


/**
 * @brief   Destroys gateway.
 * @param   none
 * @return  none
 */
void lvds_gateway_destroy(void)
{
    if( NULL != GateThd )
    {
        kthread_stop(GateThd);
    }
    destroy_workqueue(s_workqueue);

    if(INVALID_FD_SOCK < fdSock)
    {
        sys_close(fdSock);
    }
    if(INVALID_FD_SOCK < fdDiagSock)
    {
        sys_close(fdDiagSock);
    }
}

