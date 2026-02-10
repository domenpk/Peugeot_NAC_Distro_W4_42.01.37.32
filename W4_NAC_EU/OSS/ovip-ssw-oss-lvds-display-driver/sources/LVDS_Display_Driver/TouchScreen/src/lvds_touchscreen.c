/*
 * LVDS Driver Wave2: input core - touch screen driver
 * For more details look to LVDS_TouchScreenDriver design object.
 *
 * Copyright (c) Continental AG and subsidiaries 2015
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
 *  Date             Author                         Reason
  * 04.11.2015	     Ionut Lismanu                  Replace back INPUT_MT_DIRECT with INPUT_MT_POINTER (MRNEVSgp#8655)
 *  19.10.2015	     Lavinia Dumitru                Remove ABS_MT_PRESSURE, ABS_MT_TOUCH_MAJOR, EV_KEY events; replace INPUT_MT_POINTER with INPUT_MT_DIRECT (MRNEVSgp#7493)
 *  11.09.2015       George Apostol                 Fix tracing PRs: MRNEVSgp#6030 , MRNEVSgp#6313 , MRNEVSgp#6317; added prevValidFingers array in input_coordinates
 *  27.07.2015		 George Apostol				    Added trace instrumentation for press/release for MT with the device that received the event
 *  09.07.2015       Andrei Zanoaga                 MT feature update: (3 devices cached, 1 uncached)
 *  10.06.2015       Mihaela Carp                   SSW:LVDS:KW deviations in cw1520 delivery(MRNEVSgp#3716)
 *  19.05.2015       Andrei Zanoaga                 Intial Version for MT
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <asm/uaccess.h>
#include <linux/pci.h>
#include <linux/input.h>
#include <linux/platform_device.h>
#include <linux/timer.h>
#include <linux/time.h>

#include <linux/hrtimer.h>
#include <linux/ktime.h>

#include "lvds_touchscreen.h"
#include "lvds_trace.h"
#include "lvds_io.h"
#include "lvds_msgsch.h"
#include <linux/input/mt.h>


/* Defines */

/* touch screen time stamp unit resolution is 100us,
 * variables in ms need to be multiplied with 10 in order to have the same measurement unit
 */

#define FIFO_SIZE                               10

#define TOUCH_DELAY_CORRECTION                  0x10000U

/* TACTILE */

#define BYTE_TACTILE_COORDONNEE_X_1_LO          0U
#define BYTE_TACTILE_COORDONNEE_X_1_HI          1U
#define BYTE_TACTILE_COORDONNEE_Y_1_LO          1U
#define BYTE_TACTILE_COORDONNEE_Y_1_HI          2U

#define BYTE_TACTILE_INFO_APPUI_POS             5U
#define BYTE_TACTILE_DATATION_APPUI_POS_HI      4U
#define BYTE_TACTILE_DATATION_APPUI_POS_LO      3U
#define BYTE_TACTILE_INFO_APPUI_1               0b00000001

/* ETAT_DGT */
#define BYTE_ETATDGT_COORDONNEE_X_1_LO          0U
#define BYTE_ETATDGT_COORDONNEE_X_1_HI          1U
#define BYTE_ETATDGT_COORDONNEE_Y_1_LO          1U
#define BYTE_ETATDGT_COORDONNEE_Y_1_HI          2U

#define BYTE_ETATDGT_COORDONNEE_X_2_LO          3U
#define BYTE_ETATDGT_COORDONNEE_X_2_HI          4U
#define BYTE_ETATDGT_COORDONNEE_Y_2_LO          4U
#define BYTE_ETATDGT_COORDONNEE_Y_2_HI          5U

#define BYTE_ETATDGT_COORDONNEE_X_3_LO          6U
#define BYTE_ETATDGT_COORDONNEE_X_3_HI          7U
#define BYTE_ETATDGT_COORDONNEE_Y_3_LO          7U
#define BYTE_ETATDGT_COORDONNEE_Y_3_HI          8U

#define BYTE_ETATDGT_COORDONNEE_X_4_LO          9U
#define BYTE_ETATDGT_COORDONNEE_X_4_HI          10U
#define BYTE_ETATDGT_COORDONNEE_Y_4_LO          10U
#define BYTE_ETATDGT_COORDONNEE_Y_4_HI          11U

#define BYTE_ETATDGT_COORDONNEE_X_5_LO          12U
#define BYTE_ETATDGT_COORDONNEE_X_5_HI          13U
#define BYTE_ETATDGT_COORDONNEE_Y_5_LO          13U
#define BYTE_ETATDGT_COORDONNEE_Y_5_HI          14U



#define BYTE_ETATDGT_INFO_APPUI_POS             17U
#define BYTE_ETATDGT_DATATION_APPUI_POS_HI      16U
#define BYTE_ETATDGT_DATATION_APPUI_POS_LO      15U
#define BYTE_ETATDGT_INFO_APPUI_1               0b00000001
#define BYTE_ETATDGT_INFO_APPUI_2               0b00000010
#define BYTE_ETATDGT_INFO_APPUI_3               0b00000100
#define BYTE_ETATDGT_INFO_APPUI_4               0b00001000
#define BYTE_ETATDGT_INFO_APPUI_5               0b00010000

#define COORDONNEE_X_MASK                       0b00001111
#define COORDONNEE_Y_MASK                       0xF0U
#define TOUCH_FINGERS_MASK                      0b00000001

/* log & trace */

