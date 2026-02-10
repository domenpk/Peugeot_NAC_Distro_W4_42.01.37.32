/*
 *  LVDS Driver Wave1_5: Input Output. Handles LVDS driver input output with services/users.
 *  For more details look to LVDS_Network_Layer design object under LVDS_IO.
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
 *  Date             Author              Reason
 *  19.11.2015       Ionut Lismanu       MRNEVSgp#9596 added debug traces for touch simulation
 *  31.08.2015		 Dan Ursache		 MRNEVSgp#5551 : [SSW][ID]Simulate invalid coordonates
 *  12.10.2014       Andrei Zanoaga      patched for kernel 3.10 (no device tree)
 *  28.11.2014       Mihaela Carp        Priority on sporadic slots (OvipRbt#25750)
 *  12.11.2014       Ionut Lismanu       Merge Touch Simulation Implementations(OvipRbt#24483)
 *  29.10.2014       Ionut Lismanu       Added new iocontrols for test purpose( OvipRbt#22466 )
 *  28.10.2014       Ionut Lismanu       takeover test functionality from lvds_io.c
 *
 */

#include <linux/errno.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <asm/param.h>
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
#include <lvds_serial_link.h>
#include "lvds_trace.h"
#include <lvds_gateway.h>
#include <linux/sort.h>
#include <linux/time.h>
#include <lvds_io_test.h>
#include <linux/input.h>
#include <linux/input/mt.h>

#define LOG_ID_IO_TEST                              ( LOG_START_LVDS_IO_TEST + 0 )
#define LOG_ID_IO_TEST_DEBOUNCE_TIME                "DebounceTime: %i"

#define LOG_ID_TOUCH_SIM                            ( LOG_START_LVDS_IO_TEST + 1 )
#define LOG_ID_TOUCH_SIM_WRONG_PARAM_MSG            "Wrong parameter "
#define LOG_ID_TOUCH_SIM_NOT_ENABLED_MSG            "Not enabled     "
#define LOG_ID_TOUCH_SIM_TOO_LONG_INPUT_MSG         "Too long input  "
#define LOG_ID_TOUCH_SIM_COPY_FAILED_MSG            "Copy failed     "
#define LOG_ID_TOUCH_SIM_WRONG_INPUT_MSG            "Invalid input   "
#define LOG_ID_TOUCH_SIM_NO_DATA_MSG                "NULL pointer    "
#define LOG_ID_TOUCH_SIM_CMD_RECEIVED               "CMD_RECEIVED: %i"
#define LOG_ID_TOUCH_SIM_INPUT_COORDS               "COORD%i  %i  %i "

/* INFO TACTILE */

#define BYTE_TACTILE_COORDONNEE_X_1_LO          0U
#define BYTE_TACTILE_COORDONNEE_X_1_HI_Y_1_LO   1U
#define BYTE_TACTILE_COORDONNEE_Y_1_HI          2U

#define BYTE_TACTILE_EVENT_TYPE                 5U
#define BYTE_TACTILE_TIMESTAMP_HI               4U
#define BYTE_TACTILE_TIMESTAMP_LO               3U


/* ETAT_DGT */
#define BYTE_ETATDGT_COORDONNEE_X_1_LO          0U
#define BYTE_ETATDGT_COORDONNEE_X_1_HI_Y_1_LO   1U
#define BYTE_ETATDGT_COORDONNEE_Y_1_HI          2U

#define BYTE_ETATDGT_COORDONNEE_X_2_LO          3U
#define BYTE_ETATDGT_COORDONNEE_X_2_HI_Y_2_LO   4U
#define BYTE_ETATDGT_COORDONNEE_Y_2_HI          5U

#define BYTE_ETATDGT_COORDONNEE_X_3_LO          6U
#define BYTE_ETATDGT_COORDONNEE_X_3_HI_Y_3_LO   7U
#define BYTE_ETATDGT_COORDONNEE_Y_3_HI          8U

#define BYTE_ETATDGT_COORDONNEE_X_4_LO          9U
#define BYTE_ETATDGT_COORDONNEE_X_4_HI_Y_4_LO  	10U
#define BYTE_ETATDGT_COORDONNEE_Y_4_HI          11U

#define BYTE_ETATDGT_COORDONNEE_X_5_LO          12U
#define BYTE_ETATDGT_COORDONNEE_X_5_HI_Y_5_LO   13U
#define BYTE_ETATDGT_COORDONNEE_Y_5_HI          14U

#define BYTE_ETATDGT_EVENT_TYPE_POS             17U
#define BYTE_ETATDGT_EVENT_TYPE_MASK			0x01

#define BYTE_ETATDGT_TIMESTAMP_HI               16U
#define BYTE_ETATDGT_TIMESTAMP_LO               15U

/* Input buffer */
#define BYTE_INPUT_COORDINATE_X_1         0U
#define BYTE_INPUT_COORDINATE_Y_1         1U
#define BYTE_INPUT_COORDINATE_X_2         2U
#define BYTE_INPUT_COORDINATE_Y_2         3U
#define BYTE_INPUT_COORDINATE_X_3         4U
#define BYTE_INPUT_COORDINATE_Y_3         5U
#define BYTE_INPUT_COORDINATE_X_4         6U
#define BYTE_INPUT_COORDINATE_Y_4         7U
#define BYTE_INPUT_COORDINATE_X_5         8U
#define BYTE_INPUT_COORDINATE_Y_5         9U
#define BYTE_INPUT_EVENT_TYPE_1           10U
#define BYTE_INPUT_EVENT_TYPE_2           11U
#define BYTE_INPUT_EVENT_TYPE_3           12U
#define BYTE_INPUT_EVENT_TYPE_4           13U
#define BYTE_INPUT_EVENT_TYPE_5           14U
#define BYTE_INPUT_TIMESTAMP			  15U

