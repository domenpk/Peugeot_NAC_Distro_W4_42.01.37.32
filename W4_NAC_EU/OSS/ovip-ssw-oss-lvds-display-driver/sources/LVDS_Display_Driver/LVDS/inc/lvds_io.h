/*
 *  LVDS Wave1_5 Driver: Input Output Interface
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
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
 *  Date             Author             Reason
 *  17.11.2015       Lavinia Dumitru    MRNEVSgp#8627: BWS Change for 2nd Display done inside lvds_ts driver
 *  30.06.2015		 George Apostol	 	MRNEVSgp#4259: [CR][SSW][InputDevice] W2 V5.1 re-base to Wave1 OVIP:5.3.0.33
 *  15.06.2015       Ionut Lismanu      Changed response timeout value from 50ms to 500ms with CR OvipRbt#37478
 *  22.04.2015       Ionut Lismanu      Added new ioctl to get driver state set by LCS (OvipRbt#34179)
 *  28.11.2014       Mihaela Carp       Priority on sporadic slots (OvipRbt#25750)
 *  20.11.2014       Andrei Zanoaga     EMI Calibration
 *  12.11.2014       Ionut Lismanu      Merge Touch Simulation Implementations(OvipRbt#24483)
 *  11.11.2014       Olivia Popa        Merge on Wave1_5
 *  31.10.2014       Alexandru OANA		Bring PRBS on SOP2
 *  29.10.2014       Ionut Lismanu      Added new iocontrols for test purpose( OvipRbt#22466 )
 *  23.10.2014       Mihaela Carp       OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  16.10.2014       Radu Ioan          PRBS_Test
 *  15.10.2014       Alexandru OANA     Merge on SOP1 from SOP2
 *  13.08.2014       Olivia POPA        Added gateway filter ioctl
 *  31.07.2014       Andrei Zanoaga     Added new messages for capacitive multitouch displays
 *  04.04.2014       Andrei Zanoaga     macro updates for EVT_DEFAUT VUC
 *  18.10.2013       Andrei Zanoaga     updated accoding to latest message specification.
 *  27.09.2013       Andrei Zanoaga     added can lvds gateway api
 *  12.08.2013       Andrei Zanoaga     added new io controls according to requirements
 *  09.07.2013       Andrei Zanoaga     changed ePOWER_DEGRADATION values to be compatible with the ones from LC
 *  07.05.2013       Alin Liteanu       IOCTL for supervision and message scheduler errors
 *  22.04.2013       Andrei Zanoaga     L&T support
 *  13.03.2013       Andrei Zanoaga     First version
 */

#ifndef __TSDRV__
#define __TSDRV__
#include <lvds_timer.h>
//#define SERIALIZER_PWDN_PAD (3 * 32 + 29)

/* LVDS1 GPIO pins specific to NAC RCC CN */
/* According to HW-SW interface: PWDN_LVDS1 is  to GPIO 3.11 */
#define SERIALIZER_PWDN_PAD (2 * 32 + 11)
#define EN_DISPLAY_GPIO (5 * 32 + 16)
#define EN_DISPLAY1B_GPIO (2 * 32 + 21)
#define SENSE_DISPLAY_GPIO (5 * 32 + 31)
#define INVALID_GPIO          -ENOENT


#define CONTINENTAL_DG4TP_COMPATIBLE                             0U
#define CONTINENTAL_DG7TP_COMPATIBLE                             1U
#define UNSUPPORTED_DISPLAY                                      2U
#define BWS_LOW                                                  0U
#define BWS_HIGH                                                 1U
#define BWS_HIBW                                                 2U

#define LVDS_FIO_SET_SCREEN_BACKLIGHT           _IOW('t', 0x00, char ) /*0-199 value */
#define LVDS_FIO_SET_DARK_MODE                  _IOW('t', 0x01, int  ) /* enum */
#define LVDS_FIO_SET_DGT_ENABLE                 _IOW('t', 0x02, char ) /* true or false */
#define LVDS_FIO_SET_BRIGHTNESS_LEVEL           _IOW('t', 0x03, char ) /* 0-15 value */
#define LVDS_FIO_SET_LIFECYCLE_PHASE            _IOW('t', 0x04, char  ) /* it is actually a byte */
#define LVDS_FIO_SET_DEFAULT_CLEAN              _IOW('t', 0x05, char ) /* true or false */
#define LVDS_FIO_SET_INTERD_MEMO_DEF            _IOW('t', 0x06, char ) /* true or false */
#define LVDS_FIO_SET_INFO_COM_OFF               _IOW('t', 0x07, char )  /* true or false */
#define LVDS_FIO_SET_HAPTICS_PROFILE            _IOW('t', 0x08, int  )  /* 1 byte profile*/
#define LVDS_FIO_SET_HAPTICS_LEVEL              _IOW('t', 0x09, int  )  /* 1 byte strength*/
#define LVDS_FIO_WRITE_DISPLAY_CODING           _IOW('t', 0x0a, char*)  /* send conding data */
#define LVDS_FIO_GET_VERSION                    _IOR('t', 0x0b, char*)  /* get driver version information */

