/* ************************************************************************
 * Copyright (c) Continental AG and subsidiaries 2013
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
* ************************************************************************/


/**
@file     usbdiag_interface.h
@brief    This file is an interface file to the usbidag linux device.
@par      Project: PSA OVIP
@par      SW Component: usbdiag
@par      SW Package: Kernelmodules
@author   Marian Postevca
@par      Configuration Management:
@verbatim
    %derived_by: uib05939 %
    %full_filespec: 0016-ovip-usb-diag.patch-OvipIas#7.2.11:ascii:MRNEVSgp#2 %
    %version: OvipIas#7.2.11 %
    %date_created: Thu May 30 16:39:05 2019 %
@endverbatim

@todo     none
*/

#ifndef __USBDIAG_INTERFACE_H__
#define __USBDIAG_INTERFACE_H__

/**
@addtogroup USB_Diag
*   @{
*/


/**** MACROS *************************************************************/

/**
@brief  indicates a DTC is absent
*/
#define DTC_STATE_ABSENT 	0

/**
@brief  indicates a DTC is present
*/
#define DTC_STATE_PRESENT 	1

/**
@brief  indicates a USB device is Powered off.
*/
#define USB_DEV_OFF			0

/**
@brief  indicates a USB device is Powered on.
*/
#define USB_DEV_ON			1

/**
@brief  indicates that system is not during crank
*/
#define ENGINE_CRANK_OFF		0

/**
@brief  indicates that system is during crank
*/
#define ENGINE_CRANK_ON			1

/**
@brief  minimum length for a USB diagnostic command
*/
#define MINIMUM_MESSAGE_SIZE	3

/**
@brief  maximum length for a USB diagnostic command
*/
#define MAXIMUM_MESSAGE_SIZE 	10

/**
@brief  buffer size of the usbdiag device.
*/
#define MAXIMUM_BUFFER_SIZE		1024

/**
@brief  the file descriptor name and path used to communicate with the driver
*/
#define USB_DIAG_DEVICE "/dev/conti_usbdiag"

/**
@brief  Overcurrent detection action as VBus OFF
*/
#define OVERCURRENT_ACTION_VBUS_OFF	0

/**
@brief  Overcurrent detection action as VBus ON
*/
#define OVERCURRENT_ACTION_VBUS_ON	1

/**** TYPEDEFS ***********************************************************/

/**
@brief      USB diagnostic message type
*/
enum USB_DIAG_MESSAGE_TYPE
{
	USB_DIAG_TYPE_COMMAND = 0, /*!< command message */
	USB_DIAG_TYPE_WARNING,     /*!< warning report message */
	USB_DIAG_TYPE_DTC,          /*!< dtc report message */
	USB_DIAG_TYPE_MAX
};

/**
@brief      DTC IDs
*/
enum USB_DIAG_MESSAGE_ID
{
	USB_DIAG_ID_DEV_STATE = 0, /*!< USB device power state */
	USB_DIAG_ID_ERROR_RATE,    /*!< USB device error rate has reached a threshold */
	USB_DIAG_ID_FULL_SPEED,    /*!< USB device is in full speed mode (12 Mbit/s) */
	USB_DIAG_ID_LINK_DISABLED, /*!< USB device communication is disabled */
	USB_DIAG_ID_ENGINE_CRANK,
	USB_DIAG_ID_OVERCURRET_DETECTED,
	USB_DIAG_ID_MAX
};

/**
*   @}
*/

#endif /* __USBDIAG_INTERFACE_H__ */
