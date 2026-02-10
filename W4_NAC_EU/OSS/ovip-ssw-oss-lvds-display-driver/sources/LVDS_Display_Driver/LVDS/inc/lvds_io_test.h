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
 *   Changes History:
 *  Date             Author             Reason
 *  31.08.2015		 Dan Ursache		MRNEVSgp#5551 : [SSW][ID]Simulate invalid coordonates
 *  12.11.2014       Ionut Lismanu      Merge Touch Simulation Implementations(OvipRbt#24483)
 *  29.10.2014       Ionut Lismanu      Added new iocontrols for test purpose( OvipRbt#22466 )
 */

#ifndef _LVDS_IO_TEST_
#define _LVDS_IO_TEST_


/* Needed for an accurate integer division without separate multiplication by ten*/
#define TOUCH_SIM_TS_TEN_TIMES_MAX_Y_SIZE           8000U
#define TOUCH_SIM_DISPLAY_X_RESOLUTION              800U
#define TOUCH_SIM_DISPLAY_Y_RESOLUTION              800U

/* User interface available commands */

/*'a' character*/
#define CMD_SIM_DYNAMIC_TOUCH		                97U		/* Can simulate a multi touch command. The coordinates will be injected directly to input core */
/*'b' character*/
#define CMD_SIM_ENABLE_TOUCH	                    98U		/* Enables / disables the simulation session */
/*'c' character*/
#define CMD_SIM_SET_SIZE			                99U		/* Sets the maximum X and Y coordinates for multitouch or display surface */
/*'d' character*/
#define CMD_SIM_RAW_SINGLE_TOUCH		            100U	/* Injects raw coordinates ( can be invalid ) in the lvds driver - Simulates INFO_TACTILE*/
/*'e' character*/
#define CMD_SIM_RAW_MULTI_TOUCH						101U	/* Injects raw coordinates ( can be invalid ) in the lvds driver - Simulates ETAT_DGT frame */

#define ALLOWED_FINGERS_FOR_LOCAL_GESTURE			2 		/* Used to determine if the command will be interpreted as a local , or global gesture */

#define TOUCH_SIM_EVENT_DISABLE                     0U
#define TOUCH_SIM_EVENT_ENABLE                      1U
#define TOUCH_SIM_EVENT_RELEASED                    0U
#define TOUCH_SIM_EVENT_PRESSED                     1U
#define TOUCH_SIM_EVENT_TS                          0U
#define TOUCH_SIM_EVENT_DISPLAY                     1U

#define SIM_CMD_ENABLE_PARAMETERS_COUNT           	1U
#define SIM_CMD_RESIZE_PARAMETERS_COUNT            	3U
#define SIM_CMD_RAW_SINGLE_TOUCH_PARAMETERS_COUNT   3U
#define SIM_CMD_RAW_MULTI_TOUCH_PARAMETERS_COUNT	15U

#define NULL_PTR                    				0U


typedef struct
{
    unsigned int uCommandId;
    unsigned int uEventType[TOUCH_FINGERS];
    unsigned int uX[TOUCH_FINGERS];
    unsigned int uY[TOUCH_FINGERS];
} TTouchEventData;

long DRV_test_ioctl( unsigned int request, unsigned long ulUserAddress );

unsigned int getCommandId(const char* const buffer);
/* Touch simulation related functions */
int touchSimValidateData(const TTouchEventData* const eventData, int nParametersCount);
int  touchSimGetInputData(const char* kbuff, unsigned int len, TTouchEventData* eventData);
int  touchSimStateMachine(const TTouchEventData* eventData);
void touchSimShowErrorMessage(int err);
#endif