#define LVDS_FIO_SET_TOUCH_SAMPLING_RATE        _IOW('t', 0x0d, int  )  /* int sample rate */
#define LVDS_FIO_SET_COMM_BAUDRATE              _IOW('t', 0x0e, int  )  /* baud rate */
#define LVDS_FIO_HANDLE_PW_DEGRADATION          _IOW('t', 0x0f, int  )  /* enum degrade high */
#define LVDS_FIO_DIAG_MUX_SUPERVISION           _IOW('t', 0x10, char )  /* true or false */

#define LVDS_FIO_GET_ETAT_DSGN_PUSH                     _IOW('t',0x11,char*) /* get first byte of DSGN */
#define LVDS_FIO_GET_ETAT_DSGN_DEFAUT_TIMING_VIDEO      _IOW('t',0x12,char*) /* get bits 2.4->2.7 of second byte */
#define LVDS_FIO_GET_ETAT_DSGN_DEFAUT_INFO_TACTILE      _IOW('t',0x13,char*) /* get bits  2.0->2.3 of second byte */
#define LVDS_FIO_GET_EVT_DEF_INFO_DEFAUT                _IOW('t',0x14,char*) /*get 4 bytes (bit 2.0->4.7) */

#define LVDS_FIO_NET_LIFE_PHASE                         _IOW('t',0x15,int) /*   byte 4  */

#define LVDS_FIO_START_MESSAGE_SUPERVISION              _IOW('t', 0x16, char )  /* true or false */
#define LVDS_FIO_STOP_MESSAGE_SUPERVISION               _IOW('t', 0x17, char* )  /* true or false */
#define LVDS_FIO_GET_SLAVE_SUPERVISION                  _IOW('t', 0x18, char* )  /* true or false */
#define LVDS_FIO_START_LFLT_SUPERVISION                 _IO('t', 0x19)
#define LVDS_FIO_STOP_LFLT_SUPERVISION                  _IOW('t', 0x1A, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */
#define LVDS_FIO_GET_LFLT_COUNTER                       _IOW('t', 0x1B, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */

#define LVDS_FIO_GET_SLOT_COUNTER_ERR                   _IOW('t', 0x1C, int* )
#define LVDS_FIO_GET_SLOT_VLOW_ERR                      _IOW('t', 0x1D, int* )
#define LVDS_FIO_GET_UNKNOWN_FRAME_TYPE_ERR             _IOW('t', 0x1E, int* )
#define LVDS_FIO_GET_HEADER_FRAME_ERR                   _IOW('t', 0x1F, int* )
#define LVDS_FIO_GET_SEND_TO_CLIENT_ERR                 _IOW('t', 0x20, int* )
#define LVDS_FIO_GET_READ_FRAME_ERR                     _IOW('t', 0x21, int* )
#define LVDS_FIO_GET_WRITE_FRAME_ERR                    _IOW('t', 0x22, int* )
#define LVDS_FIO_GET_UART_SEND_ERR                      _IOW('t', 0x23, int* )
#define LVDS_FIO_GET_CRC_ERR                            _IOW('t', 0x24, int* )
#define LVDS_FIO_GET_INFO_TACTILE_RESPONSE_ERR          _IOW('t', 0x25, int* )
#define LVDS_FIO_GET_UART_RECIEVE_OVERRUN_ERR           _IOW('t', 0x26, int* )
#define LVDS_FIO_GET_UART_RECIEVE_PARITY_ERR            _IOW('t', 0x27, int* )
#define LVDS_FIO_GET_UART_RECIEVE_FRM_ERR               _IOW('t', 0x28, int* )
#define LVDS_FIO_GET_UART_RECIEVE_FIFO_OVERRUN_ERR      _IOW('t', 0x29, int* )
#define LVDS_FIO_GET_UART_RECIEVE_TIMEOUT_ERR           _IOW('t', 0x2A, int* )
#define LVDS_FIO_GET_CRITICAL_ERR                       _IOW('t', 0x2B, int* )