/* carefull: only 8 slots available ! */
#define LOG_ID_TS_COORDS                      ( LOG_START_TOUCH_SCREEN+ 0 )
#define LOG_ID_TS_NOT_SENT                    ( LOG_START_TOUCH_SCREEN+ 1 )
#define LOG_ID_TS_HANDWRITING_DEVICE_PRESS    ( LOG_START_TOUCH_SCREEN+ 2 )
#define LOG_ID_TS_LOCAL_DEVICE_PRESS          ( LOG_START_TOUCH_SCREEN+ 3 )
#define LOG_ID_TS_GLOBAL_DEVICE_PRESS         ( LOG_START_TOUCH_SCREEN+ 4 )
#define LOG_ID_TS_HANDWRITING_DEVICE_RELEASE  ( LOG_START_TOUCH_SCREEN+ 5 )
#define LOG_ID_TS_LOCAL_DEVICE_RELEASE        ( LOG_START_TOUCH_SCREEN+ 6 )
#define LOG_ID_TS_GLOBAL_DEVICE_RELEASE       ( LOG_START_TOUCH_SCREEN+ 7 )

/* end log & trace */

#define DLC_INFO_TACTILE            12U
#define DLC_ETAT_DGT                51U

#define ARRAY_POS_X                 0U
#define ARRAY_POS_Y                 1U
#define ARRAY_POS_TOUCH_TYPE        2U
#define ARRAY_POS_TIMESTAMP         3U


#define NULL_PTR                    0U
#define ASSIGNED_PTR(x)             (NULL_PTR != (x))
#define MAKE_WORD(hi, lo)           ((int) (((hi) << 8U) | (lo)))


#define IS_COORD_VALID(C)           ((manageTouchScreenCommands == ACTIVE) && (atomic_read(& lvdsMessageTable.lvdsmsg_etat_dsgn.iState) != DEFECT_ON_VIDEO_OR_TOUCH) && ((C) != COORD_NOT_AVAILABLE) && ((C) != COORD_INVALID))

typedef enum {
    TCH_EVENT_RELEASE  = 0,     /*!< Touchscreen release event */
    TCH_EVENT_PRESS    = 1      /*!< Touchscreen press event   */
} TCH_EVENT;

typedef struct T_info_tactile {
    signed int      timestamp;                       /*!< Time when event was generated on device */
    TCH_EVENT       touchEvent[TOUCH_FINGERS];             /*!< Touch state (press/release)             */
    unsigned short  rawX[TOUCH_FINGERS];             /*!< Raw X coordinate value                  */
    unsigned short  rawY[TOUCH_FINGERS];             /*!< Raw Y coordinate value                  */
} info_tactile;

typedef struct  T_coordinates {
    unsigned short VALID_X_COORDINATES[TOUCH_FINGERS];
    unsigned short VALID_Y_COORDINATES[TOUCH_FINGERS];
    unsigned short LAST_VALID_X_COORDINATES[TOUCH_FINGERS];
    unsigned short LAST_VALID_Y_COORDINATES[TOUCH_FINGERS];
    unsigned char  validFingers[TOUCH_FINGERS];
    unsigned char  prevValidFingers[TOUCH_FINGERS];
    unsigned char  validFingersNum;
} input_coordinates;

static input_coordinates FIFO_TOUCH_CACHE[FIFO_SIZE];
static unsigned int FIFO_head = 0,FIFO_tail = 0;
static signed int   FIFO_len  = 0;

#define  FIFO_reset() (do{FIFO_head =0;FIFO_tail =0;}while(0))

/**
 * @brief       Push received input_coordinates message into a dedicated FIFO.
 * @param[in]   buffer to pointer input_coordinates structure
 * @param[out]  none
 */
inline void FIFO_write(const input_coordinates* newTouch)
{
    if ( FIFO_SIZE == FIFO_head )
    {
    	FIFO_head = 0;
   	}
    if ( FIFO_SIZE == FIFO_tail )     
    {
    	FIFO_tail = 0;
    }
    if ( (FIFO_head == FIFO_tail) && (FIFO_len > 0) )     
    {
    	FIFO_tail++;
   	}
    FIFO_TOUCH_CACHE[FIFO_head++] =   *newTouch;
    if ( FIFO_len < FIFO_SIZE )       
    {
    	FIFO_len ++;
    }
}

/**
 * @brief       Pop received input_coordinates message from a dedicated FIFO.
 * @param[in]   buffer to pointer input_coordinates structure
 * @param[out]  none
 */
inline bool FIFO_read(input_coordinates* firstTouch )
{
	if ( 0 == FIFO_len )            
    {
    	return false; /* cannot pop */
    }
    if ( FIFO_len > 0 )             
    {
    	FIFO_len--;
    }
    if ( FIFO_tail >= FIFO_SIZE )   
    {
    	FIFO_tail = 0;
    }
    *firstTouch = FIFO_TOUCH_CACHE[FIFO_tail++];
    return true;
}

/**
 * @brief       checks if the input_coordinates fifo is full
 */

#define FIFO_full()     ( FIFO_len == FIFO_SIZE )

/* Global variables */

extern LVDS_MESSAGES               lvdsMessageTable ;
extern MANAGE_TOUCHSCREEN_COMMANDS manageTouchScreenCommands;

unsigned int    DeltaPressRelease  =  0U;       /* extern variable */ // TODO: for compatibility reasons. to be removed in wave2
unsigned char   HandwritingEnabled = false;

struct input_dev*           local_gestures_device    = NULL_PTR;     /* cat II  */
struct input_dev*           global_gestures_device   = NULL_PTR;     /* cat I   */
struct input_dev*           handwriting_device       = NULL_PTR;     /* cat III */