/* Data length codes */
#define DLC_INFO_TACTILE                    12U
#define DLC_ETAT_DGT                        51U
#define RETURN_SUCCESS						0U

extern unsigned int                DeltaPressRelease;
extern volatile atomic_t           gSuppressTouchRealEvents;
extern volatile int                mx6_uart_get_drv_mode;

extern struct input_dev*           local_gestures_device;     /* cat II  */
extern struct input_dev*           global_gestures_device;     /* cat I   */
extern struct input_dev*           handwriting_device;     /* cat III */

static unsigned int guTouchSimDisplayXResolution = TOUCH_SIM_DISPLAY_X_RESOLUTION;
static unsigned int guTouchSimDisplayYResolution = TOUCH_SIM_DISPLAY_Y_RESOLUTION;

static void encode_buffer( unsigned char* buffer, const unsigned int* params, unsigned int messageDlc );
static void SendSyntheticEvent(const TTouchEventData *eventData);
static void sendCoordsDirectlyToInputCore(const TTouchEventData* eventData);
static int  compareLVDSFilters(const void *lhs, const void *rhs);

static void setBit(unsigned char * byte, unsigned char bit);
static void clearBit(unsigned char * byte, unsigned char bit);

static int ioctlSetLogFilter(const unsigned int* pTraceFilter);
static int ioctlRemoveFilter(const int *filterIndex);
static int ioctlLogListFilters(void *param);

static int ioctlGetSlotCounterErr( const int* iUserAddress );
static int ioctlGetSlotVlowErr( const int* iUserAddress );
static int ioctlUnknownFrameTypeErr( const int* iUserAddress );
static int ioctlGetHeaderFrameErr( const int* iUserAddress );
static int ioctlGetSendToClientErr( const int* iUserAddress );
static int ioctlGetReadFrameErr( const int* iUserAddress );
static int ioctlGetWriteFrameErr( const int* iUserAddress );
static int ioctlGetUartSendErr( const int* iUserAddress );
static int ioctlGetCrcErr( const int* iUserAddress );
static int ioctlGetInfoTactileResponseErr( const int* iUserAddress );
static int ioctlGetUartReceiveOverrunErr( const int* iUserAddress );
static int ioctlGetUartReceiveParityErr( const int* iUserAddress );
static int ioctlGetUartReceiveFrmErr( const int* iUserAddress );
static int ioctlGetUartReceiveFifoOverrunErr( const int* iUserAddress );
static int ioctlGetUartReceiveTimeoutErr( const int* iUserAddress );
static int ioctlGetCriticalErr( const int* iUserAddress );

static int ioctlSetTouchDebounceTime(const unsigned int* userData );
static int ioctlGetNotAvailableCoord(const unsigned int* userData );
static int ioctlGateSendDiagRequest(const DiagMessage* dMsg);

/**
 * @brief               Deserializes the input buffer in an event data structure
 * @param buff          Input buffer
 * @param len           Length of input buffer
 * @param eventData     Pointer to the event data strucure to fill
 * @return              0 for success
 *                      -ENODATA if the event data pointer is NULL
 *                      -EMSGSIZE if the input buffer length is greater than the maximum expected size
 *                      -ENOSPC if the buffer data cannot be copied to kernel space
 *                      -EINVAL if the input buffer cannot be parsed correctly
 *                      See touchSimValidateData() for other possible errors
 */
int touchSimGetInputData(const char* kbuff, unsigned int len, TTouchEventData* eventData)
{
	int retVal;
	if (NULL != eventData)
	{
		int nRet = 0;
		LVDS_TRACE(LOG_ID_TOUCH_SIM,  LOG_DEBUG(LOG_ID_TOUCH_SIM),( makeLog16_12_4(LOG_ID_TOUCH_SIM_CMD_RECEIVED, eventData->uCommandId) ),LOG_MAX(sizeof(LOG_ID_TOUCH_SIM_CMD_RECEIVED)), (unsigned int)(LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12)) );
		switch(eventData->uCommandId)
		{
			case CMD_SIM_RAW_MULTI_TOUCH:
			case CMD_SIM_DYNAMIC_TOUCH:
			{
				nRet = sscanf(kbuff, ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u", &(eventData->uEventType[0]), &(eventData->uX[0]), &(eventData->uY[0]),
						&(eventData->uEventType[1]), &(eventData->uX[1]), &(eventData->uY[1]), &(eventData->uEventType[2]), &(eventData->uX[2]), &(eventData->uY[2]),
						&(eventData->uEventType[3]), &(eventData->uX[3]), &(eventData->uY[3]), &(eventData->uEventType[4]), &(eventData->uX[4]), &(eventData->uY[4]));
				break;
			}
			case CMD_SIM_RAW_SINGLE_TOUCH:
			case CMD_SIM_ENABLE_TOUCH:
			case CMD_SIM_SET_SIZE:
			{
				nRet = sscanf(kbuff, ",%u,%u,%u", &eventData->uEventType[0], &eventData->uX[0], &eventData->uY[0]);
				break;
			}
			default:
			{
				/* Id not found */
				break;
			}
		}

		if (nRet > 0)
		{
			retVal = touchSimValidateData(eventData, nRet);
		}
		else
		{
			retVal = -EINVAL;
		}

	}
	else
	{
		retVal = -ENODATA;
	}
	return retVal;
}


