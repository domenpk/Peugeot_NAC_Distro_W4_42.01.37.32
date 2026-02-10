/*
 *       Copyright (c) Continental AG and subsidiaries 2013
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
#ifndef _USBDIAG_DEVNODE_H_
#define _USBDIAG_DEVNODE_H_
int __init usb_diag_setup_dev_node(void);
int __init usb_diag_create_dev_node(void);
void usb_diag_destroy_dev_node(void);
int __init usb_diag_create_debugfs_node(void);
void usb_diag_destroy_debugfs_node(void);
int usb_diag_send_message_to_client( char *buffer, size_t nbytes );
#endif