#define LVDS_FIO_NOTIFY_DEFAUT_CHANGED              _IOW('t',0x2C,int)
#define LVDS_FIO_GET_DEFAUT_DGT                     _IOW('t',0x2D,int*)
#define LVDS_FIO_NOTIFY_NETWORK_STATE_CHANGED       _IOW('t',0x2E,int)


/* GATEWAY */
#define LVDS_FIO_GATE_GET_STATE                     _IOR('t',0x2F,int)
#define LVDS_FIO_GATE_ACTIVATE                      _IOW('t',0x30,int)
#define LVDS_FIO_GATE_SET_MAX_MSG_SIZE              _IOW('t',0x31,short int)

#define LVDS_FIO_MSGSCH_GET_STATE                   _IOR('t',0x32, int)

/* log & trace */
#define LVDS_TRACE_GET_ERROR_ARRAY                  _IOR('t',0xA0,void*)
#define LVDS_TRACE_GET_ERROR_ARRAY_FAILURES         _IOR('t',0xA1,unsigned int*)
#define LVDS_TRACE_SET_LOG_FILTER                   _IOW('t',0xA2,unsigned int*)
#define LVDS_TRACE_SET_LOG_MODULE                   _IOW('t',0xA3,unsigned int*)
#define LVDS_TRACE_GET_RING_BUFFER_ENTRY            _IOR('t',0xA4,void *)
#define LVDS_TRACE_CLEAR_RING_BUFFER                _IOR('t',0xA5,int )


/* extra commands */
#define LVDS_FIO_ASK_TO_CLEAN_THE_DEFAULT           _IOW('t',0xA6,char )



/* extra EVT DEFAUT*/

#define LVDS_FIO_GET_TYPE_EVT                       _IOR('t',0xA7,char)
#define LVDS_FIO_GET_PERT_CTX_BSI                   _IOR('t',0xA8,char)
#define LVDS_FIO_GET_DEGRADE                        _IOR('t',0xA9,char)

/* extra */
#define LVDS_FIO_GET_NETWORK_AVAILABILITY_STATUS    _IOR('t',0xAA,int)

/* getter and setter for C_Absent_LVDS */

#define LVDS_SUPERVISION_CABSENT_GET                _IOR('t', 0xAB, unsigned int*)
#define LVDS_SUPERVISION_CABSENT_SET                _IOW('t', 0xAC, unsigned int*)

/* missing IOCTLs for LINE FAULT */
#define LVDS_FIO_SET_LFLT_COUNTER                   _IOW('t', 0xAD, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */
#define LVDS_FIO_NOTIFY_LFLT_SUPERVISION            _IOR('t', 0xAE, int* )  /* will block until error happens */

#define LVDS_FIO_GET_INFO_TACTILE_STATUS            _IOR('t', 0xAF, bool*)

#define LVDS_FIO_DEBUG_SUPPRESS_RECV_FR             _IOW('t', 0xB0, unsigned int*)

#define LVDS_FIO_GET_SLOT_INDEX                     _IOR('t', 0xB1, int*)

#define LVDS_FIO_GET_LOG_FILTERS_LIST               _IOR('t', 0xB2, void*)
#define LVDS_FIO_LOG_REMOVE_FILTER                  _IOW('t', 0xB3, int*)

#define LVDS_FIO_GET_IS_DRIVER_ALIVE                _IOR('t', 0xB4, bool*)
#define LVDS_FIO_SET_IS_DRIVER_ALIVE                _IOW('t', 0xB5, bool*)

#define LVDS_FIO_PRINT_STATISTICS                   _IO('t', 0xB6)

#define LVDS_FIO_GATE_FILTER                        _IOW('t',0xB7, GATEWAY_FILTER*)
#define LVDS_FIO_PRBS_OPTIONS                       _IOW('t',0xB8, PRBS_TEST_OPTIONS*)
#define LVDS_FIO_GET_LIFECYCLE_PHASE                _IOR('t',0xB9, int*)