/**
 * @brief                   Checks the validity of event data structure deserialized from the input buffer
 * @param eventData         Pointer to the event data structure
 * @param nParametersCount  The number of valid parameters in the event data structure
 * @return                  0 for success
 *                          -ENODATA if the event data pointer is NULL
 *                          -ENOSYS if the command is not valid
 *                          -EPERM if a touch command is issued and the simulation mode is not enabled
 *                          -EINVAL if a touch command is issued and the coordinates are out of range
 */
int touchSimValidateData(const TTouchEventData* const eventData, int nParametersCount)
{
    int retVal = RETURN_SUCCESS;
    unsigned int fingerIndex = 0;
    unsigned int detectedFingers = 0;
	bool bIsEventCorrect = false;	/* Will be set if the dynamic touch request is correct */
    if (NULL != eventData)
    {
    	/* Check if simulation was enabled */
		if (true == atomic_read(&gSuppressTouchRealEvents))
		{
			switch(eventData->uCommandId)
			{
				/* Dynamic touch event , coordinates will be sent directly to input core */
				case CMD_SIM_DYNAMIC_TOUCH:
				{
					/* Check the number of parameters in order to get the number of fingers that will be simulated */
					switch(nParametersCount)
					{
						case 3:
						{
							bIsEventCorrect = ((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) ;
							detectedFingers = 1;
							break;
						}
						case 6:
						{
							bIsEventCorrect = 	((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[1]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[1]));
							detectedFingers = 2;
							break;
						}
						case 9:
						{
							bIsEventCorrect = ((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[1]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[1])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[2]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[2]));
							detectedFingers = 3;
							break;
						}
						case 12:
						{
							bIsEventCorrect = ((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[1]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[1])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[2]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[2])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[3]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[3]));
							detectedFingers = 4;
							break;
						}
						case 15:
						{
							bIsEventCorrect = ((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[1]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[1])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[2]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[2])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[3]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[3])) &&
									((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[4]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[4]));

							detectedFingers = 5;
							break;
						}
						default:
						{
							retVal = -EINVAL; /* Invalid numbers parameters */
							break;
						}
					}
					/* If the event has a correct number of arguments and correct event types, check the range of the coordinates*/
					if(bIsEventCorrect)
					{
						for(fingerIndex = 0; fingerIndex < (detectedFingers); fingerIndex ++)
						{
							if ((eventData->uX[fingerIndex] >= guTouchSimDisplayXResolution) || (eventData->uY[fingerIndex] >= guTouchSimDisplayYResolution))
							{
								retVal = -EINVAL;	/* Invalid coordinates values */
							}
						}
					}
					else
					{
						retVal = -EINVAL;  /* Invalid event types or number of arguments */
					}
					break;
				}
				case CMD_SIM_ENABLE_TOUCH:
				{
					/* Check if the event is a disable request */
					bool bIsEnableCommand = (SIM_CMD_ENABLE_PARAMETERS_COUNT <= nParametersCount) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0]));

					if(false == bIsEnableCommand)
					{
						retVal = -EINVAL;	/* Invalid arguments for the enable/disable command */
					}
					break;
				}
				case CMD_SIM_SET_SIZE:
				{
					/* Check if it is  a resize command */
					bool bIsResizeEvent = (SIM_CMD_RESIZE_PARAMETERS_COUNT == nParametersCount) &&
							(TOUCH_SIM_EVENT_DISPLAY == eventData->uEventType[0]);

					if(false == bIsResizeEvent)
					{
						retVal = -EINVAL;	/* Invalid arguments for the resize command */
					}
					break;

				}
				case CMD_SIM_RAW_SINGLE_TOUCH:
				{
					/* Check if the event is a raw single touch request */
					bool bIsRawSingleTouchEvent = (SIM_CMD_RAW_SINGLE_TOUCH_PARAMETERS_COUNT == nParametersCount) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0]));

					if(false == bIsRawSingleTouchEvent)
					{
						retVal = -EINVAL;	/* Invalid arguments for the raw single touch command */
					}
					break;
				}
				case CMD_SIM_RAW_MULTI_TOUCH:
				{
							/* Check if the event is a raw multi touch event  -> injected in Driver */
					bool bIsRawMultiTouchEvent = ((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0])) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[1]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[1])) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[2]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[2])) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[3]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[3])) &&
							((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[4]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[4])) &&
							(SIM_CMD_RAW_MULTI_TOUCH_PARAMETERS_COUNT == nParametersCount);
					if(false == bIsRawMultiTouchEvent)
					{
						retVal = -EINVAL;	/* Invalid arguments for the raw multi touch command */
					}
					break;
				}
				default:
				{
					retVal = -ENOSYS;		/* The request was not implemented */
					break;
				}
			}
		}
		else
		{
			/* Check if it is a enable request */
			bool bIsEnableCommand = (CMD_SIM_ENABLE_TOUCH == eventData->uCommandId) && (SIM_CMD_ENABLE_PARAMETERS_COUNT <= nParametersCount) &&
						((TOUCH_SIM_EVENT_PRESSED == eventData->uEventType[0]) || (TOUCH_SIM_EVENT_RELEASED == eventData->uEventType[0]));

			if(false == bIsEnableCommand)
			{
				/* Simulation not enabled and is not a enable request : Request not permitted */
				retVal = -EPERM;
			}
		}
    }
	else
	{
		/* If no data is received */
		retVal = -ENODATA;
	}
    return retVal;
}



