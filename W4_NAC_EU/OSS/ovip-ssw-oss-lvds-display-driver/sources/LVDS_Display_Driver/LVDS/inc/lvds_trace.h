/*
 *  LVDS Driver Wave2_5: Log & Trace
 *
 *  interface for LVDS driver tracing interface to user L&T
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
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
 *   Date            Author                Reason
 *  04.06.2015       Olivia Popa           LVTR timestamp  not to be influenced by System Time
 *  17.02.2015       Ionut Lismanu         Modified LVDS_TRACE macro to not print in interrupt context (OvipRbt#28209)
 *  31.10.2014       Ionut Lismanu         Added new log id for IOCTL tests ( OvipRbt#22466 )
 *  28.07.2014       Alexandru OANA        Splitted logging ID ranges
 *  19.12.2013       Andrei Zanoaga        added new makelog function, corrected mask for ID.
 *  13.08.2013       Andrei Zanoaga        filtering improvements
 *  05.08.2013       Andrei Zanoaga        Addes support for ASCII, BigEndian. Define IDs Ranges.
 *  17.04.2013       Andrei Zanoaga        First version
 */

#ifndef LVDS_TRACE_H
#define LVDS_TRACE_H

/* IDs Usage:
000   -040           LVDS Msg Scheduler
040   -050           Serial Link
050   -060           Uart Driver
060   -070           LVDS-IO
070   -110           LVDS Segmented Message Scheduler
110   -127           LVDS Touch Screen
128   -150(max)      LVDS Gateway
*/
#include <linux/hardirq.h>

#define LVTR_INVALID_FILTER_POSITION    -1
#define MAX_NO_LVTR_FILTERS             6


#define LOG_START_MSGSCH                        0
#define LOG_START_SERLNK                        40
#define LOG_START_MX6UART_DRV                   50
#define LOG_START_LVDS_IO                       60
#define LOG_START_LVDS_IO_TEST                  72
#define LOG_START_SGM_MSG                       75
#define LOG_START_TOUCH_SCREEN                  110
#define LOG_START_GATEWAY                       128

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

#define LOG_BIG_ENDIAN_MASK                 0x0FU
#define LOG_ASCII_MASK                      0xF0U

/*  *** log config *** */

#define LOG_GET_LEVEL_MIN                   0xFU
#define LOG_GET_LEVEL_MAX                   0xEU
#define LOG_GET_USE_STATIC_ARRAY            0xFFU
#define LOG_GET_USE_RING_BUFFER             0xFFFU


/* MACRO */

#define LOG_LEVEL_RESERVED              0
#define LOG_LEVEL_DEBUG_OVERFLOW        256
#define LOG_LEVEL_DEBUG                 512
#define LOG_LEVEL_WARNING               2048
#define LOG_LEVEL_ERROR                 8192
#define MAX_LT_SIZE                     (unsigned int)(ENTRY_MAX_DATA_SIZE* sizeof(unsigned int))

/* Values are mapped to those from DLT library */
#define LOG_LEVEL_DLT_ERROR             0x02U /* LOG_ERROR will be printed as DLT_LOG_ERROR  */
#define LOG_LEVEL_DLT_WARN              0x03U /* LOG_WARNING will be printed as DLT_LOG_WARN */
#define LOG_LEVEL_DLT_INFO              0x04U /* LOG_DEBUG will be printed as DLT_LOG_INFO */
#define LOG_LEVEL_DLT_VERBOSE           0x06U /* LOG_DEBUG_OF will be printed as DLT_LOG_VERBOSE */


#define ENTRY_COUNTER_OFFSET             1
#define LOG_ARRAY_TOUCH                 (unsigned int)(1U << 31U)
#define LOG_ARRAY_TOUCH_INV             (unsigned int)(~(LOG_ARRAY_TOUCH))
/* globals */
/* End of Public content: user mode */