static unsigned int gTraceBuffer[4] = {COORD_NOT_AVAILABLE,COORD_NOT_AVAILABLE, 0, 0};
#define MAKE_TRACE(P1,P2,P3,P4) do { gTraceBuffer[0] = (P1);  gTraceBuffer[1] = (P2); gTraceBuffer[2] = (P3); gTraceBuffer[3] = (P4); }while(0)

static void decode_buffer( const unsigned char* buffer, info_tactile* tactile, unsigned char BufferSize );
static void validateCoordinates(const info_tactile* tactile, input_coordinates* coordinates);

#define TOUCH_DEVICE( p2, p3) ( ((p3) > 0) ? global_gestures_device : local_gestures_device ) // at least one global in analyze Q

/* Prototypes */

/**
 * Decodes received INFO_TACTILE message into a dedicated structure.
 *
 * @param[in] buffer
 */

#ifdef __TOUCH_DEBUG_ENABLED__
static signed int getTouchTimeStamp(info_tactile tactile, unsigned short* localPressDelta, unsigned short* dispPressDelta)
{
static TCH_EVENT lastTouchEvent = TCH_EVENT_PRESS;
static unsigned short dgtPressStartTime = 0;
static struct timespec     ts;
static signed int localPressStartTime = 0;
int iRet = 1;
if ( tactile.touchEvent[0] != lastTouchEvent)
{
    if (tactile.touchEvent[0] == TCH_EVENT_PRESS)
    {
        getnstimeofday(&ts);
        localPressStartTime =    TS_MILI(ts.tv_sec,ts.tv_nsec);
        dgtPressStartTime =      tactile.timestamp;

        if (NULL != localPressDelta)
        {
            *localPressDelta = 0;
        }
        if (NULL != dispPressDelta)
        {
            *dispPressDelta = 0;
        }
    }

    if (tactile.touchEvent[0] == TCH_EVENT_RELEASE)
    {

        getnstimeofday(&ts);
        if (NULL != localPressDelta)
        {
            *localPressDelta = TS_MILI(ts.tv_sec,ts.tv_nsec) - localPressStartTime;
        }
        if (NULL != dispPressDelta)
        {
            *dispPressDelta = (((unsigned short)tactile.timestamp - dgtPressStartTime) & 0x0000FFFF)/10;
        }
        MAKE_TRACE(TS_MILI(ts.tv_sec,ts.tv_nsec) - localPressStartTime,(((unsigned short)tactile.timestamp - dgtPressStartTime) & 0x0000FFFF)/10, 0,0 );
        LVDS_TRACE(LOG_ID_TS_HANDWRITING_DEVICE_PRESS, LOG_DEBUG(LOG_ID_TS_HANDWRITING_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
    }
    lastTouchEvent = tactile.touchEvent[0];
}
else
{
    iRet = 0;
}
return iRet;
}
#endif

/**
 * @brief       Decodes received INFO_TACTILE message into a dedicated structure.
 * @param[in]   buffer buffer to be decoded
 * @param[out]  tactile InfoTactile
 */
static void decode_buffer( const unsigned char* buffer, info_tactile* tactile, unsigned char BufferSize )
{
    /* single touch */
    if (BufferSize == DLC_INFO_TACTILE)
    {
        tactile->touchEvent[0] = (buffer[BYTE_TACTILE_INFO_APPUI_POS] & BYTE_TACTILE_INFO_APPUI_1);
        tactile->rawX[0]      =  ((buffer[BYTE_TACTILE_COORDONNEE_X_1_LO] ) | ( (buffer[BYTE_TACTILE_COORDONNEE_X_1_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[0]      =  (((buffer[BYTE_TACTILE_COORDONNEE_Y_1_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_TACTILE_COORDONNEE_Y_1_HI] << 4));          // 12 bytes resolution 2.4 to 3.7
        tactile->timestamp = MAKE_WORD( buffer[BYTE_TACTILE_DATATION_APPUI_POS_HI], buffer[BYTE_TACTILE_DATATION_APPUI_POS_LO]);
    }
    else if (BufferSize == DLC_ETAT_DGT)
    {
        tactile->touchEvent[0] = !!(buffer[BYTE_ETATDGT_INFO_APPUI_POS] & BYTE_ETATDGT_INFO_APPUI_1);
        tactile->touchEvent[1] = !!(buffer[BYTE_ETATDGT_INFO_APPUI_POS] & BYTE_ETATDGT_INFO_APPUI_2);
        tactile->touchEvent[2] = !!(buffer[BYTE_ETATDGT_INFO_APPUI_POS] & BYTE_ETATDGT_INFO_APPUI_3);
        tactile->touchEvent[3] = !!(buffer[BYTE_ETATDGT_INFO_APPUI_POS] & BYTE_ETATDGT_INFO_APPUI_4);
        tactile->touchEvent[4] = !!(buffer[BYTE_ETATDGT_INFO_APPUI_POS] & BYTE_ETATDGT_INFO_APPUI_5);



        tactile->rawX[0]      =  ((buffer[BYTE_ETATDGT_COORDONNEE_X_1_LO] ) | ( (buffer[BYTE_ETATDGT_COORDONNEE_X_1_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[0]      =  (((buffer[BYTE_ETATDGT_COORDONNEE_Y_1_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_ETATDGT_COORDONNEE_Y_1_HI] << 4));         // 12 bytes resolution 2.4 to 3.7


        tactile->rawX[1]      =  ((buffer[BYTE_ETATDGT_COORDONNEE_X_2_LO] ) | ( (buffer[BYTE_ETATDGT_COORDONNEE_X_2_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[1]      =  (((buffer[BYTE_ETATDGT_COORDONNEE_Y_2_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_ETATDGT_COORDONNEE_Y_2_HI] << 4));         // 12 bytes resolution 2.4 to 3.7

        tactile->rawX[2]      =  ((buffer[BYTE_ETATDGT_COORDONNEE_X_3_LO] ) | ( (buffer[BYTE_ETATDGT_COORDONNEE_X_3_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[2]      =  (((buffer[BYTE_ETATDGT_COORDONNEE_Y_3_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_ETATDGT_COORDONNEE_Y_3_HI] << 4));         // 12 bytes resolution 2.4 to 3.7

        tactile->rawX[3]      =  ((buffer[BYTE_ETATDGT_COORDONNEE_X_4_LO] ) | ( (buffer[BYTE_ETATDGT_COORDONNEE_X_4_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[3]      =  (((buffer[BYTE_ETATDGT_COORDONNEE_Y_4_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_ETATDGT_COORDONNEE_Y_4_HI] << 4));         // 12 bytes resolution 2.4 to 3.7

        tactile->rawX[4]      =  ((buffer[BYTE_ETATDGT_COORDONNEE_X_5_LO] ) | ( (buffer[BYTE_ETATDGT_COORDONNEE_X_5_HI] & COORDONNEE_X_MASK) << 8 ));            //12 bytes resolution 1.0 to 2.3
        tactile->rawY[4]      =  (((buffer[BYTE_ETATDGT_COORDONNEE_Y_5_LO] & COORDONNEE_Y_MASK) >> 4) | (buffer[BYTE_ETATDGT_COORDONNEE_Y_5_HI] << 4));         // 12 bytes resolution 2.4 to 3.7


        tactile->timestamp = MAKE_WORD( buffer[BYTE_ETATDGT_DATATION_APPUI_POS_HI], buffer[BYTE_ETATDGT_DATATION_APPUI_POS_LO]);
    }
    else
    {
        // could not decode buffer
    }
}

/**
 * @brief       Validates received INFO_TACTILE message and translates validated data into input_coordinates object.
 * @param[in]   buffer to a info_tactile structure
 * @param[out]  buffer to a input_coordinates structure
 */
static void validateCoordinates(const info_tactile* tactile, input_coordinates* coordinates)
{
     unsigned short fingerIdx = 0;
     coordinates->validFingersNum = 0;

     for(fingerIdx = 0; fingerIdx < TOUCH_FINGERS; fingerIdx++)
     {
        if(tactile->touchEvent[fingerIdx] == TCH_EVENT_PRESS)
        {
            if((IS_COORD_VALID(tactile->rawX[fingerIdx]) == true) && (IS_COORD_VALID(tactile->rawY[fingerIdx]) == true))
            {
             coordinates->validFingers[fingerIdx] = TCH_EVENT_PRESS;
             coordinates->validFingersNum++;

             coordinates->VALID_X_COORDINATES[fingerIdx] = tactile->rawX[fingerIdx];
             coordinates->VALID_Y_COORDINATES[fingerIdx] = tactile->rawY[fingerIdx];

             coordinates->LAST_VALID_X_COORDINATES[fingerIdx] = tactile->rawX[fingerIdx];
             coordinates->LAST_VALID_Y_COORDINATES[fingerIdx] = tactile->rawY[fingerIdx];
            }
            else if ((IS_COORD_VALID(tactile->rawX[fingerIdx]) == true) && (IS_COORD_VALID(tactile->rawY[fingerIdx]) == false))
            {
             coordinates->validFingers[fingerIdx] = TCH_EVENT_PRESS;
             coordinates->validFingersNum++;

             coordinates->VALID_X_COORDINATES[fingerIdx] = tactile->rawX[fingerIdx];
             coordinates->VALID_Y_COORDINATES[fingerIdx] = coordinates->LAST_VALID_Y_COORDINATES[fingerIdx];

             coordinates->LAST_VALID_X_COORDINATES[fingerIdx] = tactile->rawX[fingerIdx];

            }
            else if((IS_COORD_VALID(tactile->rawX[fingerIdx]) == false) && (IS_COORD_VALID(tactile->rawY[fingerIdx]) == true))
            {
             coordinates->validFingers[fingerIdx] = TCH_EVENT_PRESS;
             coordinates->validFingersNum++;

             coordinates->VALID_X_COORDINATES[fingerIdx] = coordinates->LAST_VALID_X_COORDINATES[fingerIdx];
             coordinates->VALID_Y_COORDINATES[fingerIdx] = tactile->rawY[fingerIdx];

             coordinates->LAST_VALID_Y_COORDINATES[fingerIdx] = tactile->rawY[fingerIdx];
            }
            else if((IS_COORD_VALID(tactile->rawX[fingerIdx]) == false) && (IS_COORD_VALID(tactile->rawY[fingerIdx]) == false))
            {
             coordinates->validFingers[fingerIdx] = TCH_EVENT_RELEASE;    /* finger is not pressed because both coords are invalid */
             /* do not increment press fingers */
             coordinates->VALID_X_COORDINATES[fingerIdx] = coordinates->LAST_VALID_X_COORDINATES[fingerIdx];
             coordinates->VALID_Y_COORDINATES[fingerIdx] = coordinates->LAST_VALID_Y_COORDINATES[fingerIdx];
            }

        }
        else /* Finger is released */
        {
                coordinates->validFingers[fingerIdx] = TCH_EVENT_RELEASE;
        }
     }
     /* for a PRESS gesture update prevValidFingers and set coords to NOT_AVAILABLE for RELEASE fingers */
     if (coordinates->validFingersNum > 0)
     {
         for (fingerIdx = 0; fingerIdx < TOUCH_FINGERS; fingerIdx++)
         {
             coordinates->prevValidFingers[fingerIdx] = coordinates->validFingers[fingerIdx];
             if (coordinates->validFingers[fingerIdx] == TCH_EVENT_RELEASE)
             {
                 coordinates->VALID_X_COORDINATES[fingerIdx] = COORD_NOT_AVAILABLE;
                 coordinates->VALID_Y_COORDINATES[fingerIdx] = COORD_NOT_AVAILABLE;
             }
         }
     }
}


/**
 * @brief Receives an input from LVDS message INFO_TACTILE. The message is decoded by
 *        the touchscreen driver.
 *
 *        \nNo error is reported if anything goes wrong inside the touchscreen driver.
 *
 * @param[in]  buffer   message
 * @return     none
 */
void SendCoordsToKernelInputCore( const unsigned char* buffer, const unsigned char bufferSize )
{
	signed int iSlot = 0, iValidFingers=0;
	
	static bool allowed_press_handwriting_device     = true;
	static bool allowed_press_local_device           = true;
	static bool allowed_press_global_device          = true;
	static bool print_raw_release                    = false;

    if (ASSIGNED_PTR(buffer))
    {
        static info_tactile tactile;
        static input_coordinates input_tactile = {{COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE},
                                                  {COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE},
                                                  {COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE},
                                                  {COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE, COORD_NOT_AVAILABLE},
                                                  {TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE},
                                                  {TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE, TCH_EVENT_RELEASE},
                                                  0
                                                 };
        static input_coordinates input_tactile_from_FIFO;

        /* data format in interface with the LVDS driver */
        decode_buffer(buffer, &tactile, bufferSize);

        if (atomic_read(& lvdsMessageTable.lvdsmsg_etat_dsgn.iState) == DEFECT_ON_VIDEO_OR_TOUCH)
        {
            /*  don't forward to inputcore */
            MAKE_TRACE(tactile.rawX[0] << 16 | tactile.rawY[0],tactile.rawX[1] << 16 | tactile.rawY[1], tactile.rawX[2] << 16 | tactile.rawY[2], tactile.touchEvent[0] << 16 | tactile.touchEvent[1] << 12 | tactile.touchEvent[2] << 8 | tactile.touchEvent[3] << 4 | tactile.touchEvent[4]);
            LVDS_TRACE(LOG_ID_TS_NOT_SENT, LOG_WARNING(LOG_ID_TS_NOT_SENT),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
        }
        else
        {
            static unsigned int FIFOcurrentReleases = 0; /* keeps the number of RELEASES in the FIFO*/

            static unsigned short no_p2=0,no_p3 = 0;
            static bool device_locked = false;

            static struct input_dev* choosenInputDev   = NULL_PTR;

            #ifdef __TOUCH_DEBUG_ENABLED__
            getTouchTimeStamp(tactile,NULL,NULL);
            #endif

            /* print raw coordines only for PRESS tactile or for first RELEASE after press */
            if ((tactile.touchEvent[0] == TCH_EVENT_PRESS) || (tactile.touchEvent[1] == TCH_EVENT_PRESS) || (tactile.touchEvent[2] == TCH_EVENT_PRESS) || (tactile.touchEvent[3] == TCH_EVENT_PRESS) || (tactile.touchEvent[4] == TCH_EVENT_PRESS))
            {
                /* print raw coordinates on 5 integers and PRESS/RELEASE on 6th integer*/
                MAKE_TRACE(tactile.rawX[0] << 16 | tactile.rawY[0], tactile.rawX[1] << 16 | tactile.rawY[1], tactile.rawX[2] << 16 | tactile.rawY[2], tactile.rawX[3] << 16 | tactile.rawY[3]);
                LVDS_TRACE(LOG_ID_TS_COORDS, LOG_DEBUG_OF(LOG_ID_TS_COORDS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                MAKE_TRACE(tactile.rawX[4] << 16 | tactile.rawY[4], tactile.touchEvent[0] << 16 | tactile.touchEvent[1] << 12 | tactile.touchEvent[2] << 8 | tactile.touchEvent[3] << 4 | tactile.touchEvent[4], 0, 0);
                LVDS_TRACE(LOG_ID_TS_COORDS, LOG_DEBUG_OF(LOG_ID_TS_COORDS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                print_raw_release = true;
            }
            else if (print_raw_release == true)
            {
                MAKE_TRACE(tactile.rawX[0] << 16 | tactile.rawY[0], tactile.rawX[1] << 16 | tactile.rawY[1], tactile.rawX[2] << 16 | tactile.rawY[2], tactile.rawX[3] << 16 | tactile.rawY[3]);
                LVDS_TRACE(LOG_ID_TS_COORDS, LOG_DEBUG_OF(LOG_ID_TS_COORDS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                MAKE_TRACE(tactile.rawX[4] << 16 | tactile.rawY[4], tactile.touchEvent[0] << 16 | tactile.touchEvent[1] << 12 | tactile.touchEvent[2] << 8 | tactile.touchEvent[3] << 4 | tactile.touchEvent[4], 0, 0);
                LVDS_TRACE(LOG_ID_TS_COORDS, LOG_DEBUG_OF(LOG_ID_TS_COORDS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                print_raw_release = false;
            }

            if ((tactile.touchEvent[0] == TCH_EVENT_RELEASE) && (tactile.touchEvent[1] == TCH_EVENT_RELEASE) && (tactile.touchEvent[2] == TCH_EVENT_RELEASE) && (tactile.touchEvent[3] == TCH_EVENT_RELEASE) && (tactile.touchEvent[4] == TCH_EVENT_RELEASE))
            {
                if(FIFOcurrentReleases < FIFO_SIZE)
                {
                    FIFOcurrentReleases++;
                }
            }

            validateCoordinates(&tactile,&input_tactile);

            FIFO_write(&input_tactile);

            if (input_tactile.validFingersNum) /* active fingers are available. increment counters */
            {
                 (input_tactile.validFingersNum > 2) ? ((no_p3 < FIFO_SIZE) ? no_p3++ : no_p3 ) : (( no_p2 < FIFO_SIZE) ?  no_p2++ : no_p2);
            }

            /* handwriting */
            for (iSlot = 0; iSlot < TOUCH_FINGERS; iSlot++)
            {
                input_mt_slot(handwriting_device, iSlot);
                input_mt_report_slot_state(handwriting_device, MT_TOOL_FINGER, (input_tactile.validFingers[iSlot] == TCH_EVENT_PRESS) );

				if (input_tactile.validFingers[iSlot] == TCH_EVENT_PRESS)
				{
					input_report_abs(handwriting_device, ABS_MT_POSITION_X, input_tactile.VALID_X_COORDINATES[iSlot]);
					input_report_abs(handwriting_device, ABS_MT_POSITION_Y, 800 - input_tactile.VALID_Y_COORDINATES[iSlot]);
					iValidFingers++;
					/* for a first PRESS event, print HANDWRITING DEVICE PRESS on DEBUG mode */
					if (allowed_press_handwriting_device == true)
					{
						MAKE_TRACE( input_tactile.VALID_X_COORDINATES[iSlot], 800 - input_tactile.VALID_Y_COORDINATES[iSlot], 0, 0);
						LVDS_TRACE( LOG_ID_TS_HANDWRITING_DEVICE_PRESS, LOG_DEBUG(LOG_ID_TS_HANDWRITING_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
						if (iValidFingers == input_tactile.validFingersNum)
						{
							allowed_press_handwriting_device = false;
						}
					}
					/* for an intermediate PRESS event, print HANDWRITING DEVICE PRESS on DEBUG_OF mode */
					else
					{
						MAKE_TRACE( input_tactile.VALID_X_COORDINATES[iSlot], 800 - input_tactile.VALID_Y_COORDINATES[iSlot], 0, 0);
						LVDS_TRACE( LOG_ID_TS_HANDWRITING_DEVICE_PRESS, LOG_DEBUG_OF(LOG_ID_TS_HANDWRITING_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
					}					
				}
				/* if no fingers touch the screen after a gesture on handwriting device, print the HANDWRITING DEVICE RELEASE */
				else if (input_tactile.validFingersNum == 0)
				{
					/* print release on 2 rows because gTraceBuffer has size 4 and we have 5 fingers to print */
				    if (allowed_press_handwriting_device == false)
					{
				        MAKE_TRACE(input_tactile.VALID_X_COORDINATES[0] << 16 | input_tactile.VALID_Y_COORDINATES[0],input_tactile.VALID_X_COORDINATES[1] << 16 | input_tactile.VALID_Y_COORDINATES[1], input_tactile.VALID_X_COORDINATES[2] << 16 | input_tactile.VALID_Y_COORDINATES[2], input_tactile.VALID_X_COORDINATES[3] << 16 | input_tactile.VALID_Y_COORDINATES[3]);
					    LVDS_TRACE( LOG_ID_TS_HANDWRITING_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_HANDWRITING_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
					    MAKE_TRACE(input_tactile.VALID_X_COORDINATES[4] << 16 | input_tactile.VALID_Y_COORDINATES[4], 0, 0, 0);
					    LVDS_TRACE( LOG_ID_TS_HANDWRITING_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_HANDWRITING_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );

					    allowed_press_handwriting_device = true;
					}
				}
			}

            input_mt_sync_frame(handwriting_device);
            input_mt_report_finger_count(handwriting_device, iValidFingers);
            input_sync(handwriting_device);

            iValidFingers = 0;
            /* local + global */

            if (FIFO_full())
            {

                if (FIFO_read(&input_tactile_from_FIFO))
                {
                    if (input_tactile_from_FIFO.validFingersNum == 0) /* past fingers not available */
                    {
                        if ( FIFOcurrentReleases >= FIFO_SIZE) /* FIFO is full, but only with RELEASES, discard queue counters */
                        {
                            no_p2 = 0;
                            no_p3 = 0;
                            FIFOcurrentReleases = 0;

                        }
                        if (FIFOcurrentReleases > 0)
                        {
                            FIFOcurrentReleases--;
                        }
                    }
                    else /* past fingers are available. no releases */
                    {
                            FIFOcurrentReleases = 0;
                    }

                    if (device_locked == false) /* it's time to choose the device */
                    {
                        choosenInputDev = TOUCH_DEVICE(no_p2,no_p3);
                        device_locked = true;
                    }

					if ( input_tactile_from_FIFO.validFingersNum ) /* past fingers are available. decrement consumed event */
					{
						( input_tactile_from_FIFO.validFingersNum > 2) ? ((no_p3 > 0) ? no_p3-- : no_p3) : ((no_p2>0) ?  no_p2-- : no_p2);
					}
					else
					{
						device_locked = false; /* total release signaling end of gesture. new device can be choosen */
						/* after end of gesture print the LOCAL/GLOBAL DEVICE RELEASE */
						if (choosenInputDev == local_gestures_device)
						{
							if (allowed_press_local_device == false)
							{
							    MAKE_TRACE(input_tactile_from_FIFO.VALID_X_COORDINATES[0] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[0],input_tactile_from_FIFO.VALID_X_COORDINATES[1] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[1], input_tactile_from_FIFO.VALID_X_COORDINATES[2] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[2], input_tactile_from_FIFO.VALID_X_COORDINATES[3] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[3]);
								LVDS_TRACE( LOG_ID_TS_LOCAL_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_LOCAL_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
								MAKE_TRACE(input_tactile_from_FIFO.VALID_X_COORDINATES[4] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[4], 0, 0, 0);
								LVDS_TRACE( LOG_ID_TS_LOCAL_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_LOCAL_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
								allowed_press_local_device = true;
							}
						}
						else
						{
							if (allowed_press_global_device == false)
							{
							    MAKE_TRACE(input_tactile_from_FIFO.VALID_X_COORDINATES[0] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[0],input_tactile_from_FIFO.VALID_X_COORDINATES[1] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[1], input_tactile_from_FIFO.VALID_X_COORDINATES[2] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[2], input_tactile_from_FIFO.VALID_X_COORDINATES[3] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[3]);
							    LVDS_TRACE( LOG_ID_TS_GLOBAL_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_GLOBAL_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                                MAKE_TRACE(input_tactile_from_FIFO.VALID_X_COORDINATES[4] << 16 | input_tactile_from_FIFO.VALID_Y_COORDINATES[4], 0, 0, 0);
							    LVDS_TRACE( LOG_ID_TS_GLOBAL_DEVICE_RELEASE, LOG_DEBUG(LOG_ID_TS_GLOBAL_DEVICE_RELEASE),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );

							    allowed_press_global_device = true;
							}
						}
					}

                    for (iSlot = 0; iSlot < TOUCH_FINGERS; iSlot++)
                    {
                        input_mt_slot(choosenInputDev, iSlot);
                        input_mt_report_slot_state(choosenInputDev, MT_TOOL_FINGER, (input_tactile_from_FIFO.validFingers[iSlot] == TCH_EVENT_PRESS) );

						if (input_tactile_from_FIFO.validFingers[iSlot] == TCH_EVENT_PRESS)
						{
							input_report_abs(choosenInputDev, ABS_MT_POSITION_X, input_tactile_from_FIFO.VALID_X_COORDINATES[iSlot]);
							input_report_abs(choosenInputDev, ABS_MT_POSITION_Y, 800 - input_tactile_from_FIFO.VALID_Y_COORDINATES[iSlot]);
							iValidFingers++;
							if (choosenInputDev == local_gestures_device)
							{
								/* for a first PRESS event, print LOCAL DEVICE PRESS on DEBUG mode */
								if (allowed_press_local_device == true)
								{
									MAKE_TRACE( input_tactile_from_FIFO.VALID_X_COORDINATES[iSlot], 800 - input_tactile_from_FIFO.VALID_Y_COORDINATES[iSlot], 0, 0);
									LVDS_TRACE( LOG_ID_TS_LOCAL_DEVICE_PRESS, LOG_DEBUG(LOG_ID_TS_LOCAL_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
									if (iValidFingers == input_tactile_from_FIFO.validFingersNum)
									{
										allowed_press_local_device = false;
									}
								}
								/* for an intermediate PRESS event, print LOCAL DEVICE PRESS on DEBUG_OF mode */
								else
								{
									MAKE_TRACE( input_tactile_from_FIFO.VALID_X_COORDINATES[iSlot], 800 - input_tactile_from_FIFO.VALID_Y_COORDINATES[iSlot], 0, 0);
									LVDS_TRACE( LOG_ID_TS_LOCAL_DEVICE_PRESS, LOG_DEBUG_OF(LOG_ID_TS_LOCAL_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
								}
							}
							else
							{
								/* for a first PRESS event, print GLOBAL DEVICE PRESS on DEBUG mode */
								if (allowed_press_global_device == true)
								{
									MAKE_TRACE( input_tactile_from_FIFO.VALID_X_COORDINATES[iSlot], 800 - input_tactile_from_FIFO.VALID_Y_COORDINATES[iSlot], 0, 0);
									LVDS_TRACE( LOG_ID_TS_GLOBAL_DEVICE_PRESS, LOG_DEBUG(LOG_ID_TS_GLOBAL_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
									if (iValidFingers == input_tactile_from_FIFO.validFingersNum)
									{
										allowed_press_global_device = false;
									}
								}
								/* for an intermediate PRESS event, print GLOBAL DEVICE PRESS on DEBUG_OF mode */
								else
								{
									MAKE_TRACE( input_tactile_from_FIFO.VALID_X_COORDINATES[iSlot], 800 - input_tactile_from_FIFO.VALID_Y_COORDINATES[iSlot], 0, 0);
									LVDS_TRACE( LOG_ID_TS_GLOBAL_DEVICE_PRESS, LOG_DEBUG_OF(LOG_ID_TS_GLOBAL_DEVICE_PRESS),gTraceBuffer,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
								}
							}
						}
					}

                    input_mt_sync_frame(choosenInputDev);
                    input_mt_report_finger_count(choosenInputDev, iValidFingers);
                    input_sync(choosenInputDev);
                }
            }
        }
    }
}



/* Driver init */
/**
 * @brief  Initialize the touchscreen driver module.
 * @param  none
 * @return less than 0 on error, LVDS_TCH_ERR_ALLOCATE - failed to allocate device,
 *         LVDS_TCH_ERR_REGISTER  - failed to register device
 */
int lvds_touchscreen_init( void )
{
    int i = 0;
	int retval = LVDS_TCH_ERR_UNKNOWN;

    /* Allocate an input device data structure */
    local_gestures_device = input_allocate_device();
    global_gestures_device = input_allocate_device();
    handwriting_device = input_allocate_device();

    /* Check if the devices were allocated correctly, exit on first error */
    for (i = 1; (i <= 3) && (retval != LVDS_TCH_ERR_ALLOCATE) && (retval != LVDS_TCH_ERR_REGISTER); i++)
    {
    	switch(i)
    	{
    		case 1:
    			if (NULL_PTR == local_gestures_device)    /* Failed to allocate device */
    			{
    				retval = LVDS_TCH_ERR_ALLOCATE;
    			}
    			else /* init local gestures */
    			{

    				set_bit(EV_SYN, local_gestures_device->evbit);
    				set_bit(EV_ABS, local_gestures_device->evbit);
    				set_bit(BTN_TOUCH, local_gestures_device->keybit);

    				input_set_abs_params(local_gestures_device, ABS_MT_POSITION_X, 0, (COORD_NOT_AVAILABLE-1), 0, 0);
    				input_set_abs_params(local_gestures_device, ABS_MT_POSITION_Y, 0, (COORD_NOT_AVAILABLE-1), 0, 0);

    				retval = input_mt_init_slots(local_gestures_device, 5, INPUT_MT_POINTER | INPUT_MT_DROP_UNUSED);

    				/*set device name */
    				local_gestures_device->name = "Continental Local Gestures";

    				/* Register with the input subsystem */
    				if (0 != input_register_device(local_gestures_device))
    				{
    					/* Use input_free_device to free devices that have not been registered; */
    					input_free_device(local_gestures_device);
    					local_gestures_device = NULL_PTR; /* device freed - not allowed to use it anymore */
    					retval = LVDS_TCH_ERR_REGISTER;
    				}
    				else
    				{
    					retval |= 0;
    				}
    			}
    			break;
    			
    		case 2:
    			if (NULL_PTR == global_gestures_device)    /* Failed to allocate device */
    			{
    				retval = LVDS_TCH_ERR_ALLOCATE;
    			}
    			else
    			{
    				set_bit(EV_SYN, global_gestures_device->evbit);
    				set_bit(EV_ABS, global_gestures_device->evbit);
    				set_bit(BTN_TOUCH, global_gestures_device->keybit);

    				input_set_abs_params(global_gestures_device, ABS_MT_POSITION_X, 0, (COORD_NOT_AVAILABLE-1), 0, 0);
    				input_set_abs_params(global_gestures_device, ABS_MT_POSITION_Y, 0, (COORD_NOT_AVAILABLE-1), 0, 0);

    				retval = input_mt_init_slots(global_gestures_device, 5, INPUT_MT_POINTER | INPUT_MT_DROP_UNUSED);

    				/*set device name */
    				global_gestures_device->name = "Continental Global Gestures";

    				/* Register with the input subsystem */
    				if (0 != input_register_device(global_gestures_device))
    				{
    					/* Use input_free_device to free devices that have not been registered; */
    					input_free_device(global_gestures_device);
    					global_gestures_device = NULL_PTR; /* device freed - not allowed to use it anymore */
    					retval = LVDS_TCH_ERR_REGISTER;
    				}
    				else
    				{
    					retval |= 0;
    				}
    			}
    			break;
    			
    		case 3:
    			if (NULL_PTR == handwriting_device)    /* Failed to allocate device */
    			{
    				retval = LVDS_TCH_ERR_ALLOCATE;
    			}
    			else
    			{
    				set_bit(EV_SYN, handwriting_device->evbit);
    				set_bit(EV_ABS, handwriting_device->evbit);
    				set_bit(BTN_TOUCH, handwriting_device->keybit);

    				input_set_abs_params(handwriting_device, ABS_MT_POSITION_X, 0, (COORD_NOT_AVAILABLE-1), 0, 0);
    				input_set_abs_params(handwriting_device, ABS_MT_POSITION_Y, 0, (COORD_NOT_AVAILABLE-1), 0, 0);

    				retval = input_mt_init_slots(handwriting_device, 5, INPUT_MT_POINTER | INPUT_MT_DROP_UNUSED);

    				/*set device name */
    				handwriting_device->name = "Continental Handwriting";

    				/* Register with the input subsystem */
    				if (0 != input_register_device(handwriting_device))
    				{
    					/* Use input_free_device to free devices that have not been registered; */
    					input_free_device(handwriting_device);
    					handwriting_device = NULL_PTR; /* device freed - not allowed to use it anymore */
    					retval = LVDS_TCH_ERR_REGISTER;
    				}
    				else
    				{
    					retval |= 0;
    				}
    			}	 	
    			break;
    		
			default: 
    			break;
    	}
    }  

    return retval;
}

/* Driver Exit */
/**
 * @brief   Cleanup resources used by the touchscreen driver module.
 * @param   none
 * @return  none
 */
void lvds_touchscreen_cleanup( void )
{
    if ( NULL_PTR != local_gestures_device )              /* Device allocated and registered  */
    {
        /* Unregister from the input subsytem */
        /* input_unregister_device should be used for already registered devices. */
        input_unregister_device(local_gestures_device);
    }

    if ( NULL_PTR != global_gestures_device )
    {
        input_unregister_device(global_gestures_device);
    }

    if ( NULL_PTR != handwriting_device )
    {
         input_unregister_device(handwriting_device);
    }
}