/**
 * @brief State machine for touch simulator
 * @param eventData - pointer to the event structure
 * @param number of total requests
 * @return 0 for success, -ENODATA if the pointer is NULL (impossible in current implementation)
 */
int touchSimStateMachine(const TTouchEventData* eventData)
{
    /* Cursor goes to the coordinates requested by the previous touch event instead of the current one*/
    int retVal = -ENODATA;
    if (NULL != eventData)
    {
        retVal = 0;

        switch (eventData->uCommandId)
        {
            case CMD_SIM_ENABLE_TOUCH:
            {
                bool bEnable = ((0 == eventData->uEventType[0]) ? false : true);
                atomic_set(&gSuppressTouchRealEvents, bEnable);
                break;
            }
            case CMD_SIM_SET_SIZE:
            {
                if (TOUCH_SIM_EVENT_DISPLAY == eventData->uEventType[0])
                {
                    guTouchSimDisplayXResolution = eventData->uX[0];
                    guTouchSimDisplayYResolution = eventData->uY[0];
                }
                break;
            }
            case CMD_SIM_DYNAMIC_TOUCH:
            {
            	sendCoordsDirectlyToInputCore(eventData);
            	break;
            }
            case CMD_SIM_RAW_MULTI_TOUCH:
            case CMD_SIM_RAW_SINGLE_TOUCH:
            {
            	SendSyntheticEvent(eventData);
            	break;
            }
            default:
            	break;

        }
    }

    return retVal;
}

/**
 * @brief Display an error message
 * @param err Error code for which the message is displayed
 */