#define LVDS_FIO_SET_TOUCH_DEBOUNCE_TIME            _IOW('t', 0xBA, unsigned int*)
#define LVDS_FIO_GET_NOT_AVAILABLE_COORD            _IOR('t', 0xBB, unsigned int*)
#define LVDS_FIO_GET_MANAGE_TOUCH_COMMAND_STATUS    _IOR('t', 0xBC, unsigned int*)

#define LVDS_FIO_SERLNK_PRINTREGISTERS              _IO('t',0xBD)
#define LVDS_FIO_UART_PRINTREGISTERS                _IO('t',0xBE)
#define LVDS_FIO_SET_EMI_CALIBRATION                _IOW('t', 0xBF, unsigned int*)
#define LVDS_FIO_GATE_SEND_DIAG_REQUEST             _IOW('t', 0xC0, char*)
#define LVDS_FIO_GET_DRIVER_LCS_STATE               _IOR('t', 0xC1, unsigned int*)

#define LVDS_FIO_GET_NETWORK_LFLT_STATUS            _IOR('t',0xC2,int)				/* line fault - true or false */
#define LVDS_FIO_GET_NETWORK_FIRST_CONN_STATUS      _IOR('t',0xC3,int)				/* connection was established at least once - true or false */

#define LVDS_FIO_GET_LFLT_SECOND_COUNTER            _IOW('t', 0xC4, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */
#define LVDS_FIO_SET_LFLT_SECOND_COUNTER            _IOW('t', 0xC5, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */

#define LVDS_FIO_ENABLE_DISPLAY                     _IOW('t', 0xC6, bool*)
#define LVDS_FIO_SET_BWS2_STATE                     _IOW('t', 0xC7, int)

#define LVDS_FIO_GET_SER_ERR_CNT                    _IOR('t', 0xC8, unsigned int*)  /* serializer failed attempts */

/* display coding */
#define DISPLAY_MAX_CODING                          128


/* return 0 for ok, -EINVAL for invalid value */
#define LVDS_MSG_DIAG_MAX_PADDING       6
#define LVDS_MSG_CDE_DGT_MAX            8
#define LVDS_MSG_CMDE_DGT_MAX           20
#define LVDS_MSG_DIAG_SEND_NOPAD        4095
#define LVDS_MSG_DIAG_SEND_MAX          (LVDS_MSG_DIAG_SEND_NOPAD + LVDS_MSG_DIAG_MAX_PADDING) /* This specification is derived from ISO 15765 norm which allows the transmission of messages up to 4095 bytes. */
#define LVDS_MSG_EVT_DEFAULT_MAX        8
#define LVDS_MSG_ETAT_DSGN_MAX          2
#define LVDS_MSG_DIAG_RECEIVE_NOPAD     4095
#define LVDS_MSG_DIAG_RECEIVE_MAX       (LVDS_MSG_DIAG_RECEIVE_NOPAD+LVDS_MSG_DIAG_MAX_PADDING) /* This specification is derived from ISO 15765 norm which allows the transmission of messages up to 4095 bytes. */
#define LVDS_MSG_ERL_SEND_MAX           5


#define CDE_DGT_BYTE1_RHEOSTATAGE           0
#define CDE_DGT_BYTE2_MODE                  1
#define CDE_DGT_BYTE3_DIAG                  2
#define CDE_DGT_BYTE4_RETOUR_HAPTIQUE       3
#define CDE_DGT_BYTE5_NIVEAU_HAPTIQUE       4
#define CDE_DGT_BYTE6_CDE_PV_LVDS           5
#define CDE_DGT_BYTE7_INFO_COM_OFF_LVDS     6
#define CDE_DGT_BYTE8_RESERVED              7
#define CDE_DGT_BYTE9_RESERVED              8

#define ETAT_DSGN_BYTE1_ETAT_PUSH_DGT       0
#define ETAT_DSGN_BYTE2_DEFECT              1


#define EVT_DEFAUT_DGT_BYTE1            0
#define EVT_DEFAUT_DGT_BYTE2            1

/* 500000 */
#define CMDE_DGT_BYTE6_RHEOSTATAGE                      5
#define CMDE_DGT_BYTE7                                  6
#define CMDE_DGT_BYTE8_MODE                             7
#define CMDE_DGT_BYTE9_CDE_PV_LVDS                      8

#define E_IOCTL_NOT_FOUND               -200  /* developer value, linux erros are between 1 and 131 */

