/*
 *  LVDS Driver Wave1_5: public header file for lvds driver io. derived from driver private interfaces
 *
 *  interface for LVDS driver tracing interface to user L&T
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
 *  History of changes:
 *  Date            Author                Reason
 *  17.11.2015      Lavinia Dumitru       MRNEVSgp#8627: BWS Change for 2nd Display done inside lvds_ts driver 
 *	27.07.2015		Dan Ursache			  MRNEVSgp#5064: [SSW][Graphics and Video] System dont reset if wrong display is connected to the system 
 *  30.06.2015		George Apostol	 	  MRNEVSgp#4259: [CR][SSW][InputDevice] W2 V5.1 re-base to Wave1 OVIP:5.3.0.33
 *  22.04.2015      Ionut Lismanu         Added new ioctl to get driver state set by LCS (OvipRbt#34179)
 *  28.11.2014      Mihaela Carp          Priority on sporadic slots (OvipRbt#25750)
 *  12.11.2014      Ionut Lismanu         Merge Touch Simulation Implementations(OvipRbt#24483)
 *  11.11.2014      Olivia Popa           Merge on Wave1_5
 *  29.10.2014      Ionut Lismanu         Added new iocontrols for test purpose( OvipRbt#22466 )
 *  23.10.2014      Mihaela Carp          OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  20.10.2014      Alexandru OANA        Merge on SOP2 from SOP1
 *  19.08.2014      Olivia POPA           Updated L&T module intervals
 *  20.12.2013      Andrei Zanoaga        Updated with latest interfaces
 *  30.09.2013      Andrei Zanoaga        Update DiagMessage
 *  13.08.2013      Andrei Zanoaga        Updated with latest interfaces
 *  01.07.2013      Andrei Zanoaga        Added L&T support for user
 *  15.07.2013      Andrei Zanoaga        Changed vlow values
 *  07.05.2013      Alin Liteanu          Added IOCTL for Supervision, Message Scheduler Errors
 *  13.03.2013      Andrei Zanoaga        First version
 */

#ifndef LVDS_TS_H
#define LVDS_TS_H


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

/* GATEWAY EXTRA */
#define GATE_MAX_ALLOWED_MSG_SIZE                   600     //bytes
#define UPSTREAM_MAX_DATA_SIZE                      244
#define UPSTREAM_MAX_MSG_SIZE                      (0x10 * UPSTREAM_MAX_DATA_SIZE)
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

#define LVDS_FIO_GET_NETWORK_AVAILABILITY_STATUS    _IOR('t',0xAA,int)

/* getter and setter for C_Absent_LVDS */

#define LVDS_SUPERVISION_CABSENT_GET                _IOR('t', 0xAB, unsigned int*)
#define LVDS_SUPERVISION_CABSENT_SET                _IOW('t', 0xAC, unsigned int*)

/* missing IOCTLs for LINE FAULT */
#define LVDS_FIO_SET_LFLT_COUNTER                   _IOW('t', 0xAD, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */
#define LVDS_FIO_NOTIFY_LFLT_SUPERVISION            _IOR('t', 0xAE, int* )  /* will block until error happens */

/* req SyrdSSW: 5457,5458 */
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
#define LVDS_FIO_SET_EMI_CALIBRATION                _IOW('t',0xBF, unsigned int*)
#define LVDS_FIO_GATE_SEND_DIAG_REQUEST             _IOW('t', 0xC0, char*)
#define LVDS_FIO_GET_DRIVER_LCS_STATE               _IOR('t', 0xC1, unsigned int*)

#define LVDS_FIO_GET_NETWORK_LFLT_STATUS            _IOR('t',0xC2,int)				/* line fault - true or false */
#define LVDS_FIO_GET_NETWORK_FIRST_CONN_STATUS      _IOR('t',0xC3,int)				/* connection was established at least once - true or false */

#define LVDS_FIO_GET_LFLT_SECOND_COUNTER            _IOW('t', 0xC4, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */
#define LVDS_FIO_SET_LFLT_SECOND_COUNTER            _IOW('t', 0xC5, int* )  /* the counter of consecutive LFLT samples indicating LFLT in state active */

#define LVDS_FIO_ENABLE_DISPLAY                     _IOW('t', 0xC6, bool*)
#define LVDS_FIO_BWS2_VALUE                         _IOW('t', 0xC7, int)

#define LVDS_FIO_GET_SER_ERR_CNT                    _IOR('t', 0xC8, unsigned int*)

/* display coding */
#define DISPLAY_MAX_CODING                          128

typedef struct
{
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
    LIFECYCLE_NET_INVALID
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
    GW_SEND_READY = 0,
    GW_STOPPED,
    GW_WAIT_ON_RTP,
    GW_SEND_LVDS,
    GW_WAIT_LVDS,
    GW_SEND_RTP,
    GW_INVALID
}eGW_STATE;