void touchSimShowErrorMessage(int err)
{
    const char* pErrString = NULL;
    switch(err)
    {
        case -ENOSYS:
            pErrString = LOG_ID_TOUCH_SIM_WRONG_INPUT_MSG;
            break;
        case -EINVAL:
            pErrString = LOG_ID_TOUCH_SIM_WRONG_PARAM_MSG;
            break;
        case -ENOSPC:
            pErrString = LOG_ID_TOUCH_SIM_COPY_FAILED_MSG;
            break;
        case -EPERM:
            pErrString = LOG_ID_TOUCH_SIM_NOT_ENABLED_MSG;
            break;
        case -EMSGSIZE:
            pErrString = LOG_ID_TOUCH_SIM_TOO_LONG_INPUT_MSG;
            break;
        case -ENODATA:
            pErrString = LOG_ID_TOUCH_SIM_NO_DATA_MSG;
            break;
        default:
            break;
    }

    if (NULL != pErrString)
    {
        LVDS_TRACE(LOG_ID_TOUCH_SIM, LOG_ERROR(LOG_ID_TOUCH_SIM), (unsigned int*)pErrString, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }
}

/**
 * @brief           Retrieves the command ID from the input buffer
 * @param   buffer  Pointer to the command buffer
 * @return          The command ID
 */
unsigned int getCommandId(const char* const buffer)
{
    unsigned int uCmdId = 0;
    if (NULL != (buffer))
    {
        uCmdId = (unsigned int)(*buffer);
    }
    return uCmdId;
}


/**
 * @brief      Function for sending a synthetic event.
 * @param[in]  eventData  to event content
 * @return     na
 */
static void SendSyntheticEvent( const TTouchEventData *eventData)
{

    unsigned char buffer[18]  = {0};
    unsigned int  params[16]  = {0};

    if(CMD_SIM_RAW_MULTI_TOUCH == eventData->uCommandId)
    {
    	params[BYTE_INPUT_COORDINATE_X_1] = eventData->uX[0];
    	params[BYTE_INPUT_COORDINATE_X_2] = eventData->uX[1];
    	params[BYTE_INPUT_COORDINATE_X_3] = eventData->uX[2];
    	params[BYTE_INPUT_COORDINATE_X_4] = eventData->uX[3];
    	params[BYTE_INPUT_COORDINATE_X_5] = eventData->uX[4];

    	params[BYTE_INPUT_COORDINATE_Y_1] = eventData->uY[0];
    	params[BYTE_INPUT_COORDINATE_Y_2] = eventData->uY[1];
    	params[BYTE_INPUT_COORDINATE_Y_3] = eventData->uY[2];
    	params[BYTE_INPUT_COORDINATE_Y_4] = eventData->uY[3];
    	params[BYTE_INPUT_COORDINATE_Y_5] = eventData->uY[4];

    	params[BYTE_INPUT_EVENT_TYPE_1] = eventData->uEventType[0];
    	params[BYTE_INPUT_EVENT_TYPE_2] = eventData->uEventType[1];
    	params[BYTE_INPUT_EVENT_TYPE_3] = eventData->uEventType[2];
    	params[BYTE_INPUT_EVENT_TYPE_4] = eventData->uEventType[3];
    	params[BYTE_INPUT_EVENT_TYPE_5] = eventData->uEventType[4];

    	params[BYTE_INPUT_TIMESTAMP]  = 1;

		encode_buffer( buffer, params , (unsigned int)DLC_ETAT_DGT);
		SendCoordsToKernelInputCore( buffer, DLC_ETAT_DGT );

    }
    else if(CMD_SIM_RAW_SINGLE_TOUCH == eventData->uCommandId)
    {
		params[BYTE_INPUT_COORDINATE_X_1] = eventData->uX[0];
		params[BYTE_INPUT_COORDINATE_Y_1] = eventData->uY[0];
		params[BYTE_INPUT_EVENT_TYPE_1] = eventData->uEventType[0];
		params[BYTE_INPUT_TIMESTAMP]  = 1;


		encode_buffer( buffer, params, (unsigned int)DLC_INFO_TACTILE );
		SendCoordsToKernelInputCore( buffer, DLC_INFO_TACTILE );
    }
    else
    {
    	/* Klockwork */
    }

}


/**
 * @brief      Function for encoding event content
 * @param[in]  params   event content
 * @param[out] buffer   resulted buffer
 * @param[in]  DLC
 * @return     na
 */
static void encode_buffer( unsigned char* buffer, const unsigned int* params, unsigned int messageDlc )
{
    /* Create buffer, reverse of function decode_buffer from lvds_touchscreen.c */
	unsigned int bitIndex = 0;

	if(DLC_ETAT_DGT == messageDlc)
	{

		/* First 3 bytes contain x,y coordinates, with 12 bites resolution */
		buffer[BYTE_ETATDGT_COORDONNEE_X_1_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_1] & 0xFFU);
		buffer[BYTE_ETATDGT_COORDONNEE_X_1_HI_Y_1_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_1] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_1] & 0x0FU) << 4U));
		buffer[BYTE_ETATDGT_COORDONNEE_Y_1_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_1] >> 4U) & 0xFFU) ;

		buffer[BYTE_ETATDGT_COORDONNEE_X_2_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_2] & 0xFFU);
		buffer[BYTE_ETATDGT_COORDONNEE_X_2_HI_Y_2_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_2] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_2] & 0x0FU) << 4U));
		buffer[BYTE_ETATDGT_COORDONNEE_Y_2_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_2] >> 4U) & 0xFFU) ;

		buffer[BYTE_ETATDGT_COORDONNEE_X_3_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_3] & 0xFFU);
		buffer[BYTE_ETATDGT_COORDONNEE_X_3_HI_Y_3_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_3] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_3] & 0x0FU) << 4U));
		buffer[BYTE_ETATDGT_COORDONNEE_Y_3_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_3] >> 4U) & 0xFFU) ;

		buffer[BYTE_ETATDGT_COORDONNEE_X_4_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_4] & 0xFFU);
		buffer[BYTE_ETATDGT_COORDONNEE_X_4_HI_Y_4_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_4] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_4] & 0x0FU) << 4U));
		buffer[BYTE_ETATDGT_COORDONNEE_Y_4_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_4] >> 4U) & 0xFFU) ;

		buffer[BYTE_ETATDGT_COORDONNEE_X_5_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_5] & 0xFFU);
		buffer[BYTE_ETATDGT_COORDONNEE_X_5_HI_Y_5_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_5] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_5] & 0x0FU) << 4U));
		buffer[BYTE_ETATDGT_COORDONNEE_Y_5_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_5] >> 4U) & 0xFFU) ;

		/* Event type, 1 - press, 0 - release */
		for(bitIndex = 0; bitIndex < (unsigned int)TOUCH_FINGERS; bitIndex++)
		{
			if(TOUCH_SIM_EVENT_PRESSED == params[BYTE_INPUT_EVENT_TYPE_1 + bitIndex])
			{
				/* if a press is request set the corresponding bit */
				setBit(&(buffer[BYTE_ETATDGT_EVENT_TYPE_POS]),(unsigned char)bitIndex);
			}
			else
			{
				/* if a release is requested, clear the corresponding bit */
				clearBit(&(buffer[BYTE_ETATDGT_EVENT_TYPE_POS]),(unsigned char)bitIndex);
			}
		}

		/* Timestamp low and high bytes */
		buffer[BYTE_ETATDGT_TIMESTAMP_LO] = (unsigned char)(params[BYTE_INPUT_TIMESTAMP] & 0xFFU);
		buffer[BYTE_ETATDGT_TIMESTAMP_HI] = (unsigned char)( (params[BYTE_INPUT_TIMESTAMP] >> 8U) & 0xFFU );
	}
	else
	{
	    /* First 3 bytes contain x,y coordinates, with 12 bites resolution */
	    buffer[BYTE_TACTILE_COORDONNEE_X_1_LO]        = (unsigned char)(params[BYTE_INPUT_COORDINATE_X_1] & 0xFFU);
	    buffer[BYTE_TACTILE_COORDONNEE_X_1_HI_Y_1_LO] = (unsigned char)(((params[BYTE_INPUT_COORDINATE_X_1] >> 8U) & 0x0FU) | ((params[BYTE_INPUT_COORDINATE_Y_1] & 0x0FU) << 4U));
	    buffer[BYTE_TACTILE_COORDONNEE_Y_1_HI]        = (unsigned char)((params[BYTE_INPUT_COORDINATE_Y_1] >> 4U) & 0xFFU) ;
	    /* Timestamp low and high bytes */
	    buffer[BYTE_TACTILE_TIMESTAMP_LO] = (unsigned char)(params[BYTE_INPUT_TIMESTAMP] & 0xFFU);
	    buffer[BYTE_TACTILE_TIMESTAMP_HI] = (unsigned char)( (params[BYTE_INPUT_TIMESTAMP] >> 8U) & 0xFFU );
	    /* Event type, 1 - press, 0 - release */
	    buffer[BYTE_TACTILE_EVENT_TYPE]   = (unsigned char)(params[BYTE_INPUT_EVENT_TYPE_1] & 0x01U);
	}
}


