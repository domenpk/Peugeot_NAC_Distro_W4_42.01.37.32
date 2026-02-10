/*
 *  LVDS Driver Wave1_5: message scheduler interface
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
 *  Date                Author              Reason
 *  29.10.2014          Alexandru OANA      Merge SOP1 into SOP2
 *  31.07.2014          Andrei Zanoaga      Added new messages for capacitive multitouch displays
 *  18.10.2013          Andrei Zanoaga      improved tracing
 *  07.05.2013          Alin Liteanu        Added tests for supervision and message scheduler errors IOCTLs
 *  17.04.2013          Alin Liteanu        Added inline documentation
 */

#ifndef SCHEDULE_MANAGER_H
#define SCHEDULE_MANAGER_H

#include <linux/errno.h>
#include <linux/kernel.h>


#define ERROR_BITFIELD_SIZE 16

typedef enum T_eRetValue
{
    RET_SUCCESS = 0,
    RET_FAIL,
    RET_FAIL_WRONG_SLOT,        // 2
    RET_CALLFAIL,
    RET_NULL_ARG,
    RET_INVALID_ARG,
    RET_TABLE_IN_USE,
    RET_ALLREADY_STARTED,
    RET_TIMEOUT,                // 8
    RET_STOP_BIT_ERROR ,
    /* magical */
    RET_BUFFER_OVERRUN = ((unsigned int)(1)) << 6,
    RET_PARITY_ERROR   = ((unsigned int)(1)) << 7,   // 0x80
    RET_FIFO_OVERRUN   = ((unsigned int)(1)) << 8
}eRetValue;


typedef enum T_eFRAME_TYPE
{
    /*115200 */
    FRAME_CDE_DGT = 0,
    FRAME_DIAG_REQ,
    FRAME_DIAG_REP,
    FRAME_INFO_TACTILE,
    FRAME_ETAT_DSGN,
    FRAME_EVT_DEFAULT,
    FRAME_REQ_ERL,
    FRAME_REP_ERL,
    FRAME_SLEEP,
    /*500000 */
    FRAME_CMDE_DGT,
    FRAME_ETAT_DGT,
    FRAME_TEST_MASTER_READ,
    FRAME_TEST_MASTER_WRITE,
    FRAME_INVALID
}eFRAME_TYPE;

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
MSGSCH_INIT,
MSGSCH_INVALID
}eMSGSCH_STATE;

 typedef struct T_SCH_ERRORS
 {
    __u32 SlotCounterErrors           : ERROR_BITFIELD_SIZE;
    __u32 SlotVlowErrors              : ERROR_BITFIELD_SIZE;
    __u32 UnknownFrameTypeError       : ERROR_BITFIELD_SIZE;
    __u32 HeaderFrameErr              : ERROR_BITFIELD_SIZE;
    __u32 SendToClientErr             : ERROR_BITFIELD_SIZE;
    __u32 ReadFrameErr                : ERROR_BITFIELD_SIZE;
    __u32 WriteFrameErr               : ERROR_BITFIELD_SIZE;
    __u32 SlotTimeoutErrors           : ERROR_BITFIELD_SIZE;
    __u32 UartSendErrors              : ERROR_BITFIELD_SIZE;
    __u32 CRCCheckErrors              : ERROR_BITFIELD_SIZE;
    __u32 InfTactRespErrCount         : ERROR_BITFIELD_SIZE;
    __u32 UartRecieveErrorOverrun     : ERROR_BITFIELD_SIZE;
    __u32 UartRecieveErrorParity      : ERROR_BITFIELD_SIZE;
    __u32 UartRecieveErrorFRM         : ERROR_BITFIELD_SIZE;
    __u32 UartRecieveErrorFifoOverrun : ERROR_BITFIELD_SIZE;
    __u32 UartRecieveErrorTimeout     : ERROR_BITFIELD_SIZE;
    __u32 critical                    : ERROR_BITFIELD_SIZE;
} SCH_ERRORS;

typedef enum T_eSCH_ERRORS
{
    SlotCounterErrors = 0,
    SlotVlowErrors,
    UnknownFrameTypeError,
    HeaderFrameErr,
    SendToClientErr,
    ReadFrameErr,
    WriteFrameErr,
    SlotTimeoutErrors,
    UartSendErrors,
    CRCCheckErrors,
    InfTactRespErrCount,
    UartRecieveErrorOverrun,
    UartRecieveErrorParity,
    UartRecieveErrorFRM,
    UartRecieveErrorFifoOverrun,
    UartRecieveErrorTimeout,
    critical
}eSCH_ERRORS;