typedef struct
{
/* do not rearange this data! */
unsigned char ProductID;
unsigned char MajorVersionNumber;
unsigned char MinorVersionNumber;
unsigned char SizeOfStructure;
}DISPLAY_DRV_VERS;

typedef enum
{
    DEGRADED_FIRST = 0,
    DEGRADED_NONE,
    DEGRADED_VLOW,
    DEGRADED_VHIGH,
    DEGRADED_LAST
}ePOWER_DEGRADATION;


typedef enum
{
    PRBS_NOT_ACTIVE = 0,
    PRBS_START = 1,
    PRBS_STOP = 2,
    PRBS_GETRESULT = 3
}PRBS_TEST_STATE;


typedef struct
{
    PRBS_TEST_STATE function;
    unsigned int    result;
}PRBS_TEST_OPTIONS;

typedef struct
{
    char            *data;            /* message data pointer */
    struct mutex    mutex;            /* mutual exclusion */
    unsigned int    uiLength;         /* total message length REQ: The length of the segmented message (length) codes the number of data bytes (D1 t oD6) plus 1 (SID/RSID).*/
    signed  int     uiPartialLength;  /* currently sent length */
    bool            bValid;           /* message is valid */
    bool            bChanged;         /* message is changed */
/* ... */
}LVDS_UMESSAGE; /* write messages does not have timeout */

typedef struct
{
    char *data;                                     /* message data pointer */
    wait_queue_head_t       wq_recv;                /* wait queue */
    unsigned int            uiLength;               /* total message length REQ:    The length of the segmented message (length) codes the number of data bytes (D1 t oD6) plus 1 (SID/RSID).*/
    unsigned int            uiPartialLength;        /* currently received length */
    unsigned int            uiExpectedFrame;        /* next frame type that is expected */
    atomic_t                bValid;                 /* message is valid */
    atomic_t                bError;                 /* error during transmission occured */
    /* ... */
} LVDS_BMESSAGE; /* read messages have timeouts that can be released by other threads */


typedef struct
{
    char                *data;         /* message data pointer */
    struct mutex         mutex;        /* mutual exclusion */
    unsigned int         uiLength;     /* total message length REQ:  The length of the segmented message (length) codes the number of data bytes (D1 t oD6) plus 1 (SID/RSID).*/
    bool                 bValid;       /* message is valid */
    atomic_t             iState ;      /* current state */
    wait_queue_head_t    wq_recv;      /* wait queue to notify clients */
} LVDS_ETAT_MESSAGE;


typedef struct
{
    PRBS_TEST_OPTIONS  prbsOperation;
    struct mutex       prbsmutex;
    wait_queue_head_t  wq_prbs;
}LVDS_PRBS_MESSAGE;

typedef struct
{
	LVDS_UMESSAGE       lvdsmsg_cmde_dgt;
    LVDS_UMESSAGE       lvdsmsg_cde_dgt;
    LVDS_UMESSAGE       lvdsmsg_diag_request;
    LVDS_ETAT_MESSAGE   lvdsmsg_etat_dsgn;
    LVDS_UMESSAGE       lvdsmsg_evt_default;
    LVDS_BMESSAGE       lvdsmsg_diag_response;
    LVDS_PRBS_MESSAGE   lvdsmsg_prbs;

    TimerHandle         n_cr_lvds_timer;
    TimerHandle         time_out_p2_lvds_timer; /* WARNING: this is being started by the OMESSAGE for the IMESSAGE !! */
    TimerHandle         n_cs_lvds_timer;
    TimerHandle         t_go_to_sleep_master;

    wait_queue_head_t   wq_net_stat;        /* Notify on network states */

    atomic_t            eSporadicAction;        /* sporadic action . written from multiple threads  */
    atomic_t            ePower;                 /* power state. written from multiple threads */
    atomic_t            bSegmentedSession;      /* segmented session status. written from multiple threads*/
    bool                bFirstFrameAnswered;    /* first frame answered. writen from a single thread*/
/* ... */
}LVDS_MESSAGES;


typedef struct
{
    char  *byteBuffer;
    int    iLength;
}DiagMessage;


typedef struct
{
    unsigned int  filter;
    unsigned int  option;
} GATEWAY_FILTER;



// IOCTL  MESSAGE SCHEDULER SYNC

