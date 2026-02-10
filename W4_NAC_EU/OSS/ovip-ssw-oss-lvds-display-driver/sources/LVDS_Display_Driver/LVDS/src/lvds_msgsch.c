/*
 *  LVDS Driver Wave2_5: message scheduler
 *  For more details look to LVDS_Network_Layer design object under LVDS_MessageScheduler.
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
 *  Date            Author                  Reason
 *  26-03-2019      Ceban Eugeniu           Wrong count for deserializer failures on LVDS driver (WaveXRbt#9207)
 *  31.08.2017      Ceban Eugeniu           MRNEVSgp#44149: RC_LVDS_BIDIR.0221 not conforming, TEST_MASTER_WRITE incorrect answer 
 *  13.06.2016      Iulian Ungureanu        Fix for MRNEVSgp#23099: C_Absent_LVDS takes value 1 after supervision deactivated 
 *  02.11.2015      Lavinia Dumitru         MRNEVSgp#7377: LVDS driver tries to configure the serializer even though there is no display connected
 *  15.10.2015      Dan Ursache             C_Absent_LVDS counter incremented in case of an electrical error
 *  25.03.2015      Olivia Popa             Merge on WAVE2_5 from WAVE1_5
 *  26.02.2015      Olivia Popa             Change CRC calculation for TMW
 *  06.02.2015      Mihaela Carp            CRC error on multi gestures press using DG7TP display(OvipRbt#29353)
 *  30.01.2015      Olivia Popa             Modified TMW frame length
 *  27.01.2015      Ionut Lismanu           Fixed first press not took into consideration after exiting COM_OFF(OvipRbt#28674)
 *  12.10.2014      Andrei Zanoaga          patched for kernel 3.10 (no device tree)
 *  20.11.2014      Andrei Zanoaga          EMI Calibration
 *  12.11.2014      Ionut Lismanu           Merge Touch Simulation Implementations(OvipRbt#24483)
 *  04.11.2014      Aboobacker Siddiq       Adapted for NAC RCC CN Board
 *  29.10.2014      Ionut Lismanu           Added new iocontrols for test purpose( OvipRbt#22466 )
 *  31.10.2014      Alexandru OANA          Bring PRBS on SOP2
 *  16.10.2014      Radu Ioan               PRBS_Test
 *  15.10.2014      Alexandru OANA          Merge on SOP1 from SOP2
 *  04.09.2014      Dan Dulman              Added touch simulation mode (OvipRbt#20669)
 *  01.08.2014      Olivia POPA             Return error if kernel/user space write failed
 *  31.07.2014      Andrei Zanoaga          Added new messages for capacitive multitouch displays & new scheduling table
 *  28.07.2014      Alexandru OANA          Splitted logging ID ranges
 *  25.07.2014      Alexandru OANA          Replaced printk with DLT logs
 *  30.05.2014      Alexandru OANA          Changed RT PRIO for LVDS_MsgSch thread
 *  24.04.2014      Alexandru OANA          Increment C_Absent_LVDS only if the supervision is ON and COM_OFF is not active
 *  07.01.2014      Andrei Zanoaga          networking availability will be reported with delay to apps
 *  13.12.2013      Andrei Zanoaga          fixed networking availability and scheduling table issues
 *  09.12.2013      Andrei Zanoaga          minor changes
 *  18.10.2013      Andrei Zanoaga          improved tracing
 *  12.08.2013      Andrei Zanoaga          added new io controls according to requirements
 *  05.08.2013      Andrei Zanoaga          Added traces for UART Trafic
 *  09.07.2013      Andrei Zanoaga          Fixed message table index after PNP.
 *  10.06.2013      Andrei Zanoaga          Fixed startup without display connected.  add retry config loop.  PnP support.
 *  07.05.2013      Alin Liteanu            Added functions for Message Scheduler Errors (needed by IOCTL)
 *  13.03.2013      Alin Liteanu            First version
 *
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/mutex.h>
#include <linux/delay.h>
#include <asm/atomic.h>
#include <asm/uaccess.h>
#include "lvds_msgsch.h"
#include "lvds_touchscreen.h"
#include "lvds_io.h"
#include "lvds_timer.h"
#include "mx6_lvds_uart.h"
#include <lvds_serial_link.h>
#include "lvds_trace.h"
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/sched/rt.h>

/*LOG & TRACE */

#define LOG_ID_SEND_WRITE_FRAME                                     ( LOG_START_MSGSCH+ 0 )
#define LOG_ID_SEND_HEADER_FRAME                                    ( LOG_START_MSGSCH+ 1 )
#define LOG_ID_RECV_READ_FRAME                                      ( LOG_START_MSGSCH+ 2 )

#define LOG_ID_LVDS_ELECTRICAL_ERROR                                ( LOG_START_MSGSCH+ 3 )
#define LOG_ID_LVDS_ELECTRICAL_ERROR_TEXT                           "MSGSCH_ERR_CABLE"

#define LOG_ID_MSGSCH_NETINACTIVE                                   ( LOG_START_MSGSCH+ 4 )
#define LOG_ID_MSGSCH_NETINACTIVE_TEXT                              "MSGSCH_NET_INACT"

#define LOG_ID_MSGSCH_VLOW                                          ( LOG_START_MSGSCH+ 5 )
#define LOG_ID_MSGSCH_VLOW_TEXT                                     "MSGSCH_VLOW*****"

#define LOG_ID_MSGSCH_SEND_TMOUT                                    ( LOG_START_MSGSCH+ 6 )
#define LOG_ID_MSGSCH_SEND_TMOUT_TEXT                               "MSGSCH_SEND_TOUT"

#define LOG_ID_MSGSCH_RECV_ERROR                                    ( LOG_START_MSGSCH+ 7 )
#define LOG_ID_MSGSCH_RECV_ERROR_TEXT                               "MSG_RECV %i  %i "

#define LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT                         ( LOG_START_MSGSCH+ 8 )
#define LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT_STAT_TEXT               "SLOT%i  %i  %i "

#define LOG_ID_MSGSCH_UNKNOWN_FRAME                                 ( LOG_START_MSGSCH+ 9 )
#define LOG_ID_MSGSCH_UNKNOWN_FRAME_TEXT                            "MSGSCH_UNK_FRAME"

#define LOG_ID_MSGSCH_SENDHEADERFRAME                               ( LOG_START_MSGSCH + 10 )
#define LOG_ID_MSGSCH_SENDHEADERFRAME_TEXT                          "MSG_SEND_HDR %i "

#define LOG_ID_MSGSCH_SENDWRITEFRAME                                ( LOG_START_MSGSCH + 11 )
#define LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT                           "MSG_SEND_WRT %i "
#define LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB                       "TESTABILITY_ %i "
#define LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_2                     "TTBTY_NOTIME %i "
#define LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_3                     "TTBTY_SENT      "

#define LOG_ID_MSGSCH_SENDREADFRAME                                 ( LOG_START_MSGSCH + 12 )
#define LOG_ID_MSGSCH_SENDREADFRAME_TEXT                            "MSG_DG4T_REA %i "

#define LOG_ID_MSGSCH_UART_WRITETIMEOUT                             ( LOG_START_MSGSCH + 13 )
#define LOG_ID_MSGSCH_UART_WRITETIMEOUT_TEXT                        "MSGWRI_UART_TOUT"


#define LOG_ID_MSGSCH_UART_READTIMEOUT                              ( LOG_START_MSGSCH + 14 )
#define LOG_ID_MSGSCH_UART_READTIMEOUT_TEXT                         "MSGREA_UART_TOUT"


#define LOG_ID_MSGSCH_WRITE_REFRESH_FAIL                            ( LOG_START_MSGSCH + 15 )
#define LOG_ID_MSGSCH_WRITE_REFRESH_FAIL_TEXT                       "MSGREF_W_FRA %i "

#define LOG_ID_MSGSCH_CRC_CHECK_ERROR                               ( LOG_START_MSGSCH + 16 )

#define LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR                            ( LOG_START_MSGSCH + 17 )
#define LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR_TEXT                       "MSG_DIA_FAIL %i "

#define LOG_ID_MSGSCH_TIMER_RESTART                                 ( LOG_START_MSGSCH + 18 )
#define LOG_ID_MSGSCH_TIMER_RESTART_TEXT                            "RESTARTING TIMER"

#define LOG_ID_MSGSCH_COM_OFF_STATE                                 ( LOG_START_MSGSCH + 19 )
#define LOG_ID_MSGSCH_COM_OFF_STATE_TEXT                            "COMOFF_STATE %i "

#define LOG_ID_MSGSCH_THREAD_PRIO                                   ( LOG_START_MSGSCH + 20 )
#define LOG_ID_MSGSCH_THREAD_PRIO_TEXT                              "TH_PRI_STATE %i "

#define LOG_ID_MSGSCH_TS_INIT_STATE                                 ( LOG_START_MSGSCH + 21 )
#define LOG_ID_MSGSCH_TS_INIT_STATE_TEXT                            "TS_INIT_STAT %i "

#define LOG_ID_MSGSCH_LVDS_THREAD                                   ( LOG_START_MSGSCH + 22 )
#define LOG_ID_MSGSCH_LVDS_THREAD_TEXT                              "LVDS_THRD_ST %i "
#define LOG_ID_MSGSCH_LVDS_TIMER_TEXT                               "TIMER_TEST__ %i "

#define LOG_ID_MSGSCH_LVDS_TIMERS                                   (LOG_START_MSGSCH + 23 )
#define LOG_ID_MSGSCH_LVDS_TIMERS_FAIL_CREATE_TEXT                  "FAIL_CREAT_TIMER"
#define LOG_ID_MSGSCH_LVDS_TIMERS_MAIN_FAIL_START_TEXT              "FAIL_ST_MA_TIMER"
#define LOG_ID_MSGSCH_LVDS_TIMERS_MAIN_NOT_RUN_TEXT                 "MAIN_TIM_NOT_RUN"
#define LOG_ID_MSGSCH_LVDS_TIMERS_INVALID_PARAM_TEXT                "TIMER_WAIT_IN_PR"
#define LOG_ID_MSGSCH_LVDS_TIMERS_NOT_RESTARTED_TEXT                "TIMER_NOT_RESTAR"

#define LOG_ID_MSGSCH_INVALID_SLOT_NUMBER                           (LOG_START_MSGSCH + 24 )
#define LOG_ID_MSGSCH_INVALID_SLOT_NUMBER_TEXT                      "INVALID_SLOT_IDX"

#define LOG_ID_MSGSCH_LVDS_THREAD_STATS                             (LOG_START_MSGSCH + 25 )

#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_CTR_ERRORS_TEXT        "SLOT_CTR_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_VLOW_ERRORS_TEXT       "SLOT_VLW_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UNK_FR_TYPE_ERRORS_TEXT     "UNK_FR_T_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_HEAD_FRAMES_ERRORS_TEXT     "HDER_FRA_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_SND_CLIENT_ERRORS_TEXT      "SND_CLNT_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_READ_FRA_ERRORS_TEXT        "READ_FRA_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_WRIT_FRA_ERRORS_TEXT        "WRIT_FRA_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_TIMEO_ERRORS_TEXT      "SLOT_TMO_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_SEND_ERRORS_TEXT       "UART_SND_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRC_CHCK_ERRORS_TEXT        "CRC_CHCK_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_INF_TACT_ERRORS_TEXT        "INF_TACT_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_OVR_ERRORS_TEXT    "UART_RCV_OVR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_PAR_ERRORS_TEXT    "UART_RCV_PAR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FRM_ERRORS_TEXT    "UART_RCV_FRM %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FIFO_ERRORS_TEXT   "UART_RCV_FIF %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_TIMO_ERRORS_TEXT   "UART_RCV_TIM %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRITICAL_ERRORS_TEXT        "CRITICAL_ERR %i "
#define LOG_ID_MSGSCH_LVDS_THREAD_STATS_LAST_SLOT_ERRORS_TEXT       "LAST_SLT_ERR %i "

#define LOG_ID_MSGSCH_LVDS_ERL                                      (LOG_START_MSGSCH + 26 )
#define LOG_ID_MSGSCH_LVDS_ERL_READ_TEXT                            "LVDS_ERL_READ   "
#define LOG_ID_MSGSCH_LVDS_ERL_READ_ERR_TEXT                        "LVDS_ERL_REA_ERR"
#define LOG_ID_MSGSCH_LVDS_ERL_SET_TEXT                             "LVDS_ERL_SET    "
#define LOG_ID_MSGSCH_LVDS_ERL_SET_ERR_TEXT                         "LVDS_ERL_SET_ERR"
#define LOG_ID_MSGSCH_LVDS_ERL_EMI_OK                               "LVDS_ERL_EMI_OK "
#define LOG_ID_MSGSCH_LVDS_ERL_EMI_ERROR                            "LVDS_ERL_EMI_ERR"
#define LOG_ID_MSGSCH_LVDS_ERL_PRBS                                 "LVDS_PRBS_START "

#define LOG_ID_MSGSCH_LVDS_ERL2                                     (LOG_START_MSGSCH + 27 )
#define LOG_ID_MSGSCH_FRAME_TYPE                                    (LOG_START_MSGSCH + 28 )
#define LOG_ID_MSGSCH_FRAME_TYPE_TEXT                               "CRCFRAMETYPE %i "
#define LOG_ID_RECV_READ_SECOND_PART_FRAME                          (LOG_START_MSGSCH + 29 )    /* Log id to print the second 16 bytes chunk from ETAT_DGT_FRAME */


#define LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP                       (LOG_START_MSGSCH + 30 )
#define LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP_START_TEXT            "TMR_DSBL_DISP_ST"
#define LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP_EXP_TEXT              "TMR_DSBL_DISP_EX"

#define LOG_ID_MSGSCH_LVDS_C_ABSENT                                 ( LOG_START_MSGSCH + 31 )
#define LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT                            "C_ABSENT_VAL %i "

#define LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR                          ( LOG_START_MSGSCH+ 32 )
#define LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_STAT_TEXT                "TMRI%i  %i  %i  "          /* Log is printed when the timer slot is not correct */
#define LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_TIMEOUT_TEXT             "TMRE%i  %i  %i  "          /* Log is printed when the timer exit with timeout */

#define LOG_ID_MSGSCH_SER_ERR                                       ( LOG_START_MSGSCH+ 33 )
#define LOG_ID_MSGSCH_SER_ERR_TEXT                                  "SER_ERR_CNT %i  "

/*END LOG & TRACE */
extern int mx6_uart_get_drv_mode; /* needed in macros length */
#define COUNT_TACTILE                               true                  /* True if we will count INFO_TACTILE in order to compute gC_Absent_LVDS_MAX */

/* Timeouts */
 #define T_SLOT                            5000U                /* 5000 Slot time. (microseconds) */
 #define T_TRANS_TIMEOUT                   4000U                /* 4000 Usable slot time. (microseconds) */

/* 115200 */
#define T_BYTE_TIME_S1                              100U                  /* Nominal byte time. (microseconds) */
#define T_BYTE_MIN_TIME_S1                          96U                   /* Min byte time. (microseconds) */

/* 500000 */
#define T_BYTE_TIME_S2                              25U                  /* Nominal byte time. (microseconds) */
#define T_BYTE_MIN_TIME_S2                          22U                   /* Min byte time. (microseconds) */
#define T_BYTE_MIN_TIME                             ( mx6_uart_get_drv_mode  == (UART3_SOP2) ? (T_BYTE_MIN_TIME_S2) : (T_BYTE_MIN_TIME_S1) )
#define T_BYTE_MAX_TIME                             (T_BYTE_MIN_TIME + (T_BYTE_MIN_TIME/5))  /* Max byte time. (microseconds) */
#define T_WRITE_TIMEOUT                             ( T_SLOT / 25 )      /* Uart write timeout value. (microseconds) */
#define T_READ_FIRST_BYTE_TIMEOUT                   ( T_SLOT / 5 * 2 )   /* Uart read timeout value for the first byte in a sequence. (microseconds) */
#define T_MIN_SLOT_TIME                             ( T_SLOT - T_TRANS_TIMEOUT + (mx6_uart_get_drv_mode  == (UART3_SOP2) ? (T_BYTE_TIME_S2) : (T_BYTE_TIME_S1)) ) /* Minimum available time in slot. (microseconds) */
#define T_SUPERVISION                               2000000U              /* The necessary timeout to declare missing slave. (microseconds) */
#define T_MILISECCOND                               1000U                 /* Macro for a miliseccond in us */
#define T_INFO_TACTILE_RECOVERY                     2000000U              /* The necessary time to declare MANAGE_TOUCHSCREEN_COMMANDS function ok ( microseconds ) */
#define T_INFO_TACTILE_TIMEOUT                      300000U               /* The necessary time to declare MANAGE_TOUCHSCREEN_COMMANDS function to recovery ( microseconds ) */
#define T_TWO_SECONDS                               (T_SUPERVISION / 1000) / SER_LINK_CONFIG_DISPLAY_UNPLUG_TIME_MS

