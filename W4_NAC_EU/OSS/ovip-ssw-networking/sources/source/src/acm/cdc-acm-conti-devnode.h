/*
 *       Copyright (c) Continental AG and subsidiaries 2014.
 *
 *       This program is free software; you can redistribute it and/or
 *       modify it under the terms of the GNU General Public License
 *       as published by the Free Software Foundation; version 2 of the License.
 *
 *       This program is distributed in the hope that it will be useful,
 *       but WITHOUT ANY WARRANTY; without even the implied warranty of
 *       MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *       GNU General Public License for more details.
 *
 *       You should have received a copy of the GNU General Public License
 *       along with this program; if not, write to the Free Software
 *       Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

/**
 *  History:
 *  Date         	Author           		Reason
 *
 */
#ifndef _CDC_ACM_CONTI_DEVNODE_H_
#define _CDC_ACM_CONTI_DEVNODE_H_
#define ACM_TEST
void acm_test_init(void);
void acm_test_deinit(void);
void acm_write_data_test( unsigned char direction, unsigned char *buffer, unsigned int dataSize );

#endif