#define SMH_OK                                                       0
#define SMH_SEND_NEXT_DIAG_STATE_NO_SEND                            -1
#define SMH_SEND_NEXT_DIAG_CONSECUTIVE_TIMEOUT                      -2
#define SMH_SEND_NEXT_DIAG_UNEXPECTED_LAST_CF_SIZE_FOUND            -3
#define SMH_SEND_NEXT_DIAG_UNEXPECTED_DIAGNOSYS_STATE               -4
#define SMH_HANDLE_DIAG_RESPONSE_STATE_NO_RECEIVE                   -5
#define SMH_HANDLE_DIAG_RESPONSE_TIMMED_OUT                         -6
#define SMH_HANDLE_DIAG_RESPONSE_SINGLE_SIZE_OVERFLOW               -7
#define SMH_HANDLE_DIAG_RESPONSE_EXPECTED_SINGLE_FRAME              -8
#define SMH_HANDLE_DIAG_RESPONSE_EXPECTED_FIRST_FRAME               -9
#define SMH_HANDLE_DIAG_RESPONSE_FIRST_SIZE_OVERFLOW                -10
#define SMH_HANDLE_DIAG_RESPONSE_EXPECTED_CONSECUTIVE               -11
#define SMH_HANDLE_DIAG_RESPONSE_CONSECUTIVE_BAD_LATENCY            -12
#define SMH_HANDLE_DIAG_RESPONSE_UNEXPECTED_FRAME_COUNTER           -13
#define SMH_HANDLE_DIAG_RESPONSE_UNKNOWN_FRAME_TYPE                 -14

/* EVT DEFAUT Errors */
#define EVT_DEFAUT_MISSING_VUC_DIAG_DEVICE                          -1
#define EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_DEVICE                      -2
#define EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_ICC                         -3


#define EXPECTED_DIAG_MSG_SIZE      7

#define DIAG_BYTE1                  0           /*  This represents the relative table position to expected input output buffer position */
#define DIAG_PCI                    1           /* Protocol Control Information */
#define DIAG_BYTE3                  2
#define DIAG_BYTE4                  3
#define DIAG_BYTE5                  4

#define DIAG_SINGLE_SID             DIAG_BYTE3
#define DIAG_SINGLE_DATA1           DIAG_BYTE4

#define DIAG_FIRST_LEN              DIAG_BYTE3
#define DIAG_FIRST_SID              DIAG_BYTE4
#define DIAG_FIRST_DATA1            DIAG_BYTE5

#define DIAG_CONSECUTIVE_DATA1      DIAG_BYTE3


#define DIAGFRAME_SINGLE                0
#define DIAGFRAME_FIRST                 1
#define DIAGFRAME_CONSECUTIVE           2

#define EXPECTED_FRAME_SINGLE           1
#define EXPECTED_FRAME_FIRST            2
#define EXPECTED_FRAME_CONSECUTIVE      4

#define EXPECTED_FRAME_ANY_STARTING     (EXPECTED_FRAME_SINGLE|EXPECTED_FRAME_FIRST)


/* This represents the relative expected position into ioclt pretransmit buffer */
#define PRETX_SINGLE_SID                            0
#define PRETX_FIRST_SID                             0


/* The length of the segmented message (length) codes the number of data bytes (D1 t oD6) plus 1 (SID/RSID). */
#define  DIAGFRAME_SINGLE_LENGTH                6  /* + SID */
#define  DIAGFRAME_FIRST_LENGTH                 5  /* + SID */
#define  DIAGFRAME_CONSECUTIVE_LENGTH           6

 /* according to Messagerie applicative */
#define LVDS_FIO_SET_SCREEN_BACKLIGHT_MAX       199
#define LVDS_FIO_SET_LUMINOSITY_MAX             15
#define LVDS_FIO_SET_HAPTICS_PROFILE_MAX        0x5 /* max valid profile value  */
#define LVDS_CAPACITIVE_HAPTICS_PROFILES_NO     0x5 /* number of allowed haptic profiles, 5 profiles BYTE1-BYTE5 */
#define LVDS_FIO_SECU_ETAT_SEV_MAX              15
#define LVDS_FIO_SET_HAPTICS_LEVEL_MAX          2 /* 3 is ivalid */
#define LVDS_FIO_SET_TOUCH_SAMPLING_RATE_MAX    -2 /* TODO: set it correctly when avaialble  */
#define LVDS_FIO_GET_INFO_DEFAUT_MAX            3
#define LDVD_NET_DIAG_BYTE1_VAL                 0x00