/* Frame IDs*/
#define SYNC                                0x79U
#define ACK_DISPLAY                         0xC3U
#define ACK_TEST_TOOL                       0x5AU
#define SERIALIZER                          0x80U
#define DESERIALIZER                        0x90U
#define SLAVE_MICRO                         0xA5U
#define TEST_TOOL_MICRO                     0xA5U

/* Key bytes indexes */
#define ACK_BYTE_IDX                        0U
#define SYNC_BYTE_IDX                       0U
#define DEV_ADDR_BYTE_IDX                   1U
#define ID_BYTE_IDX                         2U
#define DLC_BYTE_IDX                        3U

/* Message IDs 115200 */
#define ID_MSG_CDE_DGT                      0x01U
#define ID_MSG_INFO_TACTILE                 0x20U
#define ID_MSG_EVT_DEFAULT                  0x30U
#define ID_MSG_ETAT_DSGN                    0x23U
#define ID_MSG_DIAG_REP                     0x3DU
#define ID_MSG_DIAG_REQ                     0x3CU
#define ID_MSG_SPO                          0x00U
#define ID_TEST_MASTER_WRITE                0x3AU


/* Message IDs 500000 */
#define ID_MSG_CMDE_DGT                     0x02U
#define ID_MSG_ETAT_DGT                     0x31U

/* Index of the first data byte in the read or the write frame */
#define READ_FRAME_DATA_OFFSET              1U  /* ACK */
#define WRITE_FRAME_DATA_OFFSET             4U  /* SYNC, DEV_ADDR, ID, DLC */
#define ETAT_DGT_TO_ETAT_DSGN_MAPPING       24U
#define ETAT_DGT_TO_EVT_DEFAUT_MAPPING      27U

/* Frame DLC ( Data bytes count + 1 (for the CRC byte) ) 115200 */
#define DLC_CDE_DGT                         9U
#define DLC_DIAG_REQ                        9U
#define DLC_DIAG_REP                        9U
#define DLC_INFO_TACTILE                    12U
#define DLC_ETAT_DSGN                       3U
#define DLC_EVT_DEFAULT                     9U
#define DLC_TEST_MASTER_READ_SOP1           9U
#define DLC_TEST_MASTER_WRITE_SOP1          18U

/* Frame DLC ( Data bytes count + 1 (for the CRC byte) ) 500000 */
#define DLC_CMDE_DGT                        21U
#define DLC_ETAT_DGT                        51U
#define DLC_TEST_MASTER_READ_SOP2           9U
#define DLC_TEST_MASTER_WRITE_SOP2          91U

#define DLC_TEST_MASTER_READ                (( mx6_uart_get_drv_mode  == (UART3_SOP2) ? (DLC_TEST_MASTER_READ_SOP2) : (DLC_TEST_MASTER_READ_SOP1)))
#define DLC_TEST_MASTER_WRITE               (( mx6_uart_get_drv_mode  == (UART3_SOP2) ? (DLC_TEST_MASTER_WRITE_SOP2)  : (DLC_TEST_MASTER_WRITE_SOP1)))

/* Full Frame size 115200 */
#define FRAME_LENGHT_CDE_DGT            ( WRITE_FRAME_DATA_OFFSET + DLC_CDE_DGT )         /* { SYNC, DEV_ADDR, ID, DLC, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGHT_DIAG_REQ           ( WRITE_FRAME_DATA_OFFSET + DLC_DIAG_REQ )        /* { SYNC, DEV_ADDR, ID, DLC, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGHT_DIAG_REP           ( READ_FRAME_DATA_OFFSET  + DLC_DIAG_REP )        /* { ACK, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGHT_INFO_TACTILE       ( READ_FRAME_DATA_OFFSET  + DLC_INFO_TACTILE )    /* { ACK, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGHT_ETAT_DSGN          ( READ_FRAME_DATA_OFFSET  + DLC_ETAT_DSGN )       /* { ACK, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGHT_EVT_DEFAULT        ( READ_FRAME_DATA_OFFSET  + DLC_EVT_DEFAULT )     /* { ACK, DATA_PLUS_CRC[0...DLC] }*/

/* Full Frame size 500000 */
#define FRAME_LENGTH_CMDE_DGT            ( WRITE_FRAME_DATA_OFFSET + DLC_CMDE_DGT)        /* { SYNC, DEV_ADDR, ID, DLC, DATA_PLUS_CRC[0...DLC] }*/
#define FRAME_LENGTH_ETAT_DGT            ( READ_FRAME_DATA_OFFSET + DLC_ETAT_DGT )        /* { ACK, DATA_PLUS_CRC[0...DLC] }*/

#define FRAME_LENGTH_TEST_MASTER_READ    ( READ_FRAME_DATA_OFFSET + DLC_TEST_MASTER_READ )
#define FRAME_LENGTH_TEST_MASTER_WRITE   ( WRITE_FRAME_DATA_OFFSET + DLC_TEST_MASTER_WRITE )

#define FRAME_LENGTH_TEST_MASTER_READ_MAX    ( READ_FRAME_DATA_OFFSET + DLC_TEST_MASTER_READ_SOP2 )
#define FRAME_LENGTH_TEST_MASTER_WRITE_MAX   ( WRITE_FRAME_DATA_OFFSET + DLC_TEST_MASTER_WRITE_SOP2 )

#define FRAME_LENGTH_READ_MAX_S1                    20U
#define FRAME_LENGTH_READ_MAX_S2                    60U
#define FRAME_READ_LENGTH_MAX                       FRAME_LENGTH_READ_MAX_S2 /* used for memory reservation */

#define FRAME_LENGHT_HEADER                         4U                                                 /* { SYNK, DEV_ADDR, ID, DLC }*/

#define BYTE_TACTILE_RESP_ERROR_DGT_BYTE_IDX        7U
#define BYTE_ETATDGT_RESP_ERROR_DGT_BYTE_IDX        26U

#define RESP_ERROR_DGT_BYTE_MASK                    0x01U
#define DEFAULT_S1_SCH_TABLE_SIZE                   20U
#define DEFAULT_S2_SCH_TABLE_SIZE                   20U
#define SER_LINK_CONFIG_DISPLAY_UNPLUG_TIME_MS      100U        /*pooling delay for unplug time*/

/* Skip Display Errors */
#define SKIP_DISP_CABLE_ERR                         50U
#define SKIP_DISP_NET_INAC                          200U
#define SKIP_DISP_TIMEOUT_HDR                       100U
#define SKIP_DISP_VLOW                              200U

/* Testability Defines */
#define SERVICE_TYPE_LOOPBACK                       0x01U
#define SERVICE_TYPE_TRANS_TIMEOUT                  0x02U
#define MASTER_DELAY_FACTOR                         100U        /* 100 us */
#define LAST_IDENTIFIER_RECEIVED                    0xFFU       /* TESTED_FRAME identifier is last recieved identifier */
#define TESTABILITY_HEADER_LENGTH                   3U          /* { SERV_TYPE, ID, DLC } */

#define SERVICE_TYPE_POSITION                       0U
#define FRAME_IDENTIFIER_POS                        1U
#define TRANSMISION_DELAY_POSITION                  2U
#define LENGTH_WRITE_FRAME_IDENT_POSITION           2U
#define UNINITIALIZED_FRAME                         0xFFU

#define MSG_SCH_TIMER_RETRY_NO                      0x7U
#define SER_FAIL_THR_CNT                            50      /* Threshold value for failed serializer attempts */
#define SER_LINK_CONFIG_SERIALIZER_RW_ERROR         (-10)

/* 115200 scheduling table */
static __u8 s1_Cde_Dgt[FRAME_LENGHT_CDE_DGT]                    = { SYNC, SLAVE_MICRO };
static __u8 Diag_Req[FRAME_LENGHT_DIAG_REQ]                     = { SYNC, SLAVE_MICRO };
static __u8 Diag_Rep[FRAME_LENGHT_DIAG_REP]                     = { ACK_DISPLAY };
static __u8 Info_Tactile[FRAME_LENGHT_INFO_TACTILE]             = { ACK_DISPLAY };
static __u8 Etat_Dsgn[FRAME_LENGHT_ETAT_DSGN]                   = { ACK_DISPLAY };
static __u8 Evt_Default[FRAME_LENGHT_EVT_DEFAULT]               = { ACK_DISPLAY };
static __u8 Header_Message[FRAME_LENGHT_HEADER]                 = { SYNC, SLAVE_MICRO };
/* 115200 scheduling table */
static __u8 s1_defaultSchTable[DEFAULT_S1_SCH_TABLE_SIZE]       = {0}; /* The default schedule table */


/* 500000 scheduling table */
static __u8 s2_Cmde_Dgt[FRAME_LENGTH_CMDE_DGT]                  = { SYNC, SLAVE_MICRO };
static __u8 s2_Etat_Dgt[FRAME_LENGTH_ETAT_DGT]                  = { ACK_DISPLAY }; /* ETAT_DGT buffer */
static __u8 s2_Test_Master_Read[FRAME_LENGTH_TEST_MASTER_READ_MAX]  = { ACK_TEST_TOOL };
static __u8 s2_Test_Master_Write[FRAME_LENGTH_TEST_MASTER_WRITE_MAX]  = { SYNC, TEST_TOOL_MICRO };
static __u8 s2_defaultSchTable[DEFAULT_S2_SCH_TABLE_SIZE]       = {0};  /* The default schedule table */

static volatile __u32           gSlotIdxLastValue           = 0;        /* Previous slot number */
static volatile _Bool           gLastDiagActionStatus       = true;     /* Flag - the status of the last diagnostics message */
static volatile _Bool           gSpoSchTableAvailable       = false;    /* Flag that indicates the availability of a temporary schedule table */
static volatile _Bool           gSpoSchTableInUse           = false;    /* Flag that indicates if a temporary schedule table is in use */
static __u8*                    gSpoSchTable;                           /* Temporary schedule table */
static __u32                    gSpoSchTableSize;                       /* Temporary schedule table size */
static __u32                    gSpoSchTableRepeat;                     /* Temporary schedule table repetition count */
static _Bool                    gManagerIsActive;                       /* Flag that assures only one schedule manager is alive at a time */
static struct task_struct       *MsgSchThd =                NULL;       /* Structure for kthread */
static atomic_t                 gC_Absent_LVDS;                         /* Counter for Supervision of missing slave */
static unsigned int             gC_Absent_LVDS_MAX          = 0;        /* Counter for Supervision of missing slave max value */
static unsigned int             gC_Absent_LVDS_MIN          = 0;        /* Counter for Supervision of missing slave min value */
static int                      gInfoTactileMessagesToFail  = 0;        /* Number of lost IT messages after we declare the error */
static unsigned int             gInfoTactileMessagesToRec   = 0;        /* Number of received IT messages after we declare the error gone */
static int                      gCurrentInfoTactileMsgStats = 0;        /* minVal = -gInfoTactileMessagesToFail && maxVal = gInfoTactileMessagesToRec */
bool                            gReceivedInfoTactileBefore  = true;
INFO_TACTILE_STATE              gInfoTactileState           = INFO_TACTILE_OK;

static atomic_t                 gFirstConnectionMade;          /* Flag for determining if the first connection was established */
static atomic_t                 gMissingSlaveStatus;           /* Flag for missing slave */
static atomic_t                 gEnableMsgSupervision;         /* Flag for enabling message supervision */
static atomic_t                 gLvdsNetworkActivated;         /* Flag for setting the lvds networking state */
static atomic_t                 gLvdsNetworkLinked;            /* flag for determining if the lvds link is being set up between display and host */
atomic_t                        gLvdsNetworkLFLT;              /* Flag for determining if an electrical error is present */
int                             geMsgSchedulerState            = MSGSCH_INVALID;

extern volatile atomic_t        gSuppressTouchRealEvents;       /* If true, touch simulation mode is enabled and real touches won't be considered */
extern LVDS_MESSAGES            lvdsMessageTable;
extern volatile atomic_t        gPrintDispTimerState;
static SCH_ERRORS Errors = {0};


struct mutex ScheduleTableMutex;

atomic_t bIsCOMOFF;
atomic_t gDispTimeoutsCntRECV;
atomic_t gDispNetInactiveCnt;
atomic_t gDispVlowCnt;
unsigned int gDispCableErrCnt = 0;
atomic_t gSlotIndex;      /* Slot index - used for LVDS_MsgSch thread debug */

extern MANAGE_TOUCHSCREEN_COMMANDS manageTouchScreenCommands;
extern int lvds_lflt_stop_supervision(void);
extern LVDS_MESSAGES  lvdsMessageTable;
unsigned int          gSerializerFailedCnt = 0;        /* Counter of failed serializer attempts used as check for B1004-04 DTC */


/* Testability */

struct MH_TEST_SERVICE
{
unsigned char SERVICE_TYPE;
unsigned char IDENTIFIER;
unsigned short DELAY_US;
bool          IS_VALID_REQUEST;
bool          FRAME_INITIALIZED;
__u8          LAST_RCV_IDENT;
};

static struct MH_TEST_SERVICE test_service;

/* function prototypes */

static void CalculateMissingSlaveCounterMax(const __u8* pSchTable, __u32 uiMsgCount, bool onlyInfoTactile);
static void CalculateTTR_InfoTactile(const __u8* pSchTable, __u32 uiMsgCount);
static int  MH_HandleTestMasterRead(const char* pBuffer);
static int  MH_HandleTestMasterWrite(char* pBuffer);
int         LVDS_MsgScheduler_thread_test(void* arg);

/* macros below */

#define M_SET_CURRENT_SCH_TABLE(C_TABLE)  do { \
C_TABLE = (mx6_uart_get_drv_mode  == UART3_SOP2 ? ( s2_defaultSchTable) : ( s1_defaultSchTable));\
} while (0)

#define M_SET_CURRENT_SCH_TABLE_SIZE(C_SIZE)  do { \
C_SIZE = (mx6_uart_get_drv_mode  == UART3_SOP2 ? ( DEFAULT_S2_SCH_TABLE_SIZE) : ( DEFAULT_S1_SCH_TABLE_SIZE));\
} while (0)

#define M_CRC_ON_FRAME(FRAME_BUFFER,FRAME_LENGTH) do{\
for( i = 1; i < (FRAME_LENGTH); i++ )\
                          {\
                              *uiCRC += FRAME_BUFFER[i];\
                              *uiCRC = ( *uiCRC >= 0x100U ) ? ( *uiCRC - 0xFFU ) : *uiCRC;\
                          }\
}while(0)

/* code below */