int     LVDS_TRACE_Install(void);
void    LVDS_TRACE_Remove(void);
int     LVDS_TRACE_ErrorArray(unsigned int uiTimeStamp,unsigned int localID,const unsigned int* localData, unsigned int uiDataSize,unsigned int uiOptions);
int     LVDS_AddRingBufferEntry(unsigned int uiTimeStamp,unsigned int localID, int filter, const unsigned int* localData, unsigned int uiDataSize,unsigned int options);
int     ioctlGetErrorArray(void* pParam);
int     ioctlGetErrorArrayLogFailure(const unsigned int* plostTraces);
int     ioctlActivateTraceModule(const unsigned int* pLevel);
int     ioctlGetRingBufferBytes(void *pParam);/* param is a buffer an array entry */
int     ioctlClearRingBuffer(const unsigned int* ringSize);
int     LVDS_TRACE_getValue(unsigned int value, int pos);
void    LVDS_TRACE_refreshCurrentFilter(unsigned int pos);
void    LVDS_lock_trace(void);
void    LVDS_unlock_trace(void);
unsigned int * LVDS_getFilters(void);
unsigned int LVDS_getNumberOfActiveFilters(void);
void    LVDS_setNumberOfActiveFilters(unsigned int no);
unsigned int getLogLevel(int filter);


#define  LOG_SIZEOF_ASCII(LEN)              (( ( (LEN) > 0x0F) ? ( 0x0F) : (LEN) ) << 4)
#define  LOG_SIZEOF_BIGENDIAN(LEN)          ( ( (LEN) > 0x0F) ? ( 0x0F) : (LEN) )

#define  LOG_DEBUG_OF(X) ( (X) + LOG_LEVEL_DEBUG_OVERFLOW)
#define  LOG_DEBUG(X) ( (X) + LOG_LEVEL_DEBUG)
#define  LOG_WARNING(X) ( (X) + LOG_LEVEL_WARNING)
#define  LOG_ERROR(X) ( (X) + LOG_LEVEL_ERROR)

#define     LOG_MAX(LEN) ( (LEN) < (MAX_LT_SIZE) ? (LEN) : (MAX_LT_SIZE) )
#define     TS_MILI(SECONDS,NANOSECONDS) (((SECONDS) * 1000) + ((NANOSECONDS) / 1000000))

#ifdef MODULE_TEST
#define LVDS_TRACE(ID,FILTER,POINTER,SIZE,OPTIONS) do { } while(0)
#else
#define LVDS_TRACE(ID,FILTER,POINTER,SIZE,OPTIONS) do { \
       int gCurrentFilterIndex = 0;\
       if(in_interrupt())\
       {\
          break;\
       }\
       LVDS_lock_trace();\
    for(gCurrentFilterIndex = 0; gCurrentFilterIndex < LVDS_getNumberOfActiveFilters(); gCurrentFilterIndex++) \
        {\
        struct timespec     ts;\
         if((FILTER <= LVDS_TRACE_getValue(LOG_GET_LEVEL_MIN, gCurrentFilterIndex)) || (FILTER >= LVDS_TRACE_getValue(LOG_GET_LEVEL_MAX, gCurrentFilterIndex)))\
            {\
                continue;\
            }\
            getrawmonotonic(&ts);\
            if(LVDS_TRACE_getValue(LOG_GET_USE_STATIC_ARRAY, LVTR_INVALID_FILTER_POSITION))\
            {\
                LVDS_TRACE_ErrorArray(TS_MILI(ts.tv_sec,ts.tv_nsec),ID,POINTER, SIZE,OPTIONS);\
            }\
            if( LVDS_TRACE_getValue(LOG_GET_USE_RING_BUFFER, LVTR_INVALID_FILTER_POSITION))\
            {\
                LVDS_AddRingBufferEntry(TS_MILI(ts.tv_sec,ts.tv_nsec),ID, FILTER, POINTER, SIZE,OPTIONS);\
            }\
        }\
        LVDS_unlock_trace();\
    } while(0)
#endif

unsigned int* makeLog16_12_4(unsigned char* text,unsigned int p1);
unsigned int* makeLog16_8_8(unsigned char* text,unsigned int p1,unsigned int p2);
unsigned int* makeLog16_4_12(unsigned char* text,unsigned int p1,unsigned int p2,unsigned int p3);
unsigned int* makeLog16_FourIntegers(unsigned char* text,unsigned int p1,unsigned int p2, unsigned int p3, unsigned int p4);

#endif
