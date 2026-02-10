/* ************************************************************************
 * Copyright (c) Continental AG and subsidiaries 2015.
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
@file     ICanSpy.h
@brief    This file is an interface file to the vuc_canspy linux device.
@par      Project: PSA OVIP
@par      SW Component: Networking
@par      SW Package: Kernelmodules
@author   Marian Postevca
@par      Configuration Management:
@verbatim
    %derived_by: uids2159 %
    %full_filespec: ICanSpy.h-1:incl:OvipIas#3 %
    %version: 1 %
    %date_created: Tue Mar  6 12:19:40 2018 %
@endverbatim

@todo     none
*/

#ifndef __ICAN_SPY_H__
#define __ICAN_SPY_H__


/**
@addtogroup CAN_Spy
*   @{
*/

/**** MACROS *************************************************************/

/**
@brief  maximum length of a received CAN message
*/
#define MAXIMUM_CAN_MESSAGE_SIZE 				251

/**
@brief  maximum number of entries that fit inside the circular buffer
*/
#define CIRC_BUFFER_MAX_ENTRIES                 256

/**
@brief  the size of a single entry
*/
#define CIRC_BUFFER_ENTRY_SIZE                  (sizeof(struct canmsg_entry))

/**
@brief  number of bytes occupied by the circular buffer
*/
#define CIRC_BUFFER_FULL_SIZE                   (CIRC_BUFFER_MAX_ENTRIES * CIRC_BUFFER_ENTRY_SIZE)

/**
@brief  size of the counter for the buffer entries
*/
#define SIZE_OF_ENTRY_COUNT                     (sizeof(int))


/**** TYPEDEFS ***********************************************************/

/**
@brief  structure that defines a CAN message
*/
struct canmsg_entry
{
	char payloadLength;                     /*!< message payload length */
	char data[MAXIMUM_CAN_MESSAGE_SIZE];    /*!< message payload data */
	unsigned int msgTimestamp;              /*!< message timestamp in ms */
};

/**
*   @}
*/

#endif /* __ICAN_SPY_H__ */