typedef enum T_LVDS_NETWORK_STATE
{
    LVDS_NETWORK_STATE_SLEEP   = true,
    LVDS_NETWORK_STATE_WAKEUP  = false
} LVDS_NETWORK_STATE;

typedef enum
{
    INFO_TACTILE_ERROR,
    INFO_TACTILE_OK
}INFO_TACTILE_STATE;

typedef enum T_MANAGE_TOUCHSCREEN_COMMANDS
{
    NOT_ACTIVE,
    ACTIVE,
    FAILURE
}MANAGE_TOUCHSCREEN_COMMANDS;


int        lvds_msgsch_init( void );
void       lvds_msgsch_cleanup(void );
eRetValue  StartSchManager(void);
void       StopMsgScheduler(void);
int        LVDS_MsgScheduler_thread( void* arg ); /* default message scheduling. for SOP1 only one shedule table needed */
void       GenerateDefaultScheduleMessage( void );
eRetValue  UseCustomScheduleMessage( __u8* pSpoSchTable, __u32 uiSchTableSize, __u32 uiTableRepeat );
eRetValue  ShouldReadFromDisplay( eFRAME_TYPE frameType );
eRetValue  SendHeaderFrame( eFRAME_TYPE frameType, __s32 iTimerID );
eRetValue  ReadFrameFromDisplay( eFRAME_TYPE* frameType, __s32 iTimerID );
eRetValue  RefreshWriteFrameData( eFRAME_TYPE frameType );
eRetValue  SendWriteFrame( eFRAME_TYPE frameType, __s32 iTimerID );
eRetValue  PowerIsDegradated(void);
void       CleanGarbageInUartBuffer(void);
eRetValue  CheckCRC( eFRAME_TYPE frameType );
eRetValue  CalculateCRC( eFRAME_TYPE frameType, __u32* uiCRC );
eRetValue  SendFrameFromDisplay( eFRAME_TYPE frameType );
void       GetFrameType( __u8 ucFrameID, eFRAME_TYPE* frameType );
eRetValue  CheckSlotAndGetRemainingTime( __s32 iTimerID, __s32* iRemainingTime, __u32 uiSlotMinTime );
void CheckInfoTactileRespErrorDgt(const __u8* pHelper , const unsigned char Size);
eRetValue  UartReadWasSuccessfull(int iResult, int error_flags, int iRequiredByteCount);
void       StartMessageSupervision( _Bool bVal );
_Bool      StopMessageSupervision( void );
_Bool      GetMessageSupervisionStatus( void );
void       LVDS_NetworkSleep(LVDS_NETWORK_STATE state);
void       LVDS_NetworkDisconnect(void);
void       IncrementError( eSCH_ERRORS error);
void       HandleInfoTactileErrorState(bool receivedInfoTactile);
void       FillWithIdentifierData(__u8 frameType ,char *outputBuffer, __u8 *length);
void       FillWithDummyBytes(char *buffer, __u8 length);
void       UpdateCountersAtMuxChange(unsigned char diagMuxState);

int ioctlCAbsentGet(const unsigned int * val);
int ioctlCAbsentSet(const unsigned int * val);
int ioctlGetInfoTactileStatus(const bool * val);
int ioctlPrintStatistics(void);


bool MH_GetNetworkLinkStatus(void);
bool MH_GetNetworkFirstConStatus(void);
bool MH_GetNetworkLFLTStatus(void);
bool MH_GetNetworkLCStatus(void);
eMSGSCH_STATE MH_GetMsgSchMainAction(void);


int GetSlotCounterErr(void);
int GetSlotVlowErr(void);
int UnknownFrameTypeErr(void);
int GetHeaderFrameErr(void);
int GetSendToClientErr(void);
int GetReadFrameErr(void);
int GetWriteFrameErr(void);
int GetUartSendErr(void);
int GetCrcErr(void);
int GetInfoTactileResponseErr(void);
int GetUartReceiveOverrunErr(void);
int GetUartReceiveParityErr(void);
int GetUartReceiveFrmErr(void);
int GetUartReceiveFifoOverrunErr(void);
int GetUartReceiveTimeoutErr(void);
int GetCriticalErr(void);


#endif