/*
0b000 = VEILLE
0b001 = MODE NORMAL
0b010 = MISE EN VEILLE
0b011 = REVEIL
0b100 = COM_OFF
0b101 = Non utilise
0b110 = Non utilise
0b111 = Valeur non utilisée
*/

typedef enum /* according to Messagerie applicative */
{
    LC_MAIN_NORMAL_FUNCTIONAL   =   0,
    LC_MAIN_NORMAL_REQUEST      =   1,
    LC_MAIN_NORMAL_RESPONSE     =   2,
    LC_MAIN_GO_TO_SLEEP         =   3,
    LC_INVALID                  =   0xFF
}eLIFECYCLE_PHASE;


typedef enum
{
    LIFECYCLE_NET_SHUTDOWN,
    LIFECYCLE_NET_CANCEL_SHUTDOWN,
    LIFECYCLE_NET_INIT,
    LIFECYCLE_NET_INVALID,
}eNET_LIFE_PHASE;


typedef enum /* according to Messagerie applicative */
{
    SCREEN_ON   = 0,    //0b00 = Pas de demande
    SCREEN_DARK_0,      //0b01 = Dark 0 demande
    SCREEN_DARK_2,      //0b10 = Dark 2 demande
    SCREEN_INVALID,     //0b11 = Invalide
}eSCREEN_MODE;

typedef enum
{
    /* output */
    SPORADIC_SLEEP=0,
    SPORADIC_SEND,
    SPORADIC_RECEIVE,
    SPORADIC_GO_TO_SLEEP,
    SPORADIC_READ_ERL,
    SPORADIC_SET_ERL,
    SPORADIC_MSG_TEST_MASTER_WRITE,
    /* input */
    SPORADIC_FAILED = 10,
    SPORADIC_SUCCESS
}SPORADIC_ACTION;

typedef enum
{
  TIMER_CREATED = 0,
  TIMER_EXECUTE_ONCE,
  TIMER_STOP_EXECUTION
}eDISABLE_DISP_STATE;


/* Priority Manager */

#define MAX_SPORADIC_MESSAGES       6
#define CURRENT_SPORADIC_MESSAGES   5
#define MESSAGE_POOL_EMPTY          0

#define PRIO1_POS                   0
#define PRIO2_POS                   1
#define PRIO3_POS                   2
#define PRIO4_POS                   3
#define PRIO5_POS                   4
#define PRIO6_POS                   5

#define DIAG_RECV_MASK              0b00000001
#define DIAG_SEND_MASK              0b00000010
#define ERL_SET_MASK                0b00000100
#define ERL_READ_MASK               0b00001000
#define TEST_MASTER_WRITE_MASK      0b00010000



typedef enum
{
    MSG_NULL               = 0,
    MSG_DIAG_RECV          = DIAG_RECV_MASK,
    MSG_DIAG_SEND          = DIAG_SEND_MASK,
    MSG_ERL_SET            = ERL_SET_MASK,
    MSG_ERL_READ           = ERL_READ_MASK,
    MSG_TEST_MASTER_WRITE  = TEST_MASTER_WRITE_MASK
}MSG_SPO;

struct SMH_PRIO_MGR
{
    unsigned int    MessagePool;
    unsigned char   MessagePoolSize;
    MSG_SPO         PriorityPool[MAX_SPORADIC_MESSAGES];
};

#define MILI_TO_MICRO(X)                ((X)*1000)
#define MILI_TO_NS(X)                   (MILI_TO_MICRO(X)*1000)
#define N_Cr_LVDS_max                   MILI_TO_MICRO(100)  /* 100ms */ /* The segmented session is stopped by the consumer (the consumer ignores the following CF frames) when the latency of a CF is higher than 100ms */
#define N_Cs_LVDS_max                   MILI_TO_MICRO(90)   /*  90ms */ /* The segmented session is stopped by the producer when the time between two consecutive CF frame is higher than 90ms */

/* This time-out starts from the last frame of Diag_REQ belonging to the segmented request. At the end of this time, the master stops the emission of the response frames, DIAG_REP.*/
#define TIME_OUT_P2_LVDS                MILI_TO_MICRO(500)   /*  500ms */  /* Ionut L. Changed timeout value from 50ms to 500ms with CR OvipRbt#37478 */

#define CF_NO_CHANCE_TO_RECEIVE_IN_TIME 100 /* us */