/**
* @brief   Kernel init function called when the driver is loaded.
* @param   none
* @return  0
*/
int lvds_msgsch_init( void )
{
  int tsInitStatus = lvds_touchscreen_init();
  eRetValue thState;

  LVDS_TRACE(LOG_ID_MSGSCH_TS_INIT_STATE, LOG_DEBUG(LOG_ID_MSGSCH_TS_INIT_STATE),( makeLog16_12_4(LOG_ID_MSGSCH_TS_INIT_STATE_TEXT,tsInitStatus) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_TS_INIT_STATE_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

  mutex_init(&ScheduleTableMutex);

  thState = StartSchManager() ;
  if( RET_SUCCESS != thState )
  {
      LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD, LOG_ERROR(LOG_ID_MSGSCH_LVDS_THREAD),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_TEXT,thState) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
  }

  return 0;
}


/**
* @brief   Kernel deinit function called when the driver is unloaded.
* @param   none
* @return  none
*/
void lvds_msgsch_cleanup( void )
{
    StopMsgScheduler();

    lvds_touchscreen_cleanup();
}


/**
* @brief   Starts schedule manager thread.
* @param   none
* @return  eRetValue
*/
eRetValue StartSchManager(void)
{
    eRetValue eRes = RET_SUCCESS;  /* return value of the current function */
    struct sched_param LVDS_thread_prio_param = {.sched_priority = MAX_USER_RT_PRIO-1 };

    /* Acquire mutex. */
    mutex_lock(&ScheduleTableMutex);

    if( true == gManagerIsActive )
    {
        /* Only on schedule manager is allowed at a time. */
        eRes = RET_ALLREADY_STARTED;
    }

    /* Release mutex. */
    mutex_unlock(&ScheduleTableMutex);

    if( RET_SUCCESS == eRes )
    {
        /* Generate the default schedule table. */
        GenerateDefaultScheduleMessage();

        /* Create the schedule manager thread. */
        MsgSchThd = kthread_create(&LVDS_MsgScheduler_thread, NULL, "Lvds_Msg_Sch");

        if( NULL != MsgSchThd )
        {
            int threadSchState = 0;
            threadSchState = sched_setscheduler(MsgSchThd, SCHED_RR, &LVDS_thread_prio_param);
            LVDS_TRACE(LOG_ID_MSGSCH_THREAD_PRIO, LOG_DEBUG(LOG_ID_MSGSCH_THREAD_PRIO),( makeLog16_12_4(LOG_ID_MSGSCH_THREAD_PRIO_TEXT,threadSchState) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_THREAD_PRIO_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

            /* Start the schedule manager thread. */
            wake_up_process(MsgSchThd);

            eRes = RET_SUCCESS;
        }
        else
        {
            /* Could not create thread. */
            eRes = RET_FAIL;
        }
    }

    return eRes;
}


/**
* @brief      Calculates the medium time required in order to receive INFO_TACTILE.
* @param[in]  pSchTable   curent message scheduler
* @param[in]  uiMsgCount  number of messages in the schedule table
* @return     none
*/
static void CalculateTTR_InfoTactile(const __u8* pSchTable, __u32 uiMsgCount)
{
    unsigned int TTR_InfoTactile = 0; /* medium time to receive an info tactile msg */
    unsigned int i        = 0;     /* Local iterator. */
    int infoTactileMsg    = 0;     /* Number of info_tactile messages in scheduler. */

  for( i = 0; i < uiMsgCount; i++ )
  {
      switch( pSchTable[i] )
      {
      case ID_MSG_ETAT_DGT:
      case ID_MSG_INFO_TACTILE:
          infoTactileMsg++;
          break;
      case ID_MSG_EVT_DEFAULT:
      case ID_MSG_ETAT_DSGN:
          break;
      default:
          break;
      }
  }

    /* ttr_infoTactile = time to receive an entire SchTable
    divided by the number of the info tactile messages from the SchTable */
    if(infoTactileMsg > 0)
    {
        TTR_InfoTactile = (T_SLOT * uiMsgCount)/infoTactileMsg;
        gInfoTactileMessagesToFail =  -(T_INFO_TACTILE_TIMEOUT / TTR_InfoTactile);
        gInfoTactileMessagesToRec  =  T_INFO_TACTILE_RECOVERY / TTR_InfoTactile;
    }
}

/**  @fn void CalculateMissingSlaveCounterMax(__u8* pSchTable, __u32 uiMsgCount)
*
*   @brief Calculates the maximum value of the  of missing slave counter
*
*   @param[in]  pSchTable   Curent message scheduler.
*   @param[in]  uiMsgCount  Number of messages in the schedule table.
*   @param[in]  onlyInfoTactile True if we will count INFO_TACTILE in order to compute gC_Absent_LVDS_MAX
*
*   @return
*/
static void CalculateMissingSlaveCounterMax(const __u8* pSchTable, __u32 uiMsgCount, bool onlyInfoTactile)
{
    int i                 = 0;     /* Local iterator. */
    int iReadFrameCounter = 0;     /* Number of read frames in scheduler. */
    int iInfoTactileCounter = 0;   /* Number of info tactile frames in scheduler */

    for( i = 0; i < uiMsgCount; i++ )
    {
        switch( pSchTable[i] )
        {
        case ID_MSG_ETAT_DGT:       /* tactile SOP 2 */
        case ID_MSG_INFO_TACTILE: /* intended fallthrough because INFO_TACTILE are also read frames */
            iInfoTactileCounter++;
        case ID_MSG_EVT_DEFAULT:
        case ID_MSG_ETAT_DSGN:
            /* read frame */
            iReadFrameCounter++;
            break;
        default:
            break;
        }
    }

    /* gC_Absent_LVDS_MAX = Number of read frames * ( 2 seconds / necessary time to send a schedule table ) */

    if (uiMsgCount > 0)
    {
        if (onlyInfoTactile == true)
        {
            gC_Absent_LVDS_MAX = iInfoTactileCounter * ( T_SUPERVISION / (T_SLOT * uiMsgCount) );
        }
        else
        {
            gC_Absent_LVDS_MAX = iReadFrameCounter * ( T_SUPERVISION / (T_SLOT * uiMsgCount) );
        }
    }
}


/**
* @brief   Stops the message scheduler.
* @param   none
* @return  none
*/
void StopMsgScheduler(void)
{
  if( NULL != MsgSchThd )
  {
    kthread_stop(MsgSchThd);
  }

  MsgSchThd = NULL;
}


/**
* @brief      Message scheduler main thread.
* @param[in]  defaultSchTable   the default schedule message table
* @return     0
*/
int LVDS_MsgScheduler_thread( void* arg )
{
    eFRAME_TYPE frameType        = FRAME_INVALID;          /* Tells the frame type */
    _Bool       bCanContinue     = true;                   /* Used for if-else optimization */
    __s32       iTimerID         = 0;                      /* Main timer id, used for parsing time slots */
    __s32       iSlotIdx         = 0;                      /* Index of the current time slot in the schedule table */
    __u8        ucFrameID        = 0;                      /* Frame id of the current message */
    __u8*       pCurentSchTable  = NULL;                   /* Set the current schedule table */
    __u32       uiSchTableRepeat = 0;                      /* Initialize this counter with zero for an infinite loop of the schedule table */
    __u32       uiMsgCount       = 0;                      /* Number of messages in the schedule table */
    _Bool       bStayAlive       = true;                   /* Flag that keeps the main loop active. flag that keeps the schedule manager thread alive.  */
    __u32       iCrTimerCounter  = 0;

    /* Enable LVDS network. */
    atomic_set( &gLvdsNetworkActivated, true );           /* managed by LC  */
    atomic_set( &gLvdsNetworkLinked, false );              /* false by default. set true only when the connection is established */

    atomic_set( &gDispNetInactiveCnt, 0);                 /* used to keep count of how many NET_INACT we want to skip logging */
    atomic_set( &gSlotIndex, 0);                          /* used by an IOCTL to retrieve the current slot index for debug purposes */

    atomic_set( &gFirstConnectionMade, false);

    M_SET_CURRENT_SCH_TABLE(pCurentSchTable);
    M_SET_CURRENT_SCH_TABLE_SIZE(uiMsgCount);

    /* Calculate supervision missing slave counter max. */
    CalculateMissingSlaveCounterMax(pCurentSchTable, uiMsgCount, COUNT_TACTILE);
    CalculateTTR_InfoTactile(pCurentSchTable,uiMsgCount);

    /* force configuration of serial link */
    bCanContinue = false;

    iTimerID = Timer_create( TimerType_PeriodicTimer );
    while ((iCrTimerCounter < MSG_SCH_TIMER_RETRY_NO) && (iTimerID < 0 ))
    {
         /* Acquire valid timer id. */
         iTimerID = Timer_create( TimerType_PeriodicTimer );
         if(iTimerID < 0)
         {
             LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMERS, LOG_ERROR(LOG_ID_MSGSCH_LVDS_TIMERS),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMERS_FAIL_CREATE_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMERS_FAIL_CREATE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
             iCrTimerCounter++;

             if(iCrTimerCounter == MSG_SCH_TIMER_RETRY_NO )
             {
                 bStayAlive = false;
             }
         }
    }

    while( true == bStayAlive )
    {
        int iLinkStat = -1;  /* always check if ser/deser are configured */
        static int localNotifyTimeout = T_TWO_SECONDS;

        geMsgSchedulerState = MSGSCH_CHECK_CONNECTION;
        while(0 != iLinkStat)
        {
            iLinkStat = serial_link_config(); /* hidden  delay in case of failure */
            if(0 == iLinkStat )
            {
                bCanContinue = true;
                gDispCableErrCnt = 0;
                gSerializerFailedCnt = 0;

                if( false == MH_GetNetworkLinkStatus() ) /* if the network was not linked before this means we shall restart the scheduling table */
                {
                    atomic_set( &gLvdsNetworkLinked, true );
                    atomic_set( &gMissingSlaveStatus, false);
                    /* the difference between above is that gLvdsNetworkLinked does not depend on the missing slave status */

                    localNotifyTimeout = T_TWO_SECONDS;
                    IO_NotifyMissingSlave();

                    LVDS_TRACE(LOG_ID_MSGSCH_TIMER_RESTART, LOG_DEBUG(LOG_ID_MSGSCH_TIMER_RESTART),((unsigned int*)LOG_ID_MSGSCH_TIMER_RESTART_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_TIMER_RESTART_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    if( 0 != Timer_restart( (TimerHandle)iTimerID, T_SLOT ) )  /* connection with the serializer is reestablished so we make sure that we will start with the first slot */
                    {
                        bCanContinue = false;
                    }
                    else
                    {
                        /* reset slot */
                        gSlotIdxLastValue = 0;
                        iSlotIdx    = 0;
                    }
                }
                /* once the serial link is established we shall start the schedule table. Create & start timers */
                /* the code from condition below shall not execute together with the one condition above :if ( false == MH_GetNetworkLinkStatus()*/
                if(false == MH_GetNetworkFirstConStatus())
                {
                    atomic_set( &gFirstConnectionMade, true);
                    atomic_set( &gMissingSlaveStatus, false);
                    /* bCanContinue is true once the connection with the serializer is established for first conn */
                    /* restart is used because in case of an electrical error, the timer will already be started by the above code */
                    if( ( true == bCanContinue ) &&  (0 != Timer_restart( (TimerHandle)iTimerID, T_SLOT )) )  /* connection with the serializer is reestablished so we make sure that we will start with the first slot */
                    {
                        bCanContinue = false;
                    }

                    /* Main loop. */
                    bStayAlive = bCanContinue;
                }
            }
            else /* link is down */
            {
			 	atomic_set( &gLvdsNetworkLinked, false );

                if(SER_LINK_CONFIG_LVDS1_LFLT_PAD == iLinkStat )
                {
                    if( (gDispCableErrCnt % SKIP_DISP_CABLE_ERR) == 0 )
                    {
                        LVDS_TRACE(LOG_ID_LVDS_ELECTRICAL_ERROR, LOG_ERROR(LOG_ID_LVDS_ELECTRICAL_ERROR),((unsigned int*)LOG_ID_LVDS_ELECTRICAL_ERROR_TEXT),LOG_MAX(sizeof(LOG_ID_LVDS_ELECTRICAL_ERROR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    }

                    gDispCableErrCnt++;

                } 
                else if (SER_LINK_CONFIG_SERIALIZER_RW_ERROR == iLinkStat)
                {
                    if (gSerializerFailedCnt <= SER_FAIL_THR_CNT)
                    {
                        ++gSerializerFailedCnt;
                        LVDS_TRACE(LOG_ID_MSGSCH_SER_ERR, LOG_ERROR(LOG_ID_MSGSCH_SER_ERR),( makeLog16_12_4(LOG_ID_MSGSCH_SER_ERR_TEXT,gSerializerFailedCnt) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SER_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                    }
                }


                atomic_set(&gMissingSlaveStatus, true);

                if(--localNotifyTimeout <= 0)
                {
                    /* the notification comes after 2 seconds to applications. If the network comes back in this interval application will not be notified */
                    IO_NotifyMissingSlave();
                }

                bCanContinue = false;
            }
        }

        /* Wait for next time slot. */
        geMsgSchedulerState = MSGSCH_TIMER_WAIT;
        iSlotIdx = Timer_wait( (TimerHandle)iTimerID );
        geMsgSchedulerState = MSGSCH_CHECK_CONNECTION;
        atomic_set(&gSlotIndex, iSlotIdx);

        if( (-EPERM) == iSlotIdx )
        {
            LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMERS, LOG_ERROR(LOG_ID_MSGSCH_LVDS_TIMERS),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMERS_MAIN_NOT_RUN_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMERS_MAIN_NOT_RUN_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
        else if( (-EINVAL) == iSlotIdx )
        {
            LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMERS, LOG_ERROR(LOG_ID_MSGSCH_LVDS_TIMERS),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMERS_INVALID_PARAM_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMERS_INVALID_PARAM_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        /* Check if lvds network is deactivated */
        if( false == atomic_read( &gLvdsNetworkActivated ) )
        {
            if((atomic_read(&gDispNetInactiveCnt) % SKIP_DISP_NET_INAC) == 0)
            {
                LVDS_TRACE(LOG_ID_MSGSCH_NETINACTIVE, LOG_WARNING(LOG_ID_MSGSCH_NETINACTIVE),((unsigned int*)LOG_ID_MSGSCH_NETINACTIVE_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_NETINACTIVE_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            atomic_add( 1, &gDispNetInactiveCnt );

            bCanContinue = false;

            if (gSlotIdxLastValue)
            {
                Timer_restart( (TimerHandle)iTimerID, T_SLOT );
                /* reset slot */
                gSlotIdxLastValue = 0;
                iSlotIdx    = 0;
            }
        }

        /* Check if the slot index is a positive value */
        if( 0 > iSlotIdx )
        {
            LVDS_TRACE(LOG_ID_MSGSCH_INVALID_SLOT_NUMBER, LOG_WARNING(LOG_ID_MSGSCH_INVALID_SLOT_NUMBER),((unsigned int*)LOG_ID_MSGSCH_INVALID_SLOT_NUMBER_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_INVALID_SLOT_NUMBER_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            bCanContinue =  false;
        }

        /* Check if the last slot index is bigger than the current slot index. */
        /* This would mean that Timer_wait reached INT_MAX and has made a reset to 0 to it's internal counter. */


        if((( true == bCanContinue ) && ( gSlotIdxLastValue > iSlotIdx )) )
        {
            /* Print slot Statistic */

           LVDS_TRACE(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT, LOG_DEBUG(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT),( makeLog16_4_12(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT_STAT_TEXT,iSlotIdx,gSlotIdxLastValue,Errors.SlotCounterErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT_STAT_TEXT)), LOG_SIZEOF_ASCII(4) | LOG_SIZEOF_BIGENDIAN(4) );

           /* Sync the timer counter with the local counter */
           gSlotIdxLastValue = iSlotIdx;


        }


        /* Calculate the relative slot index and get the frame id. */
        if( true == bCanContinue )
        {

            /* Check for sync between the timer slot counter and the local slot counter*/
            if( iSlotIdx != gSlotIdxLastValue )
            {
                
                /* Increment error counter. */
                IncrementError(SlotCounterErrors);
                /* Slot statistic */
                LVDS_TRACE(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT, LOG_WARNING(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT),( makeLog16_4_12(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT_STAT_TEXT,iSlotIdx,gSlotIdxLastValue,Errors.SlotCounterErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_SLOT_STAT_TEXT)), LOG_SIZEOF_ASCII(4) | LOG_SIZEOF_BIGENDIAN(4) );

                /* Sync internal slot counter with the real slot number. */
                gSlotIdxLastValue = iSlotIdx;

                

            }

            /* iSlotIdx shall contain the relative slot number to the current schedule table. */
            iSlotIdx = iSlotIdx % uiMsgCount;

            /* ucFrameID will contain the current frame id. */
            ucFrameID = pCurentSchTable[iSlotIdx];
        }

        /* If vLow is detected, discard current frame. */
        if( RET_SUCCESS == PowerIsDegradated() )
        {
            if((atomic_read(& gDispVlowCnt) % SKIP_DISP_VLOW) == 0 )
            {
                LVDS_TRACE(LOG_ID_MSGSCH_VLOW, LOG_ERROR(LOG_ID_MSGSCH_VLOW),((unsigned int*)LOG_ID_MSGSCH_VLOW_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_VLOW_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
            atomic_add(1, & gDispVlowCnt);

            /* Increment error counter. */
            IncrementError(SlotVlowErrors);

            /* Discard current frame. */
            bCanContinue =  false;
        }

        /* Acquire frame type and do some checks */
        if( true == bCanContinue )
        {
            /* Get frame type. */
            GetFrameType(ucFrameID, &frameType);

            /* Check for invalid frame. */
            if( FRAME_INVALID == frameType )
            {
                LVDS_TRACE(LOG_ID_MSGSCH_UNKNOWN_FRAME, LOG_ERROR(LOG_ID_MSGSCH_UNKNOWN_FRAME),((unsigned int*)LOG_ID_MSGSCH_UNKNOWN_FRAME_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_UNKNOWN_FRAME_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

                /* Increment error counter. */
                IncrementError(UnknownFrameTypeError);

                /* Discard current frame. */
                bCanContinue = false;
            }

            /* Check for sleep frame. */
            if( ( true == bCanContinue ) && ( FRAME_SLEEP == frameType ) )
            {
                /* Discard current frame. */
                bCanContinue = false;
            }
        }

        /* Check if frame type is READ. */
        if( ( true == bCanContinue ) && ( RET_SUCCESS == ShouldReadFromDisplay(frameType) ) )
        {
            /* Set header frame information and send it to the display. */
            geMsgSchedulerState = MSGSCH_SEND_HEADER_FRAME;
            bCanContinue = ( SendHeaderFrame(frameType,iTimerID) == RET_SUCCESS ? true : false );

            /* Read the response from the display. */
            if( true == bCanContinue )
            {
                geMsgSchedulerState = MSGSCH_READ_FRAME_FROM_DISPLAY;
                /* this may change the frameType if it detects that we actually received a TMR frame */
                bCanContinue = ( ReadFrameFromDisplay(&frameType, iTimerID) == RET_SUCCESS ? true : false );
            }

            /* Send response from display to the correct client. */
            if( true == bCanContinue )
            {
                geMsgSchedulerState = MSGSCH_SEND_FRAME_FROM_DISPLAY;
                bCanContinue = ( SendFrameFromDisplay(frameType) == RET_SUCCESS ? true : false );
            }
        }

        /* Check if frame type is WRITE. */
        if( ( true == bCanContinue ) && ( RET_SUCCESS != ShouldReadFromDisplay(frameType) ) )
        {
            /* Refresh corresponding write frame. */
            geMsgSchedulerState = MSGSCH_SHOULD_READ_FROM_DISPLAY;
            bCanContinue = ( RefreshWriteFrameData( frameType ) == RET_SUCCESS ? true : false );

            /* Write the frame. */
            if( true == bCanContinue )
            {
                geMsgSchedulerState = MSGSCH_SEND_WRITE_FRAME;
                bCanContinue = ( SendWriteFrame(frameType, iTimerID) == RET_SUCCESS ? true : false );
            }
        }

        /* Check if this is the last message in the the schedule table CYCLE. */
        if( ( uiMsgCount - 1 ) == iSlotIdx )
        {
            /* Acquire mutex. */
            mutex_lock(&ScheduleTableMutex);

            /* Check if a temporary schedule table was in use. */
            if( true == gSpoSchTableInUse )
            {
                /* Decrease the number of the required cycles of the temporary schedule table. */
                uiSchTableRepeat--;

                /* Check if all the cycles of the temporary schedule table have finished. */
                if( 0 == uiSchTableRepeat )
                {
                    /* Restore the default schedule table. */
                    M_SET_CURRENT_SCH_TABLE(pCurentSchTable);

                    /* Restore the default schedule table size. */
                    M_SET_CURRENT_SCH_TABLE_SIZE(uiMsgCount);

                    /* Set the required temporary schedule table flags to  false. */
                    gSpoSchTableInUse = false;

                    /* Reset the time-slot timer for slot syncronisation inside the current schedule table*/
                    geMsgSchedulerState = MSGSCH_TIMER_RESTART;
                    if( 0 != Timer_restart( (TimerHandle)iTimerID, T_SLOT ) )
                    {
                        LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMERS, LOG_ERROR(LOG_ID_MSGSCH_LVDS_TIMERS),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMERS_NOT_RESTARTED_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMERS_NOT_RESTARTED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                        /* Exit while if the timer could not be restarted. */
                        bStayAlive = false;
                    }

                    /* Calculate supervision missing slave counter max*/
                    CalculateMissingSlaveCounterMax(pCurentSchTable, uiMsgCount, COUNT_TACTILE);
                    CalculateTTR_InfoTactile(pCurentSchTable,uiMsgCount);
                }
            }
            else /* The default schedule table was in use */
            {
                /* Check if a temporary schedule table is waiting it's turn */
                if( true == gSpoSchTableAvailable )
                {
                    /* Set the required temporary schedule table flags. */
                    gSpoSchTableAvailable =  false;
                    gSpoSchTableInUse = true;

                    /* Set the temporary schedule table. */
                    pCurentSchTable = gSpoSchTable;

                    /* Set the temporary schedule table size. */
                    uiMsgCount  = gSpoSchTableSize;

                    /* Set the temporary schedule table number of cycles. */
                    uiSchTableRepeat = gSpoSchTableRepeat;

                    /* Reset the time-slot timer for slot syncronisation inside the current schedule table*/
                    geMsgSchedulerState = MSGSCH_TIMER_RESTART;
                    if( 0 != Timer_restart( (TimerHandle)iTimerID, T_SLOT ) )
                    {
                        LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMERS, LOG_ERROR(LOG_ID_MSGSCH_LVDS_TIMERS),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMERS_NOT_RESTARTED_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMERS_NOT_RESTARTED_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                        /* Exit while if the timer could not be restarted. */
                        bStayAlive = false;
                    }

                    /* Calculate supervision missing slave counter max*/
                    CalculateMissingSlaveCounterMax(pCurentSchTable, uiMsgCount, COUNT_TACTILE);
                    CalculateTTR_InfoTactile(pCurentSchTable,uiMsgCount);
                }
            }

            /* Release mutex.*/
            mutex_unlock(&ScheduleTableMutex);
        }

        /* Increment local slot counter. */
        gSlotIdxLastValue++;

        if (atomic_read(&gPrintDispTimerState) == TIMER_EXECUTE_ONCE)
        {
            LVDS_TRACE(LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP),((unsigned int*)LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP_EXP_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_TIMER_DISABLE_DISP_EXP_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            lvds_lflt_stop_supervision();
            atomic_set(&gPrintDispTimerState, TIMER_STOP_EXECUTION);
        }

        if( true == bStayAlive )
        {
            bStayAlive = !kthread_should_stop();
        }
    }
    geMsgSchedulerState = MSGSCH_TIMER_STOP;
    Timer_stop( iTimerID );

    /* Acquire mutex */
    mutex_lock(&ScheduleTableMutex);

    /* Reset the flag that assures that only one schedule manager is alive at a time. */
    gManagerIsActive =  false;

    /* Release mutex */
    mutex_unlock(&ScheduleTableMutex);

    return 0;
}


/**
* @brief      Gets the type of the current frame.
*             Returns true if the message is a read frame, and false otherwise.
* @param[in]  frameType   indicates the type of the current frame
* @return     eRetValue
*/
eRetValue ShouldReadFromDisplay( eFRAME_TYPE frameType )
{
  eRetValue eRes = RET_FAIL; /* return value of the current function */

  switch(frameType)
  {
    /* 500000 */
    case FRAME_TEST_MASTER_READ:
    case FRAME_ETAT_DGT:
    /* 115200 */
    case FRAME_INFO_TACTILE:  /* time slot for INFO_TACTILE: read frame */
    case FRAME_EVT_DEFAULT:   /* time slot for EVT_DEFAULT: read frame */
    case FRAME_ETAT_DSGN:     /* time slot for ETAT_DSGN: read frame */
    case FRAME_DIAG_REP:      /* time slot for DIAG_REP: read frame */
                              eRes = RET_SUCCESS;
                              break;
    /* 500000 */
    case FRAME_TEST_MASTER_WRITE:
    case FRAME_CMDE_DGT:
    /* 115200 */
    case FRAME_CDE_DGT:       /* time slot for CDE_DGT: write frame */
    case FRAME_DIAG_REQ:      /* time slot for DIAG_REQ: write frame */
                              eRes = RET_FAIL;
                              break;
    default:                  /* THIS SHOULD NEVER HAPPEN */
                              IncrementError(critical);
                              eRes = RET_FAIL;
                              break;
  }

  return eRes;
}


/**
* @brief      Sends a header frame byte by byte.
*             Returns true for success and  false in case of failure.
* @param[in]  frameType  frame type
* @param[in]  iTimerID   main timer id, used for parsing time slots
* @return     eRetValue
*/
eRetValue SendHeaderFrame( eFRAME_TYPE frameType, __s32 iTimerID )
{
  eRetValue eRes           = RET_SUCCESS; /* Return value of the curent function. */
  __s32     iRemainingTime = 0;        /* Remaining time in original slot. */

  /* Set header information according to frame type */
  switch(frameType)
  {

    case FRAME_ETAT_DGT:      /* request header fot INFO_TACTILE on SOP2 */
                              Header_Message[ID_BYTE_IDX] = ID_MSG_ETAT_DGT;
                              Header_Message[DLC_BYTE_IDX] = DLC_ETAT_DGT;
                              break;

    case FRAME_INFO_TACTILE:   /* time slot for INFO_TACTILE */
                              Header_Message[ID_BYTE_IDX] = ID_MSG_INFO_TACTILE;
                              Header_Message[DLC_BYTE_IDX] = DLC_INFO_TACTILE;
                              break;
    case FRAME_EVT_DEFAULT:    /* time slot for EVT_DEFAULT */
                              Header_Message[ID_BYTE_IDX] = ID_MSG_EVT_DEFAULT;
                              Header_Message[DLC_BYTE_IDX] = DLC_EVT_DEFAULT;
                              break;
    case FRAME_ETAT_DSGN:      /* time slot for ETAT_DSGN */
                              Header_Message[ID_BYTE_IDX] = ID_MSG_ETAT_DSGN;
                              Header_Message[DLC_BYTE_IDX] = DLC_ETAT_DSGN;
                              break;
    case FRAME_DIAG_REP:      /* time slot for DIAG_REQ */
                              Header_Message[ID_BYTE_IDX] = ID_MSG_DIAG_REP;
                              Header_Message[DLC_BYTE_IDX] = DLC_DIAG_REP;
                              break;
    default:                  /* THIS SHOULD NEVER HAPPEN */
                              IncrementError(Errors.critical);
                              eRes = RET_FAIL;
                              break;
  }

  if( RET_SUCCESS == eRes )
  {
    /* Check slot number and remaining time. */
    int errCheckSlotAndGetRemainingTime = CheckSlotAndGetRemainingTime( iTimerID, &iRemainingTime, ( T_MIN_SLOT_TIME + FRAME_LENGHT_HEADER * T_BYTE_MIN_TIME ) );
    if( RET_SUCCESS != errCheckSlotAndGetRemainingTime)
    {
      LVDS_TRACE(LOG_ID_MSGSCH_SENDHEADERFRAME, LOG_ERROR(LOG_ID_MSGSCH_SENDHEADERFRAME),( makeLog16_12_4(LOG_ID_MSGSCH_SENDHEADERFRAME_TEXT,errCheckSlotAndGetRemainingTime) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDHEADERFRAME_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
      eRes = RET_FAIL;
    }
    else
    {
      /* Clean UART buffer for receiving the READ frame */
      CleanGarbageInUartBuffer();

      /* Send the message via uart. */
            if( FRAME_LENGHT_HEADER != mx6_uart4_send( Header_Message, FRAME_LENGHT_HEADER, ( FRAME_LENGHT_HEADER * T_BYTE_MAX_TIME ) ) )
      {
        LVDS_TRACE(LOG_ID_MSGSCH_SEND_TMOUT, LOG_WARNING(LOG_ID_MSGSCH_SEND_TMOUT),((unsigned int*)LOG_ID_MSGSCH_SEND_TMOUT_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_SEND_TMOUT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        IncrementError(UartSendErrors);
        eRes = RET_FAIL;
      }
      else /* send ok */
      {
        LVDS_TRACE(LOG_ID_SEND_HEADER_FRAME, LOG_DEBUG_OF(LOG_ID_SEND_HEADER_FRAME),((unsigned int*)Header_Message),LOG_MAX(FRAME_LENGHT_HEADER) ,LOG_SIZEOF_BIGENDIAN(FRAME_LENGHT_HEADER));
      }
    }
  }

  if( RET_SUCCESS != eRes )
  {
      IncrementError(HeaderFrameErr);
  }

  return eRes;
}


/**
* @brief      Reads a frame from display byte by byte.
*             Returns true for success and  false in case of failure.
* @param[in]  frameType   frame type
* @param[in]  iTimerID    timer ID for the timer that is used to check the time left in the rquired slot
* @return     eRetValue
*/
eRetValue ReadFrameFromDisplay( eFRAME_TYPE* frameType, __s32 iTimerID )
{
  __u32 uiMuxOn         = 0;            /* supervisor status */
  eRetValue eRes        = RET_SUCCESS;  /* Return value of the curent function. */
  _Bool exitWhile       =  false;       /* Flag used for exiting while loop. Exit on completion or on timeout. */
  _Bool bAckByteFound   =  false;       /* Flag that is set to true when ACK byte is found. */
  __s32 iResult         = 0;            /* Return value of various functions. */
  __s32 iRemainingTime  = 0;            /* Remaining time in original slot. */
  __u32 uiIterator      = 0;            /* Index used to iterate bytes from the read frame. */
  __s32 error_flags     = 0;            /* Error flag for mx6_uart3_receive function */
  __u8* pBuffer         = NULL;         /* Pointer to the desired Frame Array. */
  __u32 uiTotalFrameBufferSize    = 0;                  /* The size of the desired Frame Array. */
  __u8  cUartBuffer[FRAME_READ_LENGTH_MAX] = {0};       /* Buffer used to read data chunks from uart. */
  __u32 uiBufferSize = FRAME_LENGTH_TEST_MASTER_READ;   /* check if test master read frame */
  __u8  uLastIdentfierTemp = ID_MSG_ETAT_DGT;

  switch(*frameType)
  {
    /* 500000 */
    case FRAME_ETAT_DGT:      pBuffer = s2_Etat_Dgt;
                              uiTotalFrameBufferSize = FRAME_LENGTH_ETAT_DGT;
                              uLastIdentfierTemp = ID_MSG_ETAT_DGT;
                              break;

    /* 115200 */

    case FRAME_DIAG_REP:
                              pBuffer = Diag_Rep;
                              uiTotalFrameBufferSize = FRAME_LENGHT_DIAG_REP;
                              break;
    case FRAME_INFO_TACTILE:
                              pBuffer = Info_Tactile;
                              uiTotalFrameBufferSize = FRAME_LENGHT_INFO_TACTILE;
                              uLastIdentfierTemp = ID_MSG_INFO_TACTILE;
                              break;

    case FRAME_ETAT_DSGN:
                              pBuffer = Etat_Dsgn;
                              uiTotalFrameBufferSize = FRAME_LENGHT_ETAT_DSGN;
                              uLastIdentfierTemp = ID_MSG_ETAT_DSGN;
                              break;
    case FRAME_EVT_DEFAULT:
                              pBuffer = Evt_Default;
                              uiTotalFrameBufferSize = FRAME_LENGHT_EVT_DEFAULT;
                              uLastIdentfierTemp = ID_MSG_EVT_DEFAULT;
                              break;
    default:                  /* THIS SHOULD NEVER HAPPEN */
                              IncrementError(critical);
                              eRes = RET_FAIL;
                              exitWhile = true;
                              break;
  }

  uiBufferSize = (FRAME_LENGTH_TEST_MASTER_READ > uiTotalFrameBufferSize) ? (uiTotalFrameBufferSize) : (FRAME_LENGTH_TEST_MASTER_READ);

  /* Read chunks of data ( lentgh = header info + DLC ) */
  /* Search for ACK byte in chunk */
  /* The ACK byte marks the beginning of the read frame. */
  /* Store data in local buffer and read another chunk if necessary (only happens if garbage exists) */

  while(  false == exitWhile )
  {
    /* Check slot number and remaining time. */
    int errCheckSlotAndGetRemainingTime = CheckSlotAndGetRemainingTime( iTimerID, &iRemainingTime, ( T_MIN_SLOT_TIME + uiBufferSize * T_BYTE_MIN_TIME ) );
    if( RET_SUCCESS != errCheckSlotAndGetRemainingTime )
    {
      LVDS_TRACE(LOG_ID_MSGSCH_SENDREADFRAME, LOG_ERROR(LOG_ID_MSGSCH_SENDREADFRAME),( makeLog16_12_4(LOG_ID_MSGSCH_SENDREADFRAME_TEXT,errCheckSlotAndGetRemainingTime) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDREADFRAME_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

      eRes = RET_FAIL;
      exitWhile = true;
    }
    else
    {
      /* Read chunk. */
      int iTranslateErr ;
      geMsgSchedulerState = MSGSCH_READ_FRAME_FROM_DISPLAY_RECV_UART;
      iResult = mx6_uart4_receive(cUartBuffer, uiBufferSize, ( iRemainingTime - T_MILISECCOND ), &error_flags);
      geMsgSchedulerState = MSGSCH_READ_FRAME_FROM_DISPLAY_RECV_UART_SUCCESS;
      iTranslateErr = UartReadWasSuccessfull(iResult, error_flags, uiBufferSize);
      /* Check mx6_uart4_receive response for errors. */
      if( RET_SUCCESS !=  iTranslateErr)
      {
          if ( ((atomic_read(&gDispTimeoutsCntRECV) % SKIP_DISP_TIMEOUT_HDR) == 0) && (atomic_read(&bIsCOMOFF) == true) )
          {
              LVDS_TRACE(LOG_ID_MSGSCH_COM_OFF_STATE, LOG_DEBUG(LOG_ID_MSGSCH_COM_OFF_STATE),( makeLog16_12_4(LOG_ID_MSGSCH_COM_OFF_STATE_TEXT, (atomic_read(&gDispTimeoutsCntRECV)) )),LOG_MAX(sizeof(LOG_ID_MSGSCH_COM_OFF_STATE_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
              atomic_add(1, &gDispTimeoutsCntRECV);
          }
          else if ((atomic_read(&bIsCOMOFF) == false))
          {
              LVDS_TRACE(LOG_ID_MSGSCH_RECV_ERROR, LOG_ERROR(LOG_ID_MSGSCH_RECV_ERROR),( makeLog16_8_8(LOG_ID_MSGSCH_RECV_ERROR_TEXT,*frameType,iTranslateErr) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_RECV_ERROR_TEXT)), (unsigned int)(LOG_SIZEOF_ASCII(8) | LOG_SIZEOF_BIGENDIAN(8)) );
          }
          else
          {
              atomic_add(1, &gDispTimeoutsCntRECV);
          }

        eRes = RET_FAIL;
        exitWhile = true;
      }
      else
      {
        /* Check for ACK byte. */
        if(  false == bAckByteFound )
        {

          for( uiIterator = 0; uiIterator < uiBufferSize; uiIterator++ )
          {
           /* check if is a TEST_MASTER_READ */
            if ( ACK_TEST_TOOL == cUartBuffer[uiIterator])
            {
              uiTotalFrameBufferSize =  FRAME_LENGTH_TEST_MASTER_READ;
              pBuffer = s2_Test_Master_Read;
              *frameType = FRAME_TEST_MASTER_READ;

              /* Store the remaining bytes in the local buffer. */
              memcpy(pBuffer, ( cUartBuffer + uiIterator ), ( uiBufferSize - uiIterator ) );

              /* Increment the pointer so that the next chunk( if any ) will fit at the memory location pointed by this pointer. */
              pBuffer += uiBufferSize - uiIterator;

              /* Store the number of bytes needed to be read from uart. */
              uiBufferSize = uiIterator + ( uiTotalFrameBufferSize - uiBufferSize) ; /* get the remaining bytes of the frame; except for ETAT_DSGN, no additional bytes needed*/

              bAckByteFound = true;
              break;
            }
            if( ( ACK_DISPLAY == cUartBuffer[uiIterator] ) )
            {
              /* Store the remaining bytes in the local buffer. */
              memcpy(pBuffer, ( cUartBuffer + uiIterator ), ( uiBufferSize - uiIterator ) );

              /* Increment the pointer so that the next chunk( if any ) will fit at the memory location pointed by this pointer. */
              pBuffer += uiBufferSize - uiIterator;

              /* Store the number of bytes needed to be read from uart. */
              uiBufferSize = uiIterator + ( uiTotalFrameBufferSize - uiBufferSize) ; /* get the remaining bytes of the frame */

              bAckByteFound = true;
              break;
            }

          }
        }
        else
        {
          /* Store leftover bytes in local buffer (at the corect position). */
          memcpy(pBuffer, cUartBuffer, uiBufferSize );
          pBuffer = (pBuffer-(uiTotalFrameBufferSize-uiBufferSize)); /* position pointer at the beginning of memory zone */
          uiBufferSize = 0;
        }

        if ( 0 == uiBufferSize )
        {
          /* Print the first 16 bytes from frame */
          LVDS_TRACE(LOG_ID_RECV_READ_FRAME, LOG_DEBUG_OF(LOG_ID_RECV_READ_FRAME),(unsigned int*)pBuffer,LOG_MAX(uiTotalFrameBufferSize),LOG_SIZEOF_BIGENDIAN(uiTotalFrameBufferSize));

          if(*frameType == FRAME_ETAT_DGT )
          {
              /* Print the second 16 bytes chunk from frame */
              LVDS_TRACE(LOG_ID_RECV_READ_SECOND_PART_FRAME, LOG_DEBUG_OF(LOG_ID_RECV_READ_FRAME), (unsigned int*)(pBuffer + MAX_LT_SIZE), LOG_MAX(uiTotalFrameBufferSize),LOG_SIZEOF_BIGENDIAN(uiTotalFrameBufferSize));
          }
          exitWhile = true;
        }
      }
    }
  }


  if( ( (*frameType == FRAME_INFO_TACTILE) || (*frameType == FRAME_ETAT_DGT )  ) && ( RET_SUCCESS == eRes ))
  {
      HandleInfoTactileErrorState(true);
  }
  else if( ( (*frameType == FRAME_INFO_TACTILE) || (*frameType == FRAME_ETAT_DGT ) ) && ( RET_FAIL == eRes ) && (atomic_read(&bIsCOMOFF) == false) )
  {
      HandleInfoTactileErrorState(false);
  }

  /* Check CRC. */
  if( RET_SUCCESS == eRes  )
  {
     if ( RET_FAIL == CheckCRC(*frameType) )
     {
         int i;
         int leftOverBytes = 0;
         LVDS_TRACE(LOG_ID_MSGSCH_FRAME_TYPE, LOG_ERROR(LOG_ID_MSGSCH_FRAME_TYPE),( makeLog16_12_4(LOG_ID_MSGSCH_FRAME_TYPE_TEXT,*frameType) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_FRAME_TYPE_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

         for( i = 0; i < uiTotalFrameBufferSize; i++ )
         {
                                          /* checks to see if we have 16 bytes to print */
             if((i % MAX_LT_SIZE == 0) && ((uiTotalFrameBufferSize - i) >= MAX_LT_SIZE))
             {
                 LVDS_TRACE(LOG_ID_MSGSCH_CRC_CHECK_ERROR, LOG_ERROR(LOG_ID_MSGSCH_CRC_CHECK_ERROR),((unsigned int*)&pBuffer[i]),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
             }
         }

         leftOverBytes = uiTotalFrameBufferSize % MAX_LT_SIZE;
         if(leftOverBytes > 0)
         {
             LVDS_TRACE(LOG_ID_MSGSCH_CRC_CHECK_ERROR, LOG_ERROR(LOG_ID_MSGSCH_CRC_CHECK_ERROR),((unsigned int*)&pBuffer[uiTotalFrameBufferSize-leftOverBytes]),leftOverBytes, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(leftOverBytes) );
         }

         IncrementError(CRCCheckErrors);
         eRes = RET_FAIL;
     }
     else
     {
        test_service.LAST_RCV_IDENT = uLastIdentfierTemp;
     }
  }

  /* If reading failed, set flag for future diag req or rep */
  if( ( RET_FAIL == eRes ) && ( FRAME_DIAG_REP == *frameType ) && ( true == bAckByteFound ) )
  {
    gLastDiagActionStatus =  false;
    IncrementError(ReadFrameErr);
  }

  uiMuxOn = lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] & CDE_DIAG_MUX_MASK;

  if((uiMuxOn) && (atomic_read( &gEnableMsgSupervision ) == true) && (atomic_read(&bIsCOMOFF) == false) && ((*frameType == FRAME_INFO_TACTILE) || (*frameType == FRAME_ETAT_DGT )))
  {
      if( RET_FAIL == eRes )
      {
          IncrementError(ReadFrameErr);

          if(  false == bAckByteFound )
          {
              if( gC_Absent_LVDS_MAX >= atomic_read( &gC_Absent_LVDS ) )
              {
                  atomic_add( 1, &gC_Absent_LVDS );
                  if((gC_Absent_LVDS_MIN + 1 ) == atomic_read( &gC_Absent_LVDS ))
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_LVDS_C_ABSENT, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_C_ABSENT),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT, atomic_read( &gC_Absent_LVDS )) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                  }
                  else
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_LVDS_C_ABSENT, LOG_DEBUG_OF(LOG_ID_MSGSCH_LVDS_C_ABSENT),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT, atomic_read( &gC_Absent_LVDS )) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                  }

                  if( gC_Absent_LVDS_MAX <= atomic_read( &gC_Absent_LVDS ) )
                  {
                      atomic_set(&gMissingSlaveStatus , true);
                      IO_NotifyMissingSlave();
                  }
              }
          }
      }

      else if (RET_SUCCESS == eRes )
      {
          if( (atomic_read( &gEnableMsgSupervision ) == true) && (atomic_read(&bIsCOMOFF) == false) && ((*frameType == FRAME_INFO_TACTILE) || (*frameType == FRAME_ETAT_DGT )) )
          {
              if( gC_Absent_LVDS_MIN < atomic_read( &gC_Absent_LVDS ) )
              {
                  atomic_sub( 1, &gC_Absent_LVDS );

                  if( gC_Absent_LVDS_MIN >= atomic_read( &gC_Absent_LVDS ) )
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_LVDS_C_ABSENT, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_C_ABSENT),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT, atomic_read( &gC_Absent_LVDS )) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                      atomic_set(&gMissingSlaveStatus ,  false);
                      IO_NotifyMissingSlave();
                  }
                  else
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_LVDS_C_ABSENT, LOG_DEBUG_OF(LOG_ID_MSGSCH_LVDS_C_ABSENT),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT, atomic_read( &gC_Absent_LVDS )) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_C_ABSENT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                  }
              }
          }
      }
  }

  return eRes;
}


/**
* @brief      Put required information in a write frame.
*             Returns true for success and false in case of failure.
* @param[in]  frameType   frame type
* @return     eRetValue
*/
eRetValue RefreshWriteFrameData( eFRAME_TYPE frameType )
{
  eRetValue eRes      = RET_SUCCESS; /* Return value of the current function. */
  __s32     iRes      = 0;        /* Return value of various functions. */
  __u32     uiCRC     = 0;        /* Checksum  of the write frame. */
  __u8*     pBuffer   = NULL;

  switch(frameType)
  {

   /* 115200 */
   case FRAME_CMDE_DGT:
                            s2_Cmde_Dgt[ID_BYTE_IDX] = ID_MSG_CMDE_DGT;
                            s2_Cmde_Dgt[DLC_BYTE_IDX] = DLC_CMDE_DGT;
                            pBuffer = s2_Cmde_Dgt;
                            iRes = IO_GetCmdeDgt( pBuffer + WRITE_FRAME_DATA_OFFSET );
                            break;

    /* 500000 */

    case FRAME_CDE_DGT:
                            s1_Cde_Dgt[ID_BYTE_IDX] = ID_MSG_CDE_DGT;
                            s1_Cde_Dgt[DLC_BYTE_IDX] = DLC_CDE_DGT;
                            pBuffer = s1_Cde_Dgt;
                            iRes = IO_GetCdeDgt( pBuffer + WRITE_FRAME_DATA_OFFSET );
                            break;
    case FRAME_DIAG_REQ:
                            Diag_Req[ID_BYTE_IDX] = ID_MSG_DIAG_REQ;
                            Diag_Req[DLC_BYTE_IDX] = DLC_DIAG_REQ;
                            pBuffer = Diag_Req;
                            iRes = SMH_SendNextDiagnosisMessage( pBuffer + WRITE_FRAME_DATA_OFFSET );
                            break;
    case FRAME_TEST_MASTER_WRITE:
                            s2_Test_Master_Write[ID_BYTE_IDX]   =  ID_TEST_MASTER_WRITE;
                            s2_Test_Master_Write[DLC_BYTE_IDX]  =  DLC_TEST_MASTER_WRITE;
                            pBuffer = s2_Test_Master_Write;
                            iRes = MH_HandleTestMasterWrite(pBuffer + WRITE_FRAME_DATA_OFFSET);
                            break;

    default:                /* THIS SHOULD NEVER HAPPEN */
                            IncrementError(critical);
                            iRes = -1;
                            break;
  }

  if( 0 > iRes  )
  {

    LVDS_TRACE(LOG_ID_MSGSCH_WRITE_REFRESH_FAIL, LOG_ERROR(LOG_ID_MSGSCH_WRITE_REFRESH_FAIL),( makeLog16_12_4(LOG_ID_MSGSCH_WRITE_REFRESH_FAIL_TEXT,iRes) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_WRITE_REFRESH_FAIL_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    eRes = RET_FAIL;
  }
  else
  {
    CalculateCRC(frameType, &uiCRC);

    switch(frameType)
    {
      case FRAME_CDE_DGT:       s1_Cde_Dgt[ FRAME_LENGHT_CDE_DGT - 1 ] = uiCRC;
                                break;
      case FRAME_CMDE_DGT:      s2_Cmde_Dgt[FRAME_LENGTH_CMDE_DGT -1] = uiCRC;
                                break;
      case FRAME_DIAG_REQ:      Diag_Req[ FRAME_LENGHT_DIAG_REQ - 1 ] = uiCRC;
                                break;
      case FRAME_TEST_MASTER_WRITE:
                                s2_Test_Master_Write[FRAME_LENGTH_TEST_MASTER_WRITE-1] = uiCRC;
                                break;
      default: /* Error case was treated above. */
                                break;
    }
  }

  return eRes;
}


/**
* @brief      Sends a write frame to the display.
*             Returns true for success and  false in case of failure.
* @param[in]  frameType  frame type.
* @param[in]  iTimerID   timer ID for the timer that is used to check the time left in the required slot
* @return     eRetValue
*/
eRetValue SendWriteFrame( eFRAME_TYPE frameType, __s32 iTimerID )
{
  eRetValue eRes            = RET_SUCCESS; /* Return value of the current function. */
  __s32     iRemainingTime  = 0;        /* Remaining time in original slot. */
  __u32     uiFullFrameSize = 0;        /* Used write frame full size. */
  __u8*     pBuffer         = NULL;

  switch(frameType)
  {
    case FRAME_CDE_DGT:
                            pBuffer = s1_Cde_Dgt;
                            uiFullFrameSize = FRAME_LENGHT_CDE_DGT;
                            break;

    case FRAME_CMDE_DGT:

                            pBuffer = s2_Cmde_Dgt;
                            uiFullFrameSize = FRAME_LENGTH_CMDE_DGT;
                            break;

    case FRAME_DIAG_REQ:
                            pBuffer = Diag_Req;
                            uiFullFrameSize = FRAME_LENGHT_DIAG_REQ;
                            break;

    case FRAME_TEST_MASTER_WRITE:
                            pBuffer = s2_Test_Master_Write;
                            uiFullFrameSize = FRAME_LENGTH_TEST_MASTER_WRITE;
                            break;
    default:                /* THIS SHOULD NEVER HAPPEN */
                            IncrementError(critical);
                            eRes = RET_FAIL;
                            break;
  }


if( RET_SUCCESS == eRes )
{
      if((frameType == FRAME_TEST_MASTER_WRITE) && (test_service.SERVICE_TYPE == SERVICE_TYPE_TRANS_TIMEOUT) &&  (test_service.IS_VALID_REQUEST == true))
      {
          int tRes = -EINVAL;
          tRes = Timer_getRemaining( iTimerID, &iRemainingTime );
          if ( tRes != -EINVAL )
          {
              __s32 elapsedTimeFromSlot = T_SLOT - iRemainingTime - T_MILISECCOND ;
              __s32 timeLeftAfterDelay = iRemainingTime - test_service.DELAY_US - T_MILISECCOND;
              __s32 timeToSleep = 0;
              __u32 bytesToSend = 0;


              if(timeLeftAfterDelay < T_BYTE_MIN_TIME)
              {
                  LVDS_TRACE(LOG_ID_MSGSCH_SENDWRITEFRAME, LOG_ERROR(LOG_ID_MSGSCH_SENDWRITEFRAME),( makeLog16_12_4(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_2,timeLeftAfterDelay) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_2)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                  eRes = RET_FAIL;
              }
              else
              {
                  timeToSleep = test_service.DELAY_US - elapsedTimeFromSlot;
                  if(timeToSleep > 0)
                  {
                    udelay(timeToSleep);
                  }
                  bytesToSend = timeLeftAfterDelay / T_BYTE_MIN_TIME;
                  bytesToSend = (bytesToSend > uiFullFrameSize) ? uiFullFrameSize : bytesToSend;

                  if( bytesToSend != mx6_uart4_send(pBuffer, bytesToSend, bytesToSend * T_BYTE_MIN_TIME ) )
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_UART_WRITETIMEOUT, LOG_ERROR(LOG_ID_MSGSCH_UART_WRITETIMEOUT),((unsigned int*)LOG_ID_MSGSCH_UART_WRITETIMEOUT_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_UART_WRITETIMEOUT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                      IncrementError(UartSendErrors);
                      eRes = RET_FAIL;
                  }
              }
          }
          else
          {
              LVDS_TRACE(LOG_ID_MSGSCH_SENDWRITEFRAME, LOG_ERROR(LOG_ID_MSGSCH_SENDWRITEFRAME),( makeLog16_12_4(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB,tRes) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
              eRes = RET_FAIL;
          }
      }
      else
      {
          /* Check slot number and remaining time. */
          int errCheckSlotAndGetRemainingTime = CheckSlotAndGetRemainingTime( iTimerID, &iRemainingTime, ( T_MIN_SLOT_TIME + uiFullFrameSize * T_BYTE_MIN_TIME ) );
          if( RET_SUCCESS !=  errCheckSlotAndGetRemainingTime)
          {
              LVDS_TRACE(LOG_ID_MSGSCH_SENDWRITEFRAME, LOG_ERROR(LOG_ID_MSGSCH_SENDWRITEFRAME),( makeLog16_12_4(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT,errCheckSlotAndGetRemainingTime) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
              eRes = RET_FAIL;
          }

          /* Send buffer. */
          if( RET_SUCCESS == eRes )
          {
            /* mx6_uart4_send returns the total number of successfully sent bytes. */
            if( uiFullFrameSize != mx6_uart4_send(pBuffer, uiFullFrameSize, uiFullFrameSize * T_BYTE_MAX_TIME ) )
              {
                  LVDS_TRACE(LOG_ID_MSGSCH_UART_WRITETIMEOUT, LOG_ERROR(LOG_ID_MSGSCH_UART_WRITETIMEOUT),((unsigned int*)LOG_ID_MSGSCH_UART_WRITETIMEOUT_TEXT),LOG_MAX(sizeof(LOG_ID_MSGSCH_UART_WRITETIMEOUT_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                  IncrementError(UartSendErrors);
                  eRes = RET_FAIL;
              }
              else
              {
                  /* debug add data trace*/
                  LVDS_TRACE(LOG_ID_SEND_WRITE_FRAME, LOG_DEBUG_OF(LOG_ID_SEND_WRITE_FRAME),((unsigned int*)pBuffer),LOG_MAX(uiFullFrameSize),LOG_SIZEOF_BIGENDIAN(uiFullFrameSize));

                  if(frameType == FRAME_TEST_MASTER_WRITE)
                  {
                      LVDS_TRACE(LOG_ID_MSGSCH_SENDWRITEFRAME, LOG_DEBUG(LOG_ID_MSGSCH_SENDWRITEFRAME),((unsigned int*)LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_3),LOG_MAX(sizeof(LOG_ID_MSGSCH_SENDWRITEFRAME_TEXT_TTB_3)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                  }
              }
          }
      }
}

  /* If writing failed, set flag for future diag req or rep */
  if( ( RET_FAIL == eRes ) && ( FRAME_DIAG_REQ == frameType ) )
  {
    gLastDiagActionStatus =  false;
  }

  if( RET_FAIL == eRes )
  {
    IncrementError(WriteFrameErr);
  }

  return eRes;
}


/**
* @brief   Checks the system power state.
* @param   none
* @return  eRetValue
*/
eRetValue PowerIsDegradated(void)
{
  return ( DEGRADED_NONE == IO_GetPowerState() ) ? RET_FAIL : RET_SUCCESS;
}


/**
* @brief      Checks if the CRC from the read frame is correct.
*             Returns true for success and  false in case of failure.
* @param[in]  frameType  frame type
* @return     eRetValue
 */
eRetValue CheckCRC( eFRAME_TYPE frameType )
{
  eRetValue eRes  = RET_SUCCESS;    /* Return value of current function. */
  __u32     uiCRC = 0;           /* CRC for the write frame. */

  eRes = CalculateCRC(frameType, &uiCRC);

  if( RET_SUCCESS == eRes )
  {
    switch(frameType)
    {
      case FRAME_DIAG_REP:
                              eRes = ( uiCRC == Diag_Rep[ FRAME_LENGHT_DIAG_REP - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      case FRAME_INFO_TACTILE:
                              eRes = ( uiCRC == Info_Tactile[ FRAME_LENGHT_INFO_TACTILE - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      case FRAME_ETAT_DSGN:
                              eRes = ( uiCRC == Etat_Dsgn[ FRAME_LENGHT_ETAT_DSGN - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      case FRAME_EVT_DEFAULT:
                              eRes = ( uiCRC == Evt_Default[ FRAME_LENGHT_EVT_DEFAULT - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      case FRAME_ETAT_DGT:
                              eRes = ( uiCRC == s2_Etat_Dgt[ FRAME_LENGTH_ETAT_DGT - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      case FRAME_TEST_MASTER_READ:
                              eRes = ( uiCRC == s2_Test_Master_Read[ FRAME_LENGTH_TEST_MASTER_READ - 1 ] ) ? RET_SUCCESS : RET_FAIL;
                              break;
      default:                /* THIS SHOULD NEVER HAPPEN */
                              IncrementError(critical);
                              eRes = RET_FAIL;
                              break;
    }
  }

   return eRes;
}


/**
* @brief       Calculates the CRC for a given write frame.
*              Returns true for success and false in case of failure.
* @param[in]   frameType  frame type
* @param[out]  uiCRC calculated CRC
* @return      eRetValue
*/
eRetValue CalculateCRC( eFRAME_TYPE frameType, __u32* uiCRC )
{
  eRetValue eRes  = RET_SUCCESS;    /* Return value of current function. */
  __u32     i    = 0;               /* Iterator for data bytes in the read frame. */
  *uiCRC = 0;

  /* If the current frame is a Read frame
   * some of the required information is found in the Header frame
   * used to generate the Read frame. */
  if( RET_SUCCESS == ShouldReadFromDisplay(frameType) )
  {
    M_CRC_ON_FRAME(Header_Message, FRAME_LENGHT_HEADER);
  }

  switch(frameType)
  {
    case FRAME_CMDE_DGT:        M_CRC_ON_FRAME(s2_Cmde_Dgt,FRAME_LENGTH_CMDE_DGT-1);
                                break;

    case FRAME_CDE_DGT:         M_CRC_ON_FRAME(s1_Cde_Dgt,FRAME_LENGHT_CDE_DGT-1);
                                break;

    case FRAME_DIAG_REQ:        M_CRC_ON_FRAME(Diag_Req,FRAME_LENGHT_DIAG_REQ-1);
                                break;

    case FRAME_DIAG_REP:        M_CRC_ON_FRAME(Diag_Rep,DLC_DIAG_REP);
                                break;

    case FRAME_INFO_TACTILE:    M_CRC_ON_FRAME(Info_Tactile,DLC_INFO_TACTILE);
                                break;

    case FRAME_ETAT_DSGN:       M_CRC_ON_FRAME(Etat_Dsgn,DLC_ETAT_DSGN);
                                break;

    case FRAME_EVT_DEFAULT:     M_CRC_ON_FRAME(Evt_Default, DLC_EVT_DEFAULT);
                                break;

    case FRAME_ETAT_DGT:
                                M_CRC_ON_FRAME(s2_Etat_Dgt, DLC_ETAT_DGT);
                                break;
    case FRAME_TEST_MASTER_READ:
                                M_CRC_ON_FRAME(s2_Test_Master_Read, DLC_TEST_MASTER_READ);
                                break;
    case FRAME_TEST_MASTER_WRITE:
                                M_CRC_ON_FRAME(s2_Test_Master_Write, FRAME_LENGTH_TEST_MASTER_WRITE-1);
                                break;


    default:                /* THIS SHOULD NEVER HAPPEN */
                            IncrementError(critical);
                            eRes = RET_FAIL;
                            break;
  }

  *uiCRC = (~( *uiCRC ) & 0xFFU);

  return eRes;
}


/**
* @brief      Send a read frame from display to the corect destination.
*             Returns true for success and false in case of failure.
* @param[in]  frameType   frame type
* @return     eRetValue
*/
eRetValue SendFrameFromDisplay( eFRAME_TYPE frameType )
{
  eRetValue  eRes    = RET_SUCCESS; /* Return value of the current function. */
  __u8*      pHelper = NULL;     /* Pointer used for pointer arithmetics. */
  int iRes;

  switch(frameType)
  {
    case FRAME_ETAT_DGT:
                                    /* Do sent events if something inhibited touchscreen real events */
                                    if ( false == atomic_read(&gSuppressTouchRealEvents) )
                                    {
                                        /* extract tactile information */
                                        pHelper =  &s2_Etat_Dgt[READ_FRAME_DATA_OFFSET];
                                        /* Mapping is diffrent and SendCoordsToKernelInputCore() will diffrenciate between them using frame size */
                                        SendCoordsToKernelInputCore(pHelper, DLC_ETAT_DGT);
                                    }
                                    CheckInfoTactileRespErrorDgt(s2_Etat_Dgt ,DLC_ETAT_DGT);
                                    /* extract DSGN information. Because of special allignement on ETAT_DGT message it is backward compatible with ETAT_DSNG signal */
                                    pHelper = &s2_Etat_Dgt[ETAT_DGT_TO_ETAT_DSGN_MAPPING];
                                    IO_SetEtatDsgn(pHelper);
                                    /* extract EVT_DEFAUT data. Because of special allignement on ETAT_DGT message it is backward compatible with EVT_DEFAUT*/
                                    pHelper = &s2_Etat_Dgt[ETAT_DGT_TO_EVT_DEFAUT_MAPPING];
                                    IO_SetEvtDefault(pHelper);
                                    break;

    case FRAME_DIAG_REP:
                                    pHelper = &Diag_Rep[READ_FRAME_DATA_OFFSET];
                                    iRes = SMH_HandleDiagnosisResponseMessage(pHelper);
                                    if( 0 > iRes  )
                                    {
                                        LVDS_TRACE(LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR, LOG_ERROR(LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR),( makeLog16_12_4(LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR_TEXT,iRes) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_RECV_FRAME_DWN_ERR_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                                    }
                                    break;

    case FRAME_INFO_TACTILE:
                                    CheckInfoTactileRespErrorDgt(Info_Tactile,DLC_INFO_TACTILE);
                                     /* Do nothing if a something inhibited touchscreen real events */
                                     if ( false == atomic_read(&gSuppressTouchRealEvents) )
                                    {
                                        pHelper =  &Info_Tactile[READ_FRAME_DATA_OFFSET];
                                        SendCoordsToKernelInputCore(pHelper, DLC_INFO_TACTILE);
                                    }
                                    break;

    case FRAME_ETAT_DSGN:
                                    pHelper = &Etat_Dsgn[READ_FRAME_DATA_OFFSET];
                                    IO_SetEtatDsgn(pHelper);
                                    break;
    case FRAME_EVT_DEFAULT:
                                    pHelper = &Evt_Default[READ_FRAME_DATA_OFFSET];
                                    IO_SetEvtDefault(pHelper);
                                    break;
    case FRAME_TEST_MASTER_READ:
                                    pHelper = &s2_Test_Master_Read[READ_FRAME_DATA_OFFSET];
                                    MH_HandleTestMasterRead(pHelper);
                                    break;
    default:                        /* THIS SHOULD NEVER HAPPEN */
                                    IncrementError(critical);
                                    eRes = RET_FAIL;
                                    break;
  }

  if( RET_FAIL == eRes )
  {
     IncrementError(SendToClientErr);
  }

  return eRes;
}

/**
* @brief      Handles logic for state of INFO_TACTILE.
* @param[in]  receivedInfoTactile   true if INFO_TACTILE is received, false otherwise
* @return     none
*/
void HandleInfoTactileErrorState(bool receivedInfoTactile)
{
    switch (gInfoTactileState)
    {
    case INFO_TACTILE_OK:
    {
        if(receivedInfoTactile == false )
        {
            gCurrentInfoTactileMsgStats--;
        }
        if ((receivedInfoTactile == true ) && (gCurrentInfoTactileMsgStats >  gInfoTactileMessagesToFail) )
        {
            gCurrentInfoTactileMsgStats = 0;
        }
        if( gCurrentInfoTactileMsgStats <= gInfoTactileMessagesToFail )
        {
            gInfoTactileState = INFO_TACTILE_ERROR;
            gCurrentInfoTactileMsgStats = 0;
            manageTouchScreenCommands = FAILURE;
        }
    }
    break;
    case INFO_TACTILE_ERROR:
    {
        if(receivedInfoTactile == true )
        {
            gCurrentInfoTactileMsgStats++;
        }
        if ((receivedInfoTactile == false ) && (gCurrentInfoTactileMsgStats <  gInfoTactileMessagesToRec) )
        {
            gCurrentInfoTactileMsgStats = 0;
        }
        if( gCurrentInfoTactileMsgStats >= gInfoTactileMessagesToRec )
        {
            gInfoTactileState = INFO_TACTILE_OK;
            gCurrentInfoTactileMsgStats = 0;
            manageTouchScreenCommands = ACTIVE;
        }
    }
    break;
    default:
    break;
    }
}



/**
* @brief   Generates the default message scheduler.
* @param   none
* @return  none
*/
void GenerateDefaultScheduleMessage( void )
{
      /* first table */
      s1_defaultSchTable[0] = ID_MSG_CDE_DGT;
      s1_defaultSchTable[1] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[2] = ID_MSG_SPO;
      s1_defaultSchTable[3] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[4] = ID_MSG_SPO;
      s1_defaultSchTable[5] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[6] = ID_MSG_EVT_DEFAULT;
      s1_defaultSchTable[7] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[8] = ID_MSG_SPO;
      s1_defaultSchTable[9] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[10] = ID_MSG_SPO;
      s1_defaultSchTable[11] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[12] = ID_MSG_ETAT_DSGN;
      s1_defaultSchTable[13] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[14] = ID_MSG_SPO;
      s1_defaultSchTable[15] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[16] = ID_MSG_SPO;
      s1_defaultSchTable[17] = ID_MSG_INFO_TACTILE;
      s1_defaultSchTable[18] = ID_MSG_SPO;
      s1_defaultSchTable[19] = ID_MSG_INFO_TACTILE;

        /* second table */
      s2_defaultSchTable[0] = ID_MSG_CMDE_DGT;
      s2_defaultSchTable[1] = ID_MSG_ETAT_DGT;
      s2_defaultSchTable[2] = ID_MSG_SPO;
      s2_defaultSchTable[3] = ID_MSG_ETAT_DGT;
      s2_defaultSchTable[4] = ID_MSG_SPO;
      s2_defaultSchTable[5] = ID_MSG_ETAT_DGT;
      s2_defaultSchTable[6] = ID_MSG_SPO;
      s2_defaultSchTable[7] = ID_MSG_ETAT_DGT;
      s2_defaultSchTable[8] = ID_MSG_SPO;
      s2_defaultSchTable[9] = ID_MSG_ETAT_DGT;
      s2_defaultSchTable[10] =ID_MSG_CMDE_DGT;
      s2_defaultSchTable[11] =ID_MSG_ETAT_DGT;
      s2_defaultSchTable[12] =ID_MSG_SPO;
      s2_defaultSchTable[13] =ID_MSG_ETAT_DGT;
      s2_defaultSchTable[14] =ID_MSG_SPO;
      s2_defaultSchTable[15] =ID_MSG_ETAT_DGT;
      s2_defaultSchTable[16] =ID_MSG_SPO;
      s2_defaultSchTable[17] =ID_MSG_ETAT_DGT;
      s2_defaultSchTable[18] =ID_MSG_SPO;
      s2_defaultSchTable[19] =ID_MSG_ETAT_DGT;

}


/**
* @brief      Prepares a custom message scheduler to start.
* @param[in]  pSpoSchTable     the scheduled messages table
* @param[in]  uiSchTableSize   the scheduled messages table size
* @param[in]  uiSchTableRepeat the scheduled messages table repeat counter
* @return     eRetValue
*/
eRetValue UseCustomScheduleMessage( __u8* pSpoSchTable, __u32 uiSchTableSize, __u32 uiTableRepeat )
{
  eRetValue eRes = RET_SUCCESS;     /* Return value of the current function. */

  if( NULL == pSpoSchTable )
  {
    /* null argument */
    eRes = RET_NULL_ARG;
  }

  if( ( RET_SUCCESS == eRes ) && ( ( 0 == uiSchTableSize ) || ( 0 == uiTableRepeat ) ) )
  {
    /* invalid arguments */
    eRes = RET_INVALID_ARG;
  }

  if( RET_SUCCESS == eRes )
  {
    /* Acquire mutex. */
    mutex_lock(&ScheduleTableMutex);

    if( true == gSpoSchTableInUse )
    {
      /* Another temporary schedule table is already in use. */
      eRes = RET_TABLE_IN_USE;
    }
    else
    {
      /* Set temporary schedule table. */
      gSpoSchTable = pSpoSchTable;

      /* Set temporary schedule table size. */
      gSpoSchTableSize = uiSchTableSize;

      /* Set the number of cycles of the temporary schedule table. */
      gSpoSchTableRepeat = uiTableRepeat;

      /* Set the flag that makes the temporary schedule table available. It does not start it though. */
      gSpoSchTableAvailable = true;
    }

    /* Release mutex. */
    mutex_unlock(&ScheduleTableMutex);
  }

  return eRes;
}


/**
* @brief       Gets frame type.
* @param[in]   ucFrameID   frame id of the curent message
* @param[out]  frameType   frame type
* @return      none
*/
void GetFrameType( __u8 ucFrameID, eFRAME_TYPE* frameType )
{
    uint8_t readVal = 0;
    SPORADIC_ACTION retVal = SPORADIC_SLEEP;
    int actionStatus = ERROR;

    switch(ucFrameID)
    {
    /* 500000 */
    case ID_MSG_CMDE_DGT:      /* time slot for CMDE_DGT: write frame */
                               *frameType = FRAME_CMDE_DGT;
                               break;

    case ID_MSG_ETAT_DGT:       /* time slot for TACTILE read frame */
                               *frameType = FRAME_ETAT_DGT;
                               break;
    /* 115200 */

    case ID_MSG_CDE_DGT:
                               /* time slot for CDE_DGT: write frame */
                               *frameType = FRAME_CDE_DGT;
                               break;
    case ID_MSG_INFO_TACTILE:
                               /* time slot for INFO_TACTILE: read frame */
                               *frameType = FRAME_INFO_TACTILE;
                               break;
    case ID_MSG_EVT_DEFAULT:
                               /* time slot for EVT_DEFAULT: read frame */
                               *frameType = FRAME_EVT_DEFAULT;
                               break;
    case ID_MSG_ETAT_DSGN:
                               /* time slot for ETAT_DSGN: read frame */
                               *frameType = FRAME_ETAT_DSGN;
                               break;

    /* both tables */
    case ID_MSG_SPO:
    {
                                /* time slot for SPO - can be read or write DIAG ( or ERL in the future ) */
                                retVal = SMH_GetNextSporadicAction( ( gLastDiagActionStatus == true ) ? SPORADIC_SUCCESS : SPORADIC_FAILED );
                                switch( retVal )
                                {
                                 case SPORADIC_SLEEP   :
                                                         *frameType = FRAME_SLEEP;
                                                         break;
                                 case SPORADIC_SEND    :
                                                         *frameType = FRAME_DIAG_REQ;
                                                         break;
                                 case SPORADIC_RECEIVE :
                                                         *frameType = FRAME_DIAG_REP;
                                                         break;
                                 case SPORADIC_MSG_TEST_MASTER_WRITE:
                                                         *frameType =  FRAME_TEST_MASTER_WRITE;
                                                         break;
                                 case SPORADIC_READ_ERL:
                                 {
                                     LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_ERL), (unsigned int*) LOG_ID_MSGSCH_LVDS_ERL_READ_TEXT, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_READ_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                     if(lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function == PRBS_GETRESULT)
                                     {
                                         actionStatus = PRBSActions(PRBS_GETRESULT, &readVal);
                                         if(OK == actionStatus)
                                         {
                                             lvdsMessageTable.lvdsmsg_prbs.prbsOperation.result = readVal;

                                             SMH_DeactivatePriorityMessage(MSG_ERL_READ);
                                             lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function = PRBS_NOT_ACTIVE;
                                             IO_NotifyPRBSStatus();
                                         }
                                         else
                                         {
                                             LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL, LOG_ERROR(LOG_ID_MSGSCH_LVDS_ERL),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_READ_ERR_TEXT, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_READ_ERR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                         }
                                     }
                                     *frameType = FRAME_SLEEP;
                                     break;
                                 }
                                 case SPORADIC_SET_ERL :
                                 {
                                     LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_ERL),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_SET_TEXT, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_SET_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                     /* EMI Calibration */
                                     if(incomingEMI_calib())
                                     {
                                        if (configureEMI_Calib() == 0)
                                        {
                                            LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL2, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_ERL2),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_EMI_OK, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_EMI_OK)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                            SMH_DeactivatePriorityMessage(MSG_ERL_SET);
                                        }
                                        else
                                        {
                                            LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL2, LOG_ERROR(LOG_ID_MSGSCH_LVDS_ERL2),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_EMI_ERROR, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_EMI_ERROR)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                        }
                                     }
                                     else
                                     {
                                         /* PRBS Test */
                                         LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_ERL),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_PRBS, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_PRBS)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                         if(lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function == PRBS_START)
                                         {
                                             actionStatus = PRBSActions(PRBS_START, &readVal);
                                         }
                                         else if(lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function == PRBS_STOP)
                                         {
                                             actionStatus = PRBSActions(PRBS_STOP, &readVal);
                                         }

                                         if(OK == actionStatus)
                                         {
                                             lvdsMessageTable.lvdsmsg_prbs.prbsOperation.result = readVal;

                                             SMH_DeactivatePriorityMessage(MSG_ERL_SET);
                                             lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function = PRBS_NOT_ACTIVE;
                                             IO_NotifyPRBSStatus();
                                         }
                                         else
                                         {
                                             LVDS_TRACE(LOG_ID_MSGSCH_LVDS_ERL, LOG_ERROR(LOG_ID_MSGSCH_LVDS_ERL),(unsigned int*)LOG_ID_MSGSCH_LVDS_ERL_SET_ERR_TEXT, LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_ERL_SET_ERR_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                                         }
                                     }
                                     *frameType = FRAME_SLEEP;
                                     break;
                                 }

                                 default:  *frameType = FRAME_INVALID;
                                           break;
                               }

                               /* reset flag for current use */
                               gLastDiagActionStatus = true;
                               break;
    }
    default:
                               /* unknown frame type */
                               *frameType = FRAME_INVALID;
                               break;
  }
}


/**
* @brief       Checks slot number and the time left in it.
* @param[in]   iTimerID         Time slot timer id.
* @param[out]  iRemainingTime   Time remaining in slot.
* @param[in]   uiSlotMinTime    Minimum time remaining in slot.
* @return      eRetValue
*/
eRetValue CheckSlotAndGetRemainingTime( __s32 iTimerID, __s32* iRemainingTime, __u32 uiSlotMinTime )
{
  __s32     iTick_Count = 0;         /* Real time slot number. */
  eRetValue eRes        = RET_SUCCESS;  /* Return value of this function. */

  /* Get current real slot number. */
  if( 0 == Timer_getTickCount( iTimerID, &iTick_Count ) )
  {
    /* Check if the slot number is correct. */
    if( gSlotIdxLastValue != (__u32)iTick_Count)
    {
      IncrementError(SlotCounterErrors);
      eRes = RET_FAIL_WRONG_SLOT;

      LVDS_TRACE(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR, LOG_WARNING(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR),( makeLog16_4_12(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_STAT_TEXT,iTick_Count,gSlotIdxLastValue,Errors.SlotTimeoutErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_STAT_TEXT)), LOG_SIZEOF_ASCII(4) | LOG_SIZEOF_BIGENDIAN(4) );

      gSlotIdxLastValue = (__u32)iTick_Count;
    }
  }
  else /* Timer_getTickCount failed */
  {
    eRes = RET_CALLFAIL;
  }

  /* Get remaining slot time. */
  if( ( RET_SUCCESS == eRes ) && ( 0 != Timer_getRemaining( iTimerID, iRemainingTime ) ) )
  {
    eRes = RET_CALLFAIL;
  }

  /* Check remaining time. */
  if( ( RET_SUCCESS == eRes ) && ( uiSlotMinTime > *iRemainingTime ) )
  {
    IncrementError(SlotCounterErrors);
    eRes = RET_TIMEOUT;

    LVDS_TRACE(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR, LOG_WARNING(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR),( makeLog16_4_12(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_TIMEOUT_TEXT,uiSlotMinTime,(__u32)*iRemainingTime,Errors.SlotTimeoutErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_SCHEDULE_PROBLEM_TMR_TIMEOUT_TEXT)), LOG_SIZEOF_ASCII(4) | LOG_SIZEOF_BIGENDIAN(4) );
  }

  return eRes;
}


/**
* @brief      Checks RESP_ERROR_DGT byte from INFO_TACTILE response message, and increments a counter if necessary.
* @param[in]  pHelper   buffer containing INFO_TACTILE data
* @return     none
*/
void CheckInfoTactileRespErrorDgt(const __u8* pHelper , const unsigned char Size)
{
    if (    DLC_INFO_TACTILE == Size)
    {
      if ( RESP_ERROR_DGT_BYTE_MASK == ( ( pHelper[BYTE_TACTILE_RESP_ERROR_DGT_BYTE_IDX] ) & ( RESP_ERROR_DGT_BYTE_MASK ) ) )
      {
            IncrementError(InfTactRespErrCount);
      }
    }
    else if (    DLC_ETAT_DGT == Size )
    {
      if ( RESP_ERROR_DGT_BYTE_MASK == ( ( pHelper[BYTE_ETATDGT_RESP_ERROR_DGT_BYTE_IDX] ) & ( RESP_ERROR_DGT_BYTE_MASK ) ) )
      {
            IncrementError(InfTactRespErrCount);
      }
    }
}


/**
* @brief      Checks if the response from a uart recieve function call, is valid.
* @param[in]  iResult              return value of the uart recieve function
* @param[in]  error_flags          parameter modified by the uart recieve function; it contains the error type (if any)
* @param[in]  iRequiredByteCount   the expected number of bytes to be read
* @return     eRetValue
*/
eRetValue UartReadWasSuccessfull(int iResult, int error_flags, int iRequiredByteCount)
{
  eRetValue eRes = RET_SUCCESS;

  if( 0 != ( RX_FLAG_RING_OVERRUN & error_flags ) )
  {
    eRes |= RET_BUFFER_OVERRUN;
    IncrementError(UartRecieveErrorOverrun);
    /* from the schedule manager point of view, this error does not affect the message */
  }

  if( 0 != ( RX_FLAG_PRERR & error_flags ) )
  {
    eRes |= RET_PARITY_ERROR;
    IncrementError(UartRecieveErrorParity);
  }

  if( ( RET_SUCCESS == eRes ) && ( 0 != ( RX_FLAG_FRMERR & error_flags ) ) )
  {

    eRes = RET_STOP_BIT_ERROR;
    IncrementError(UartRecieveErrorFRM);
  }

  if( ( RET_SUCCESS == eRes ) && ( 0 != ( RX_FLAG_FIFO_OVERRUN == error_flags ) ) )
  {
    eRes |= RET_FIFO_OVERRUN;
    IncrementError(UartRecieveErrorFifoOverrun);
  }

  if( ( RET_SUCCESS == eRes ) && ( iResult < iRequiredByteCount ) )
  {
    eRes = RET_TIMEOUT;
    IncrementError(UartRecieveErrorTimeout);

  }

  return eRes;
}


/**
* @brief      Starts supervision of missing slave.
* @param[in]  bVal   Previous state of message supervision.
* @return     none
*/
void StartMessageSupervision( _Bool bVal )
{
    atomic_set( &gEnableMsgSupervision, bVal );
}


/**
* @brief   Stops supervision of missing slave.
* @param   none
* @return  curent state of message supervision
*/
_Bool StopMessageSupervision(void)
{
  atomic_set( &gEnableMsgSupervision,  false );
  return (bool)atomic_read(&gMissingSlaveStatus);
}


/**
* @brief   Gets supervision of missing slave status.
* @param   none
* @return  curent state of message supervision
*/
_Bool GetMessageSupervisionStatus(void)
{
  return (bool)atomic_read(&gMissingSlaveStatus);
}


/**
* @brief      Sets the LVDS network state.
* @param[in]  state   LVDS network state.
* @return     none
*/
void LVDS_NetworkSleep(LVDS_NETWORK_STATE state)
{
  if( LVDS_NETWORK_STATE_SLEEP == state )
  {
    atomic_set( &gLvdsNetworkActivated,  false );
  }
  else if( LVDS_NETWORK_STATE_WAKEUP == state )
  {
    atomic_set( &gLvdsNetworkActivated, true );
  }

   atomic_set( &gDispNetInactiveCnt, 0 );
}


/**
* @brief      LVDS link between display and host is disconnected.
* @param[in]  state   LVDS link between display and host.
* @return     none
*/
void LVDS_NetworkDisconnect(void)
{
    atomic_set( &gLvdsNetworkLinked,  false );
}
/**
* @brief      Gets the value of C_Absent_LVDS.
* @param[in]  val   pointer to data
* @return     0 in case of success, error code otherwise
*/
int ioctlCAbsentGet(const unsigned int * val)
{
    unsigned int temp = atomic_read( &gC_Absent_LVDS);

    return put_user(temp,val);
}


/**
* @brief      Sets the value of C_Absent_LVDS
* @param[in]  val    pointer to data
* @return     value of C_Absent_LVDS
*/
int ioctlCAbsentSet(const unsigned int * val)
{
    int retVal = 0;

    if( NULL == val )
    {
        retVal = -EINVAL;
    }
    else
    {
        unsigned int temp;
        if( 0 != get_user(temp, val))
        {
            return -EFAULT;
        }

        if(( temp > gC_Absent_LVDS_MAX ) || (( atomic_read(&gC_Absent_LVDS) + temp ) > gC_Absent_LVDS_MAX ))
        {
            temp = gC_Absent_LVDS_MAX;
        }
        /* temp variable is always unsigned */

        atomic_set(&gC_Absent_LVDS, temp);
    }

    return retVal;
}

/**
* @brief       Gets the status of InfoTactile.
* @param[out]  val   pointer to data
* @return      0 in case of success, error code otherwise
*/
int ioctlGetInfoTactileStatus(const bool * val)
{
    bool state = false;
    if( gInfoTactileState == INFO_TACTILE_OK )
    {
        state = true;
    }
    else /* redundant */
    {
        state = false;
    }

    return put_user(state,val);
}

/**
 * @brief will print errors to DLT log
 * @return
 */
int ioctlPrintStatistics(void)
{
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_CTR_ERRORS_TEXT,Errors.SlotCounterErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_CTR_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_VLOW_ERRORS_TEXT,Errors.SlotVlowErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_VLOW_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UNK_FR_TYPE_ERRORS_TEXT,Errors.UnknownFrameTypeError) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UNK_FR_TYPE_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_HEAD_FRAMES_ERRORS_TEXT,Errors.HeaderFrameErr) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_HEAD_FRAMES_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SND_CLIENT_ERRORS_TEXT,Errors.SendToClientErr) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SND_CLIENT_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_READ_FRA_ERRORS_TEXT,Errors.ReadFrameErr) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_READ_FRA_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_WRIT_FRA_ERRORS_TEXT,Errors.WriteFrameErr) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_WRIT_FRA_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_TIMEO_ERRORS_TEXT,Errors.SlotTimeoutErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_SLOT_TIMEO_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_SEND_ERRORS_TEXT,Errors.UartSendErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_SEND_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRC_CHCK_ERRORS_TEXT,Errors.CRCCheckErrors) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRC_CHCK_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_INF_TACT_ERRORS_TEXT,Errors.InfTactRespErrCount) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_INF_TACT_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_OVR_ERRORS_TEXT,Errors.UartRecieveErrorOverrun) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_OVR_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_PAR_ERRORS_TEXT,Errors.UartRecieveErrorParity) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_PAR_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FRM_ERRORS_TEXT,Errors.UartRecieveErrorFRM) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FRM_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FIFO_ERRORS_TEXT,Errors.UartRecieveErrorFifoOverrun) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_FIFO_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_TIMO_ERRORS_TEXT,Errors.UartRecieveErrorTimeout) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_UART_RCV_TIMO_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    LVDS_TRACE(LOG_ID_MSGSCH_LVDS_THREAD_STATS, LOG_DEBUG(LOG_ID_MSGSCH_LVDS_THREAD_STATS),( makeLog16_12_4(LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRITICAL_ERRORS_TEXT,Errors.critical) ),LOG_MAX(sizeof(LOG_ID_MSGSCH_LVDS_THREAD_STATS_CRITICAL_ERRORS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    return 0;
}

/**
* @brief      Increments various error fields from Error global variable.
* @param[in]  error   type of error to be incremented
* @return     none
*/
void IncrementError( eSCH_ERRORS error)
{
    if(atomic_read(&bIsCOMOFF) == true)
    {
        return;
    }
    else
    {
        switch(error)
        {
        case SlotCounterErrors:
            Errors.SlotCounterErrors++;
            break;
        case SlotVlowErrors:
            Errors.SlotVlowErrors++;
            break;
        case UnknownFrameTypeError:
            Errors.UnknownFrameTypeError++;
            break;
        case HeaderFrameErr:
            Errors.HeaderFrameErr++;
            break;
        case SendToClientErr:
            Errors.SendToClientErr++;
            break;
        case ReadFrameErr:
            Errors.ReadFrameErr++;
            break;
        case WriteFrameErr:
            Errors.WriteFrameErr++;
            break;
        case SlotTimeoutErrors:
            Errors.SlotTimeoutErrors++;
            break;
        case UartSendErrors:
            Errors.UartSendErrors++;
            break;
        case CRCCheckErrors:
            Errors.CRCCheckErrors++;
            break;
        case InfTactRespErrCount:
            Errors.InfTactRespErrCount++;
            break;
        case UartRecieveErrorOverrun:
            Errors.UartRecieveErrorOverrun++;
            break;
        case UartRecieveErrorParity:
            Errors.UartRecieveErrorParity++;
            break;
        case UartRecieveErrorFRM:
            Errors.UartRecieveErrorFRM++;
            break;
        case UartRecieveErrorFifoOverrun:
            Errors.UartRecieveErrorFifoOverrun++;
            break;
        case UartRecieveErrorTimeout:
            Errors.UartRecieveErrorTimeout++;
            break;
        case critical:
            Errors.critical++;
            break;
        default:
            break;
        }
    }
}


/**
* @brief   Gets the LCStatus of the network.
* @param   none
* @return  true, false states
*/
bool MH_GetNetworkLCStatus(void)
{
    return (bool)atomic_read(& gLvdsNetworkActivated );
}


/**
* @brief   Function which returns if the link with the display has been estabilished.
* @param   none
* @return  true, false states
*/
bool MH_GetNetworkLinkStatus(void)
{
    return (bool)atomic_read(& gLvdsNetworkLinked );
}

/**
* @brief   Function which returns if the first connection with the display has been established.
* @param   none
* @return  true, false states
*/
bool MH_GetNetworkFirstConStatus(void)
{
    return (bool)atomic_read(& gFirstConnectionMade);
}

/**
* @brief   Function which returns if an electrical error occurs.
* @param   none
* @return  true, false states
*/
bool MH_GetNetworkLFLTStatus(void)
{
    return (bool)atomic_read(& gLvdsNetworkLFLT);
}

/**
* @brief   Gets the state of the Message Scheduler.
* @param   none
* @return  eMSGSCH_STATE
*/
eMSGSCH_STATE MH_GetMsgSchMainAction(void)
{
return geMsgSchedulerState;
}


/**
* @brief   Gets SlotCounter errors.
* @param   none
* @return  number of SlotCounter errors
*/
int GetSlotCounterErr(void)
{
  return Errors.SlotCounterErrors;
}


/**
* @brief   Gets SlotVlow errors.
* @param   none
* @return  number of SlotVlow errors
*/
int GetSlotVlowErr(void)
{
  return Errors.SlotVlowErrors;
}

/**
* @brief   Gets UnknownFrameType errors.
* @param   none
* @return  number of UnknownFrameType errors
*/
int UnknownFrameTypeErr(void)
{
  return Errors.UnknownFrameTypeError;
}


/**
* @brief   Gets HeaderFrame errors.
* @param   none
* @return  number of HeaderFrame errors
*/
int GetHeaderFrameErr(void)
{
  return Errors.HeaderFrameErr;
}


/**
* @brief   Gets SendToClient errors.
* @param   none
* @return  number of SendToClient errors
*/
int GetSendToClientErr(void)
{
  return Errors.SendToClientErr;
}


/**
* @brief   Gets ReadFrame errors.
* @param   none
* @return  number of ReadFrame errors
*/
int GetReadFrameErr(void)
{
  return Errors.ReadFrameErr;
}


/**
* @brief   Gets WriteFrame errors.
* @param   none
* @return  number of WriteFrame errors
*/
int GetWriteFrameErr(void)
{
  return Errors.WriteFrameErr;
}


/**
* @brief   Gets UartSend errors.
* @param   none
* @return  number of UartSend errors
*/
int GetUartSendErr(void)
{
  return Errors.UartSendErrors;
}


/**
* @brief   Gets CRCCheck errors.
* @param   none
* @return  number of CRCCheck errors
*/
int GetCrcErr(void)
{
  return Errors.CRCCheckErrors;
}


/**
* @brief   Gets InfoTactileResponse errors.
* @param   none
* @return  number of InfoTactileResponse errors
*/
int GetInfoTactileResponseErr(void)
{
  return Errors.InfTactRespErrCount;
}


/**
* @brief   Gets UartReceiveOverrun errors.
* @param   none
* @return  number of UartReceiveOverrun errors
*/
int GetUartReceiveOverrunErr(void)
{
  return Errors.UartRecieveErrorOverrun;
}


/**
* @brief   Gets UartReceiveParity errors.
* @param   none
* @return  number of UartReceiveParity errors
*/
int GetUartReceiveParityErr(void)
{
  return Errors.UartRecieveErrorParity;
}


/**
* @brief   Gets UartReceiveFrame errors.
* @param   none
* @return  number of UartReceiveFrame errors
*/
int GetUartReceiveFrmErr(void)
{
  return Errors.UartRecieveErrorFRM;
}


/**
* @brief  Gets UartReceiveFifoOverrun errors.
* @param  none
* @return number of UartReceiveFifoOverrun errors
*/
int GetUartReceiveFifoOverrunErr(void)
{
  return Errors.UartRecieveErrorFifoOverrun;
}


/**
* @brief   Gets UartReceiveTimeout errors.
* @param   none
* @return  number of UartReceiveTimeout errors
*/
int GetUartReceiveTimeoutErr(void)
{
  return Errors.UartRecieveErrorTimeout;
}

/**
* @brief   Gets Critical errors.
* @param   none
* @return  number of Critical errors
*/
int GetCriticalErr(void)
{
  return Errors.critical;
}


static int MH_HandleTestMasterRead(const char* pBuffer)
{
    __s32 delay = pBuffer[TRANSMISION_DELAY_POSITION] * MASTER_DELAY_FACTOR;
    test_service.SERVICE_TYPE = pBuffer[SERVICE_TYPE_POSITION];
    test_service.IDENTIFIER =  pBuffer[FRAME_IDENTIFIER_POS];

    if ((mx6_uart_get_drv_mode == UART3_SOP2) && ((test_service.IDENTIFIER == ID_MSG_ETAT_DGT) || (test_service.IDENTIFIER == LAST_IDENTIFIER_RECEIVED)))
    {
        test_service.FRAME_INITIALIZED = true;
    }
    else if ((mx6_uart_get_drv_mode == UART3_SOP1) &&
            ((test_service.IDENTIFIER == ID_MSG_INFO_TACTILE) || (test_service.IDENTIFIER == ID_MSG_EVT_DEFAULT) || (test_service.IDENTIFIER == ID_MSG_ETAT_DSGN)
              || (test_service.IDENTIFIER == LAST_IDENTIFIER_RECEIVED))) 
    {
        test_service.FRAME_INITIALIZED = true;
    }
    else
    {
        test_service.FRAME_INITIALIZED = false;
    }


    if (test_service.SERVICE_TYPE == SERVICE_TYPE_TRANS_TIMEOUT )
    {
        /* usableTimeOfASlot-timeToSendAByte */
        if(delay >= (T_TRANS_TIMEOUT-T_BYTE_MIN_TIME))
        {
             test_service.IS_VALID_REQUEST = false;
             test_service.DELAY_US = 0;
        }
        else
        {
             test_service.IS_VALID_REQUEST = true;
             test_service.DELAY_US = delay;
        }
    }
    else
    {
        test_service.IS_VALID_REQUEST = true;
    }


    SMH_ActivatePriorityMessage(MSG_TEST_MASTER_WRITE);
return 0;
}


static int MH_HandleTestMasterWrite(char* pBuffer)
{
    __u8 length    = 0;

    if(test_service.IS_VALID_REQUEST == true)
    {
        pBuffer[SERVICE_TYPE_POSITION] = test_service.SERVICE_TYPE;

        if(test_service.FRAME_INITIALIZED == false)
        {
            pBuffer[FRAME_IDENTIFIER_POS] = UNINITIALIZED_FRAME;
            pBuffer[LENGTH_WRITE_FRAME_IDENT_POSITION] = DLC_TEST_MASTER_WRITE-1;
        }
        else if (test_service.IDENTIFIER == LAST_IDENTIFIER_RECEIVED)
        {
            FillWithIdentifierData(test_service.LAST_RCV_IDENT, pBuffer+TESTABILITY_HEADER_LENGTH, &length);
            pBuffer[FRAME_IDENTIFIER_POS] = test_service.LAST_RCV_IDENT;
            pBuffer[LENGTH_WRITE_FRAME_IDENT_POSITION] = length;
        }
        else /* asks for a specific identifier */
        {
            FillWithIdentifierData(test_service.IDENTIFIER, pBuffer+TESTABILITY_HEADER_LENGTH, &length);
            pBuffer[FRAME_IDENTIFIER_POS] = test_service.IDENTIFIER;
            pBuffer[LENGTH_WRITE_FRAME_IDENT_POSITION] = length;
        }

        FillWithDummyBytes(pBuffer+TESTABILITY_HEADER_LENGTH+length, DLC_TEST_MASTER_WRITE-length-1);
    }
    SMH_DeactivatePriorityMessage(MSG_TEST_MASTER_WRITE);
    return 0;
}

/**
 * Copy all message content except for CRC data, because the entire TEST_WRITE_FRAME will have another CRC
 *
 **/
void FillWithIdentifierData(__u8 frameType ,char *outputBuffer, __u8 *length)
{

    switch(frameType)
    {
    case ID_MSG_ETAT_DSGN:

        memcpy( outputBuffer, Etat_Dsgn + 1, DLC_ETAT_DSGN - 1 ) ;
        *length = DLC_ETAT_DSGN - 1;

        break;
    case ID_MSG_EVT_DEFAULT:

        memcpy( outputBuffer, Evt_Default + 1, DLC_EVT_DEFAULT- 1 ) ;
        *length = DLC_EVT_DEFAULT - 1;

        break;
    case ID_MSG_INFO_TACTILE:

        memcpy( outputBuffer, Info_Tactile + 1, DLC_INFO_TACTILE - 1  ) ;
        *length = DLC_INFO_TACTILE - 1 ;

        break;
    case ID_MSG_ETAT_DGT:

        memcpy( outputBuffer, s2_Etat_Dgt + 1, DLC_ETAT_DGT - 1 ) ;
        *length = DLC_ETAT_DGT - 1;

        break;
    default:
        *length = 0;
        break;

    }
}

void FillWithDummyBytes(char *buffer, __u8 length)
{
    __u8 i         = 0;

    for(i=0; i < length; i++ )
    {
        buffer[i] = UNINITIALIZED_FRAME;
    }
}


void UpdateCountersAtMuxChange(unsigned char diagMuxState)
{
    if(CDE_DIAG_MUX_MASK != diagMuxState)
    {
        if(LFLT_MAX_COUNT > get_lvds_first_lflt_counter())
        {
            set_lvds_first_lflt_counter(LFLT_MIN_COUNT);
        }
        if(LFLT_MAX_COUNT > get_lvds_second_lflt_counter())
        {
            set_lvds_second_lflt_counter(LFLT_MIN_COUNT);
        }
        if( gC_Absent_LVDS_MAX > atomic_read( &gC_Absent_LVDS))
        {
            atomic_set( &gC_Absent_LVDS, gC_Absent_LVDS_MIN);
        }
    }
}

