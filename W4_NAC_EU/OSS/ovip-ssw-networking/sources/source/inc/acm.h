#ifndef _ACM_H
#define _ACM_H
/*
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
 */

int conti_acm_write(const unsigned char *buf, int count);
int conti_acm_read( unsigned char *buf, const int count );
int conti_acm_is_ready( void );
int acm_init(void);
void acm_exit(void);
#endif
