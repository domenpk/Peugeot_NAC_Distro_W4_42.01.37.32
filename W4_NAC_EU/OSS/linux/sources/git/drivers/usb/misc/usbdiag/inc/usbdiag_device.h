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
#ifndef _USBDIAG_DEVICE_H_
#define _USBDIAG_DEVICE_H_

#include "usbdiag_mon.h"

enum USB_DIAG_DEVICE_VBUS
{
	USB_DIAG_VBUS_ON = 0,
	USB_DIAG_VBUS_OFF
};

enum BIT_OPN
{
    AND_OPN = 0x01,						/* AND operation */
    OR_OPN = 0x02,						/* OR operation */
    NO_OPN = 0x03
};

typedef void (*usb_diag_set_vbus_func_t)( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *dev, struct usb_device *hub_dev, bool ATBReset);
extern usb_diag_set_vbus_func_t usb_diag_set_vbus;
extern const struct usbdiag_device_info SUPPORTED_DIAG_DEVICES[];
extern const uint8_t SUPPORTED_DIAG_DEVICES_CNT; /* Count of supported devices in SUPPORTED_DIAG_DEVICES */

void usb_diag_set_vbusAIO( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *dev, struct usb_device *hub_dev, bool ATBReset);
void usb_diag_set_vbusWx( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *dev, struct usb_device *hub_dev, bool ATBReset);
bool usb_diag_is_device_configured( struct usb_device *dev );
bool usb_diag_is_valid_pidnum( struct usb_device *dev );
bool usb_diag_config_hub_register(struct usb_device *usb_dev);
bool usb_diag_set_hub_register(struct usb_device *diag_dev, u16 regAddress, u8 regValue,bool bitMask, enum BIT_OPN bitOpn );
bool usb_hub_write_register(struct usb_device *diag_dev, u16 regAddr, u8 regValue);
u8  usb_hub_read_register(struct usb_device *diag_dev, u16 regAddr);
#endif