#if 0
typedef enum
{

}SMH_ERROR;
#endif
typedef int eSMH_ERROR;  /*TODO:  to be updated in enum later */


/* outside interface of segmented message handler for message handler */

void                    SMH_Init(void);
void                    SMH_ActivatePriorityMessage( MSG_SPO msg);
void                    SMH_DeactivatePriorityMessage( MSG_SPO msg);
bool                    SMH_IsMessageActive(MSG_SPO msg);
bool                    SMH_IsPriorityMessageActivated(MSG_SPO msg);
MSG_SPO                 SMH_PRIO_GetNextSpoAction(void);

SPORADIC_ACTION         SMH_GetNextDiagnosisAction(SPORADIC_ACTION lastActionStatus);
SPORADIC_ACTION         SMH_GetNextSporadicAction(SPORADIC_ACTION lastActionStatus);
eSMH_ERROR              SMH_SendNextDiagnosisMessage(unsigned char* cMsg);
eSMH_ERROR              SMH_HandleDiagnosisResponseMessage(const unsigned char * cMsg); /* reads next sporadic slot. runs in message handler thread context!! */
ePOWER_DEGRADATION      IO_GetPowerState(void);
int                     IO_GetCdeDgt( char* cBuffer);
int                     IO_GetCmdeDgt( char* cBuffer);
int                     IO_SetEvtDefault(const char* pBuffer);
int                     IO_SetEtatDsgn(const char* pBuffer);
bool                    SLink_GetVlowStatus(void);
void                    IO_NotifyMissingSlave(void);
enum hrtimer_restart    disable_disp_timer_expired(struct hrtimer* timer);


/* Gateway kernel Api*/
int gateSendDiagRequest(const DiagMessage* dMsg);
int gateRetriveDiagResponse(DiagMessage* dMsg);

int ioctlPrintStatistics(void);
void IO_NotifyPRBSStatus(void);


/* signal masks */
/*           Byte 1                                    Byte 2
 * | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |        | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
 *
 *
 * */

/* cde */
#define CDE_LUMINOSITE_MASK                     0b00001111
#define CDE_DGT_ENABLE_MASK                     0b00010000
#define CDE_DIAG_MUX_MASK                       0b00100000
#define CDE_DMD_DARK_MASK                       0b11000000
#define CDE_INTERD_MEMO_DEF_MASK                0b00000010
#define CDE_DEM_EFAC_DEF_MASK                   0b00000100
#define CDE_SECU_ETAT_SEV_MASK                  0b01111000
#define CDE_NIVEAU_HAPTIQUE                     0b00000011
#define CDE_INFO_COM_OFF_MASK                   0b00000001

/* cmde */
#define CMDE_LUMINOSITE_MASK                    0b00001111
#define CMDE_DGT_ENABLE_MASK                    0b00000100
#define CMDE_DMD_DARK_MASK                      0b00011000
#define CMDE_INTERD_MEMO_DEF_MASK               0b01000000
#define CMDE_DEM_EFAC_DEF_MASK                  0b00100000
#define CMDE_SECU_ETAT_SEV_MASK                 0b11110000
#define CMDE_NIVEAU_HAPTIQUE                    0b00000011
#define CMDE_INFO_COM_OFF_MASK                  0b10000000

/* etat */
#define SECU_ETAT_SEV_MASK                  0b01111000

#define INFO_COM_OFF_MASK                   0b00000001

#define DEF_TIM_VIDEO_MASK                  0b11110000

/* evt_defaut */
#define TYPE_EVT_MASK                       0b00000001
#define PERT_CTX_BSI_MASK                   0b00000010
#define DEGRADE_MASK                        0b01111100

/*tactile */
#define DEF_INF_TACTILE                     0b00001111


/* */
#define GT_SLEEP_TIMEOUT                    300 /* ms */
#define DIS_DISP_TIMEOUT                    12  /* sec */


#define DEFECT_ON_VIDEO_OR_TOUCH            4

#define CUSTOMER_DIAG_DGT_DEFECT_EVENT_PAYLOAD  LVDS_MSG_EVT_DEFAULT_MAX    /* 8 bytes */
#define CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL    ( CUSTOMER_DIAG_DGT_DEFECT_EVENT_PAYLOAD + 2)

#define MAX_NO_LVTR_FILTERS             6
#define REMOVE_ALL_FILTERS             -1

#define PRBS_OK    0
#define PRBS_FAIL -1

#endif
