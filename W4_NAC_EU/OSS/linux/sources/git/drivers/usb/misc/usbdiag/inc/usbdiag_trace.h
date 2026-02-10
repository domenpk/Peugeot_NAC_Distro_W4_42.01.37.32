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
#ifndef _USBDIAG_TRACE_H_
#define _USBDIAG_TRACE_H_

#include <linux/kernel.h>
#include "usbdiag.h"

typedef enum USBDIAG_TRACE_DESTINATION {
    USB_DIAG_TRACE_OFF,
    USB_DIAG_TRACE_PRINTK,
    USB_DIAG_TRACE_KMOD,
    USB_DIAG_TRACE_MAX,
} E_USBDIAG_TRACE_DESTINATION;

#define USB_DIAG_DEFAULT_TRACE_DESTINATION USB_DIAG_TRACE_KMOD

void usbdiag_trace_internal(const char *fmt, const char *file, int line, ... );

#define usbdiag_trace(fmt, args...) usbdiag_trace_internal(fmt, __FUNCTION__, __LINE__, ## args )

void usbdiag_set_trace_destination(E_USBDIAG_TRACE_DESTINATION destination);

#endif
