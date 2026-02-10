/**
 * @file
 *			stl_public.h
 * @brief
 *          Header for STL implementation
 *
 *
 * @par Responsible Developer:
 *          - Marian Postevca
 *          - Continental Cooperation
 * @par Project or Platform:
 *          OVIP
 * @par OS-Version:
 *          Linux
 * @par SW-Package:
 *          Networking
 * @par Bugs:
 *          - none ;-)
 * @note
 *
 * @par Description:
 *
 *
 * @par Module-History (last 10 changes):
 * @verbatim
 *  Date         	Author           		Reason
 *  10.01.2013		Marian Postevca			Removed stl_transmit group and stl_receive group
 *  30.11.2012   	Marian Postevca  		Take over
 *
 *
 * @endverbatim
 *
 * @par Copyright Notice:
 * @verbatim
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
 * @endverbatim
 * @ingroup <doxygen group>
 */
/** @ingroup <doxygen group> */  /* high level group defined in doxygen.h */

#ifndef _STL_PUBLIC_H
#define _STL_PUBLIC_H

#include <inc/conti_config.h>
#include <inc/rtp.h>
#include <inc/pqmgr.h>
/* PROVISORY! only for sys fs calls */
#include <linux/syscalls.h>


int stl_init(void);
struct pqmgr_group * stl_get_receive_group( void );
struct pqmgr_group * stl_get_pre_transmit_group( void );
unsigned int stl_write( unsigned char *buf, unsigned int len, bool blocking );

/*! \fn void util_print_array(const char *hdr_str, unsigned char *msg, unsigned int bytes_to_print )
    \brief Prints the contents of the buffer passed as a parameter
    \param[in] msg - The buffer to print
    \param[in] bytes_to_print - Number of bytes to print
    \retval None
*/
void util_print_array(const char *hdr_str, unsigned char *msg, unsigned int bytes_to_print );

#endif