/**
 * @brief      Function for setting a single bit in a byte .
 * @param[out] byte in which the bit will be set
 * @param[in]  bit position
 * @return     none
 */
static void setBit(unsigned char * byte, unsigned char bit)
{
	*byte |= (unsigned char)(1U << bit);
}

/**
 * @brief      Function for clearing a single bit in a byte .
 * @param[out] byte in which the bit will be cleared
 * @param[in]  bit position
 * @return     none
 */
static void clearBit(unsigned char * byte, unsigned char bit)
{
	*byte &= (unsigned char)(~(unsigned char)(1U << bit));
}

/**
 * @brief      Function will send coordinates directly to input core
 * @param[in]  pointer to TTouchEventData structure
 * @return     none
 */
static void sendCoordsDirectlyToInputCore(const TTouchEventData* eventData)
{
	signed int activeFingers = 0;
	signed int iSlot;

	static struct input_dev* choosenInputDev   = NULL_PTR;

	/* hand writing */
	for(iSlot = 0; iSlot < TOUCH_FINGERS; iSlot ++)
	{
	    LVDS_TRACE(LOG_ID_TOUCH_SIM, LOG_DEBUG(LOG_ID_TOUCH_SIM),( makeLog16_4_12(LOG_ID_TOUCH_SIM_INPUT_COORDS,eventData->uEventType[iSlot],eventData->uX[iSlot],(800 - eventData->uY[iSlot]))),LOG_MAX(sizeof(LOG_ID_TOUCH_SIM_INPUT_COORDS)), LOG_SIZEOF_ASCII(4) | LOG_SIZEOF_BIGENDIAN(4) );
		input_mt_slot(handwriting_device, iSlot);
		input_mt_report_slot_state(handwriting_device, MT_TOOL_FINGER, (eventData->uEventType[iSlot] == TOUCH_SIM_EVENT_PRESSED));

		if(TOUCH_SIM_EVENT_PRESSED == (eventData->uEventType[iSlot]))
		{
			input_report_abs(handwriting_device, (unsigned int)ABS_MT_POSITION_X, (eventData->uX[iSlot]));
			input_report_abs(handwriting_device, (unsigned int)ABS_MT_POSITION_Y, (int)((int)800 - (int)(eventData->uY[iSlot])));

			/* Increment number of press events */
			activeFingers++;
		}

		input_mt_sync_frame(handwriting_device);
	    input_mt_report_finger_count(handwriting_device, activeFingers);
	    input_sync(handwriting_device);
	}

	if(ALLOWED_FINGERS_FOR_LOCAL_GESTURE >= activeFingers)
	{
		choosenInputDev = local_gestures_device;
	}
	else
	{
		choosenInputDev = global_gestures_device;
	}


	/* global and local gestures */
	for(iSlot = 0; iSlot < TOUCH_FINGERS; iSlot ++)
	{
		input_mt_slot(choosenInputDev, iSlot);
		input_mt_report_slot_state(choosenInputDev, MT_TOOL_FINGER, (eventData->uEventType[iSlot] == TOUCH_SIM_EVENT_PRESSED));
		if(eventData->uEventType[iSlot] == TOUCH_SIM_EVENT_PRESSED)
		{
			input_report_abs(choosenInputDev, (unsigned int)ABS_MT_POSITION_X, eventData->uX[iSlot]);
			input_report_abs(choosenInputDev, (unsigned int)ABS_MT_POSITION_Y, (int)((int)800 - (int)(eventData->uY[iSlot])));
		}

	}
	input_mt_sync_frame(choosenInputDev);
    input_mt_report_finger_count(choosenInputDev, activeFingers);
    input_sync(choosenInputDev);
}
/**
 * @brief      Function for calling the requested test ioctl.
 * @param[in]  request         request
 * @param[in]  ulUserAddress   pointer to user space variable
 * @return     0 in case of success, error code otherwise
 */