typedef enum
{
    MSGSCH_SEND_HEADER_FRAME = 0,
    MSGSCH_READ_FRAME_FROM_DISPLAY,
    MSGSCH_READ_FRAME_FROM_DISPLAY_RECV_UART,
    MSGSCH_READ_FRAME_FROM_DISPLAY_RECV_UART_SUCCESS,
    MSGSCH_SEND_FRAME_FROM_DISPLAY,
    MSGSCH_SHOULD_READ_FROM_DISPLAY,
    MSGSCH_SEND_WRITE_FRAME,
    MSGSCH_TIMER_RESTART,
    MSGSCH_TIMER_STOP,
    MSGSCH_TIMER_WAIT,
    MSGSCH_CHECK_CONNECTION,
    MSGSCH_INVALID
}eMSGSCH_STATE;


/* IDs Usage:

000   -040           LVDS Msg Scheduler
040   -050           Serial Link
050   -060           Uart Driver
060   -070           LVDS-IO
070   -110           LVDS Segmented Message Scheduler
110   -128           LVDS Touch Screen
128   -150(MAX)      LVDS Gateway
*/

#define LOG_START_MSGSCH                        0
#define LOG_START_SERLNK                        40
#define LOG_START_MX6UART_DRV                   50
#define LOG_START_LVDS_IO                       60
#define LOG_START_SGM_MSG                       70
#define LOG_START_TOUCH_SCREEN                  110
#define LOG_START_GATEWAY                       128
#define LOG_MAX_OFFSET                          150

#define LOG_END_MSGSCH                         (LOG_START_SERLNK-1)
#define LOG_END_SERLNK                         (LOG_START_MX6UART_DRV-1)
#define LOG_END_MX6UART_DRV                    (LOG_START_LVDS_IO-1)
#define LOG_END_LVDS_IO                        (LOG_START_SGM_MSG-1)
#define LOG_END_SGM_MSG                        (LOG_START_TOUCH_SCREEN-1)
#define LOG_END_TOUCH_SCREEN                   (LOG_START_GATEWAY-1)
#define LOG_END_GATEWAY                        LOG_MAX_OFFSET


/* Public content: user mode */
#define ENTRY_MAX_DATA_SIZE                     4

struct error_array_entry
{
unsigned int timestamp;
unsigned int counter;
unsigned int data[ENTRY_MAX_DATA_SIZE];
};

struct ring_entry
{
unsigned int uiEntry;           /* most significant byte will be entry header */
unsigned int uiTimestamp;
unsigned int data[ENTRY_MAX_DATA_SIZE];
};

/* general  */

#define ERROR_ARRAY_MAX_ERRORS              150
#define ERROR_ARRAY_MAX_DATA                (ERROR_ARRAY_MAX_ERRORS * sizeof(struct error_array_entry))
#define LOG_HEADER                          0xBED00000U
#define LOG_HEADER_MASK_INV                 0x000000FFU
#define LOG_HEADER_OPTIONS_MASK             0x000F0000U
#define LOG_HEADER_MASK                     0xFFF00000U
#define LOG_VERBOSITY_LEVEL                 0x00000F00U

#define LOG_BIG_ENDIAN_MASK                 0x0F
#define LOG_ASCII_MASK                      0xF0

/*  *** log config *** */

#define LOG_GET_LEVEL_MIN                   0xF
#define LOG_GET_LEVEL_MAX                   0xE
#define LOG_GET_USE_STATIC_ARRAY            0xFF
#define LOG_GET_USE_RING_BUFFER             0xFFF


/* MACRO */

#define LOG_LEVEL_RESERVED              0
#define LOG_LEVEL_DEBUG_OVERFLOW        256
#define LOG_LEVEL_DEBUG                 512
#define LOG_LEVEL_WARNING               2048
#define LOG_LEVEL_ERROR                 8192
#define MAX_LT_SIZE                     (ENTRY_MAX_DATA_SIZE* sizeof(unsigned int))

#define ENTRY_COUNTER_OFFSET             1
#define LOG_ARRAY_TOUCH                 (1 << 31)
#define LOG_ARRAY_TOUCH_INV             (~(LOG_ARRAY_TOUCH))

#define MAX_NO_LVTR_FILTERS             6
#define REMOVE_ALL_FILTERS              -1


typedef struct _DiagMessage
{
    char * byteBuffer;
    int        iLength;
}DiagMessage;

typedef struct
{
    unsigned int  filter;
    unsigned int  option;
} GATEWAY_FILTER;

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

struct LVDS_EMI_CALIB
{
unsigned char Preemphasis;
unsigned char Spread_Spectrum;
unsigned char Spread_Spectrum_Deserializer;
unsigned char Cable_Equalizer;
unsigned char DataValid;
};

#endif
/* End of Public content: user mode */