long DRV_test_ioctl( unsigned int request, unsigned long ulUserAddress )
{
    switch(request)
    {
        case LVDS_TRACE_SET_LOG_FILTER:
        {
            return ioctlSetLogFilter((unsigned int*)ulUserAddress);
        }

        case LVDS_FIO_LOG_REMOVE_FILTER:
        {
            return ioctlRemoveFilter((int*)ulUserAddress);
        }

        case LVDS_FIO_GET_LOG_FILTERS_LIST:
        {
            return ioctlLogListFilters((void*)ulUserAddress);
        }

        case LVDS_FIO_GET_SLOT_COUNTER_ERR:
        {
            return ioctlGetSlotCounterErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_SLOT_VLOW_ERR:
        {
            return ioctlGetSlotVlowErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UNKNOWN_FRAME_TYPE_ERR:
        {
            return ioctlUnknownFrameTypeErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_HEADER_FRAME_ERR:
        {
            return ioctlGetHeaderFrameErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_SEND_TO_CLIENT_ERR:
        {
            return ioctlGetSendToClientErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_READ_FRAME_ERR:
        {
            return ioctlGetReadFrameErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_WRITE_FRAME_ERR:
        {
            return ioctlGetWriteFrameErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_SEND_ERR:
        {
            return ioctlGetUartSendErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_CRC_ERR:
        {
            return ioctlGetCrcErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_INFO_TACTILE_RESPONSE_ERR:
        {
            return ioctlGetInfoTactileResponseErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_RECIEVE_OVERRUN_ERR:
        {
            return ioctlGetUartReceiveOverrunErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_RECIEVE_PARITY_ERR:
        {
            return ioctlGetUartReceiveParityErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_RECIEVE_FRM_ERR:
        {
            return ioctlGetUartReceiveFrmErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_RECIEVE_FIFO_OVERRUN_ERR:
        {
            return ioctlGetUartReceiveFifoOverrunErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_UART_RECIEVE_TIMEOUT_ERR:
        {
            return ioctlGetUartReceiveTimeoutErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_GET_CRITICAL_ERR:
        {
            return ioctlGetCriticalErr( (int*) ulUserAddress );
        }

        case LVDS_FIO_SET_TOUCH_DEBOUNCE_TIME:
        {
            return ioctlSetTouchDebounceTime( (unsigned int*) ulUserAddress );
        }

        case LVDS_FIO_GET_NOT_AVAILABLE_COORD:
        {
            return ioctlGetNotAvailableCoord( (unsigned int*) ulUserAddress );
        }

        case LVDS_FIO_GATE_SEND_DIAG_REQUEST:
        {
            return ioctlGateSendDiagRequest((DiagMessage*) ulUserAddress);
        }

        default:
        {
            return E_IOCTL_NOT_FOUND;
        }
    }
}


/**
 * @brief      Function which is used to set log filter.
 * @param[in]  pTraceFilter   log filter
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetLogFilter(const unsigned int* pTraceFilter)
{
    int iRetVal =  0;
    unsigned int cache = 0;
    bool addNewFilter = true;
    int i = 0;
    unsigned int activeFilters = LVDS_getNumberOfActiveFilters();
    unsigned int *LVTRFilters  = LVDS_getFilters();

    if( activeFilters >= MAX_NO_LVTR_FILTERS )
    {
        iRetVal = -EINVAL;
    }
    else
    {
        if (pTraceFilter  != NULL)
        {
            if( 0 != get_user(cache,pTraceFilter))
            {
                return -EFAULT;
            }

            LVDS_lock_trace();

            for(i = 0; i < activeFilters; i++)
            {
                if(LVTRFilters[i] == cache)
                {
                    addNewFilter = false;
                    break;
                }

            }
            if(addNewFilter == true)
            {
                LVTRFilters[activeFilters] = cache;
                LVDS_setNumberOfActiveFilters(++activeFilters);
            }
            else
            {
                iRetVal = -EINVAL;
            }

            LVDS_unlock_trace();
        }
        else
        {
            iRetVal = -EINVAL;
        }
    }

    return iRetVal;
}


/**
 * @brief      Function which is used to remove log filter.
 * @param[in]  filterIndex   index filter
 * @return     0 in case of success, error code otherwise
 */
static int ioctlRemoveFilter(const int *filterIndex)
{
    static volatile bool canRemoveFilter = true;
    int retVal = 0;
    int indexToRemove = 0;
    unsigned int tempCache[MAX_NO_LVTR_FILTERS] = {0};
    unsigned int activeFilters = LVDS_getNumberOfActiveFilters();
    unsigned int * LVTRFilters = LVDS_getFilters();

    if(canRemoveFilter == false)
    {
        retVal = -EINVAL;
    }
    else if( filterIndex == NULL)
    {
        retVal = -EINVAL;
    }
    else
    {
        canRemoveFilter = false;
        LVDS_lock_trace();
        memcpy(tempCache, LVTRFilters,MAX_NO_LVTR_FILTERS*sizeof(unsigned int) );
        LVDS_unlock_trace();

        if( 0 != get_user(indexToRemove, filterIndex))
        {
            return -EFAULT;
        }

        if(indexToRemove == REMOVE_ALL_FILTERS)
        {
            memset(tempCache, 0, MAX_NO_LVTR_FILTERS*sizeof(unsigned int));
            LVDS_setNumberOfActiveFilters(0);
        }
        else if (indexToRemove >= activeFilters)
        {
            retVal = -EINVAL;
        }
        else
        {
            tempCache[indexToRemove] = 0;
            LVDS_setNumberOfActiveFilters(--activeFilters);
        }

        sort(tempCache, MAX_NO_LVTR_FILTERS, sizeof(unsigned int), &compareLVDSFilters, NULL);

        LVDS_lock_trace();
        memcpy(LVTRFilters,tempCache,MAX_NO_LVTR_FILTERS*sizeof(unsigned int) );
        LVDS_unlock_trace();
    }
    canRemoveFilter = true;
    return retVal;
}


/**
 * @brief       Function which is used to list log filters.
 * @param[out]  param   buffer
 * @return      0 in case of success, error code otherwise
 */
static int ioctlLogListFilters(void *param)
{
    int retVal = 0;
    unsigned int tempCache[MAX_NO_LVTR_FILTERS] = {0};
    unsigned int * LVTRFilters  = LVDS_getFilters();

    if(param == NULL )
    {
        retVal  = -EINVAL;
    }
    else
    {
        LVDS_lock_trace();
        memcpy(tempCache, LVTRFilters,MAX_NO_LVTR_FILTERS*sizeof(unsigned int) );
        LVDS_unlock_trace();


        if( 0 != copy_to_user( param,  tempCache,sizeof(unsigned int )* MAX_NO_LVTR_FILTERS))
        {
            retVal = -EFAULT;
        }
    }
    return retVal;
}

/**
 * @brief      Function which is used to compare log filters.
 * @param[in]  lhs filter to compare
 * @param[in]  rhs filter to compare
 * @return     0 in case of success, error code otherwise
 */
static int compareLVDSFilters(const void *lhs, const void *rhs)
{
    unsigned int lhs_integer = *(const unsigned int *)(lhs);
    unsigned int rhs_integer = *(const unsigned int *)(rhs);

    if (lhs_integer > rhs_integer) return -1;
    if (lhs_integer < rhs_integer) return 1;
    return 0;
}


/**
 * @brief       Function which is used to get slot counter error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetSlotCounterErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetSlotCounterErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get slot Vlow error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetSlotVlowErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetSlotVlowErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get unknown frame type error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlUnknownFrameTypeErr( const int* iUserAddress )
{
    int iRet = 0;

    if( NULL == iUserAddress )
    {
        iRet = -EINVAL;
    }
    else
    {
        if( 0 != put_user( UnknownFrameTypeErr(), iUserAddress ))
        {
            iRet = -EFAULT;
        }
    }
    return iRet;
}


/**
 * @brief       Function which is used to get header frame error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetHeaderFrameErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetHeaderFrameErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get send to client error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetSendToClientErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetSendToClientErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get read frame error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetReadFrameErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetReadFrameErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get write frame error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetWriteFrameErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetWriteFrameErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart send error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartSendErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartSendErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get CRC error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetCrcErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetCrcErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get InfoTactile response error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetInfoTactileResponseErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetInfoTactileResponseErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart receive overrun error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartReceiveOverrunErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartReceiveOverrunErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart receive parity error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartReceiveParityErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartReceiveParityErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart receive frame error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartReceiveFrmErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartReceiveFrmErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart receive fifo overrun error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartReceiveFifoOverrunErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartReceiveFifoOverrunErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get Uart receive timeout error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetUartReceiveTimeoutErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetUartReceiveTimeoutErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get critical error.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetCriticalErr( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( GetCriticalErr(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to set touchscreen debounce time
 * @param[out]  userData   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlSetTouchDebounceTime(const unsigned int* userData )
{
    int retVal = 0;
    unsigned int debounceTime = 30; /* default value */
    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        if( 0 != get_user( debounceTime, userData ))
        {
            retVal = -EFAULT;
        }
        else
        {
            DeltaPressRelease = debounceTime;
            LVDS_TRACE(LOG_ID_IO_TEST,  LOG_DEBUG(LOG_ID_IO_TEST),( makeLog16_12_4(LOG_ID_IO_TEST_DEBOUNCE_TIME, DeltaPressRelease) ),LOG_MAX(sizeof(LOG_ID_IO_TEST_DEBOUNCE_TIME)), (unsigned int)(LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12)) );
        }
    }
    return retVal;
}

/**
 * @brief       Function which is used to get the value of not available coordinate
 * @param[out]  userData   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetNotAvailableCoord(const unsigned int* userData )
{
    int retVal = 0;

    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        if( 0 != put_user(  COORD_NOT_AVAILABLE, userData ))
        {
            retVal = -EFAULT;
        }
    }
    return retVal;
}

/**
 * @brief   Function which send diagnosys response to Segmented Message Scheduler
 * @param   none
 * @return  0 in case of success, error code otherwise
 */
static int ioctlGateSendDiagRequest(const DiagMessage* dMsg)
{
    DiagMessage localFilter;
    char  coding[GetGatewayMaxMsgSize()];

    if  (NULL == dMsg)
    {
        return -EINVAL;
    }

    if ( 0 != copy_from_user(&localFilter,dMsg,sizeof(DiagMessage)))
    {
        return -EFAULT;
    }
    if((localFilter.iLength > GetGatewayMaxMsgSize()) ||(localFilter.iLength <= 1))
    {
        return -E2BIG;
    }
    if ( 0 != copy_from_user(coding,localFilter.byteBuffer,sizeof(char)*localFilter.iLength))
    {
        return -EFAULT;
    }

    localFilter.byteBuffer = coding ;
    gateSendDiagRequest(&localFilter);
    return 0;
}
