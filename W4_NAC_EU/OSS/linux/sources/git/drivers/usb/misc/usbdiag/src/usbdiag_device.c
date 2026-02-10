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

/******************************************************************************************************
 *  History:
 *  Date         	Author           		Reason
 *  24.08.2016      Sergiu Leu				(MRNEVSgp#25660) USB Diag AIO adapting
 *  27.05.2019      Igor Railean            (PSAExSgp#9919) add new entry for SUPPORTED_DIAG_DEVICES table
 *  30.05.2019      Igor Railean            (PSAExSgp#9919) Fix Task for OvipIas#41767 - Remove added trace
 **/

#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/debugfs.h>
#include <linux/usb.h>
#include <linux/usb/hcd.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/gpio.h>
#include <asm/segment.h>
#include <asm/uaccess.h>
#include <linux/buffer_head.h>

#include "usbdiag.h"
#include "usbdiag_trace.h"
#include "usbdiag_device.h"
#include "usbdiag_mon.h"

usb_diag_set_vbus_func_t usb_diag_set_vbus = usb_diag_set_vbusAIO;

static int usb_diag_check_device_valid(struct usb_device *udev );
const struct usbdiag_device_info SUPPORTED_DIAG_DEVICES[] =
{	/*VID    PID     SPEED               */
	{0x114F, 0x0201, USB_DIAG_FULL_SPEED}, /* BTA 2 EU */
	{0x114F, 0x0102, USB_DIAG_HIGH_SPEED}, /* BTA 3 EU */
	{0x114F, 0x0102, USB_DIAG_HIGH_SPEED}, /* BTA 3S Russia */
	{0xFFFF, 0xFFFF, USB_DIAG_HIGH_SPEED}, /* BTA CN */
	{0x2BE9, 0x0103, USB_DIAG_HIGH_SPEED}  /* BTA 3 */
};
const uint8_t SUPPORTED_DIAG_DEVICES_CNT = sizeof(SUPPORTED_DIAG_DEVICES) / sizeof(struct usbdiag_device_info);


/*! \fn static int usb_diag_check_device_valid(struct usb_device *udev )
    \brief Checks if the device is still connected to the host
    \param[in] dev - The device that needs to be checked
    \retval >0 indicates success, negative number error
*/
static int usb_diag_check_device_valid(struct usb_device *udev )
{
	unsigned long jiffies_expire = 0;
	int rc = 0;
	struct usb_interface * interface = NULL;

	if( udev != NULL )
	{
		jiffies_expire = jiffies + msecs_to_jiffies(1000);
		while(!usb_trylock_device(udev))
		{
			/* If we can't acquire the lock after waiting one second,
			 * we're probably deadlocked */
			if (time_after(jiffies, jiffies_expire))
			{
				rc = -EBUSY;
				break;
			}

			msleep(15);
			if (udev->state == USB_STATE_NOTATTACHED)
			{
				rc = -ENODEV;
				break;
			}
			if (udev->state == USB_STATE_SUSPENDED)
			{
				rc = -EHOSTUNREACH;
				break;
			}
		}

		if( 0 == rc )
		{
			/* the device was locked successfully */
			if( udev->actconfig == NULL )
			{
				rc = -ENODEV;
			}
			else
			{
				interface = udev->actconfig->interface[0];
				if(interface && (interface->condition == USB_INTERFACE_UNBINDING ||
						interface->condition == USB_INTERFACE_UNBOUND))
				{
					rc = -ENODEV;
				}
			}

			if( rc != 0 )
			{
				usb_unlock_device(udev);
			}
		}
	}
	else
	{
		rc = -ENODEV;
	}
	return rc;
}

/*! \fn bool usb_diag_is_valid_pidnum( struct usb_device *dev )
    \brief Checks if the supplied device is supported
    \param[in] dev - The device which must be checked
    \retval true if the device is supported, false otherwise
*/

bool usb_diag_is_valid_pidnum( struct usb_device *dev )
{
	bool bValidDevice = false;
	uint16_t idProduct = dev->descriptor.idProduct;
	uint16_t idVendor  = dev->descriptor.idVendor;
	uint8_t idx = 0;
	for (idx = 0; idx < SUPPORTED_DIAG_DEVICES_CNT; ++idx)
	{
		if ((idProduct == SUPPORTED_DIAG_DEVICES[idx].idProduct) &&
		    (idVendor  == SUPPORTED_DIAG_DEVICES[idx].idVendor))
		{
			bValidDevice = true;
			break;
		}
	}

	return bValidDevice;
}

/*! \fn bool usb_diag_is_device_configured( struct usb_device *dev )
    \brief Checks all interface of an usb device if they are configured
    \param[in] dev - The device which interfaces must be checked
    \retval true if the device is correctly configured, false otherwise
*/
bool usb_diag_is_device_configured( struct usb_device *dev )
{
	int i = 0;
	int j = 0;
	bool goodEnumeration = true;
	struct usb_host_config *config = NULL;
	struct usb_interface *intf = NULL;
	bool  foundAtleastOneInterface = false;

	/* dev is not checked because it is verified in a higher layer */
	if( 0 == usb_diag_check_device_valid(dev) )
	{
		for( j = 0; (j < dev->descriptor.bNumConfigurations) && ( goodEnumeration == true ); j++ )
		{
			config = &dev->config[j];
			if( config != NULL )
			{
				 usbdiag_trace(USBDIAG_I"Found configuration...\n");
				 usbdiag_trace(USBDIAG_I"bNumInterfaces = %d \n",config->desc.bNumInterfaces);
				for (i = 0; i < config->desc.bNumInterfaces; i++)
				{
					intf = config->interface[i];
					if( intf != NULL )
					{
						foundAtleastOneInterface = true;
                        usbdiag_trace(USBDIAG_I"checking interface = %d...\n",i);
						if( intf->condition != USB_INTERFACE_BOUND )
						{
                            usbdiag_trace(USBDIAG_I"interface not bound = %d\n",config->interface[i]->altsetting[0].desc.bInterfaceNumber);
							goodEnumeration = false;
							break;
						}
					}
				}
			}
		}
		usb_unlock_device(dev);
		if( foundAtleastOneInterface == false )
		{
			goodEnumeration = false;
		}
	}
	else
	{
		goodEnumeration = false;
        usbdiag_trace(USBDIAG_I"device is already gone, do nothing!\n");
	}
	return goodEnumeration;
}

void usb_diag_set_vbusAIO( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *diag_dev, struct usb_device *hub_dev,bool ATBReset )
{
	if( USB_DIAG_VBUS_OFF == vbus_state )
	{
		usbdiag_trace(USBDIAG_I"USB_DIAG_VBUS_OFF \n");
		gpio_set_value(usb_en_atb_aio_gpio, 1);
		/* Delay - To cater for the discharging on external capacitance on the /EN line and 5V line */
		msleep(100);
	}
	else
	{
		usbdiag_trace(USBDIAG_I"USB_DIAG_VBUS_ON \n");
		gpio_set_value(usb_en_atb_aio_gpio, 0);
		/* Delay - For USB protector MAX16943E chip - need 100 Milli Second delay after power ON for FAULT pin to recover*/
		msleep(100);
	}

	if(( USB_DIAG_VBUS_OFF == vbus_state ) && (true == ATBReset))
	{
		/* Don't increase enumerationCount, if Communication disabled due to MAX enumerationCount reached */
		if (diag_dev->device_state != USB_DEV_COMM_DISABLED)
		{
			/* Don't increase enumerationCount, If Overcurrent detection */
			if (diag_dev->overcurrent_detected == false)
			{
				diag_dev->enumerationCount++; /* the enumeration counter is increased only when the SOC triggers a reset */
				usbdiag_trace(USBDIAG_I" Incrementing diag_dev->enumerationCount = %d\n",diag_dev->enumerationCount);
			}
		}
		/* Don't trigger COM_LOSS - once VBUS OFF */
		diag_dev->device_probed = false;
		usbdiag_trace(USBDIAG_I" diag_dev->device_probed = false\n");
	}
}

/*! \fn void usb_diag_set_vbus( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *hub_dev )
    \brief Switches ON/OFF the vbus for the specified device
    \param[in] vbus_state - The state of VBUS that must be set
    \param[in] diag_dev - The device on which the VBUS must be changed
    \param[in] hub_dev - The device on which the VBUS must be changed
    \retval None
*/
void usb_diag_set_vbusWx( enum USB_DIAG_DEVICE_VBUS vbus_state, struct usbdiag_device *diag_dev, struct usb_device *hub_dev, bool ATBReset )
{
	enum BIT_OPN bit_opn;
	u16 newRegValue = 0x00;

	if( (hub_dev != NULL) && (diag_dev != NULL))
	{
		if( vbus_state == USB_DIAG_VBUS_OFF )
		{
			usbdiag_trace(USBDIAG_I"USB_DIAG_VBUS_OFF \n");
			bit_opn = AND_OPN;
			newRegValue = 0xF7; /*atbPwrDisableBitMask*/
			usb_hub_write_register(hub_dev, /*atbPwrPinWriteAddr*/0x0936, newRegValue);

			/* Delay - To cater for the discharging on external capacitance on the /EN line and 5V line */
			msleep(100);
		}
		else
		{
			usbdiag_trace(USBDIAG_I"USB_DIAG_VBUS_ON \n");
			bit_opn = OR_OPN;
			newRegValue = 0x08; /*atbPwrEnBitMask*/
			usb_hub_write_register(hub_dev, /*atbPwrPinWriteAddr*/0x0936, newRegValue);

			/* Delay - For USB protector MAX16943E chip - need 100 Milli Second delay after power ON for FAULT pin to recover*/
			msleep(100);
		}

		if(( USB_DIAG_VBUS_OFF == vbus_state ) && (true == ATBReset))
		{
			/* Don't increase enumerationCount, if Communication disabled due to MAX enumerationCount reached */
			if (diag_dev->device_state != USB_DEV_COMM_DISABLED)
			{
				/* Don't increase enumerationCount, If Overcurrent detection */
				if (diag_dev->overcurrent_detected == false)
				{
					diag_dev->enumerationCount++; /* the enumeration counter is increased only when the SOC triggers a reset */
					usbdiag_trace(USBDIAG_I" Incrementing diag_dev->enumerationCount = %d\n",diag_dev->enumerationCount);
				}
			}
			/* Don't trigger COM_LOSS - once VBUS OFF */
			diag_dev->device_probed = false;
			usbdiag_trace(USBDIAG_I" diag_dev->device_probed = false\n");
		}
	}
	else
	{
		usbdiag_trace(USBDIAG_E"hub_dev/diag_dev is NULL\n",vbus_state);
	}
}

/*! \fn bool usb_diag_set_hub_register(struct usb_device *hub_dev, u16 regAddress, u8 regValue,bool bitMask, enum BIT_OPN bitOpn )
    \brief Update USB Hub register value with new value
    \param[in] hub_dev - The USB Hub Device Handle
    \param[in] regAddress - HUB Register address to be updated
    \param[in] regValue - New Value to be updated in HUB register
    \param[in] bitMask - BitMask of the bit to be changes in HUB register
    \param[in] bitOpn - Bit operation to be performed on the HUB Register Bits
    \retval TRUE - Register Value update success, FALSE - Otherwise
*/
bool usb_diag_set_hub_register(struct usb_device *hub_dev, u16 regAddress, u8 regValue,bool bitMask, enum BIT_OPN bitOpn )
{
	bool bRetVal = false;
	u8	uRegValue = 0x00;
	u8	uNewValue = 0x00;

	uRegValue = usb_hub_read_register(hub_dev, regAddress);

	if (uRegValue >= 0)
	{
		/* Based on the bitMask, update the new value without affecting the current setting */
		if (bitMask == true)
		{
			switch(bitOpn)
			{
				case	AND_OPN:
					uRegValue = (uRegValue & regValue);
				break;

				case	OR_OPN:
					uRegValue = (uRegValue | regValue);
				break;

				default:
					break;
			}
		}
		else
		{
			/* Overwrite the current register value with new value */
			uRegValue = regValue;
		}

		if(usb_hub_write_register(hub_dev, regAddress, uRegValue) == true)
		{
			/*Validation by read back the content*/
			uNewValue = usb_hub_read_register(hub_dev, regAddress);

			if(uRegValue == uNewValue)
			{
				//usbdiag_trace(USBDIAG_I"Read back is success - Write Value = 0x%x, Read Value = 0x%x\n",uRegValue,uNewValue);
				bRetVal = true;
			}
			else
			{
				usbdiag_trace(USBDIAG_E"Read back is fail - Write Value = 0x%x, Read Value = 0x%x\n",uRegValue,uNewValue);
				bRetVal = false;
			}
		}
		else
		{
			bRetVal = false;
		}
	}

	return bRetVal;
}

/*! \fn bool usb_hub_write_register(struct usb_device *hub_dev, u16 regAddr, u8 regValue)
    \brief Performing write Operation on USB Hub register
    \param[in] hub_dev - The USB Hub Device Handle
    \param[in] regAddr - HUB Register address to be write
    \param[in] regValue - New Value to be write in HUB register
    \retval TRUE - Register write update success, FALSE - Otherwise
*/
bool usb_hub_write_register(struct usb_device *hub_dev, u16 regAddr, u8 regValue)
{
	bool	bRetval = false;
	u16 	wLength = 1;
	u8	buf[2] = {0x00};
	buf[0] = regValue;

	if ( (usb_control_msg(hub_dev, usb_sndctrlpipe(hub_dev, 0),
				/*bRequestTypeWriteReg*/0x03, /*bmRequestTypeWriteReg*/0x41,
				regAddr,/*wIndexParCfgReg*/0x00,buf, wLength, 0)) == wLength)
	{
		bRetval = true;
	}
	else
	{
		usbdiag_trace(USBDIAG_E"Error in hub register write address = 0x%x\n",regAddr);
	}

	return bRetval;
}

/*! \fn u8  usb_hub_read_register(struct usb_device *hub_dev, u16 regAddr)
    \brief Performing write Operation on USB Hub register
    \param[in] hub_dev - The USB Hub Device Handle
    \param[in] regAddr - HUB Register address to be read
    \retval u8 - Register read success, -1 - Otherwise
*/
u8  usb_hub_read_register(struct usb_device *hub_dev, u16 regAddr)
{
	u16 	wLength = 1;
	u8	buf[2] = {0x00};
	u8    OutValue =0;

	if(  usb_control_msg(hub_dev, usb_rcvctrlpipe(hub_dev, 0),
				/*bRequestTypeReadReg*/0x04,/*bmRequestTypeReadReg*/0xC1,
				regAddr,/*wIndexParCfgReg*/0x00,buf, wLength, 0) == wLength)
	{
		OutValue = buf[0];
	}
	else
	{
		usbdiag_trace(USBDIAG_E"Error in usb hub register read = %d\n",regAddr);
		OutValue = -1;
	}

	return OutValue;
}

/*! \fn bool usb_diag_config_hub_register(struct usb_device *hub_dev)
    \brief Configure the USB Hub 84604 - Port 3 for ATB Port Over Current & Power Control
    \param[in] hub_dev - The USB Hub Device Handle
    \retval true - in case HUB configuration success, false - in case HUB configuration success
*/
bool usb_diag_config_hub_register(struct usb_device *hub_dev)
{
	int	bRetval = false;

	/* Disable port3 OCS functionality */
	if(usb_diag_set_hub_register(hub_dev, /*atbOcsFunRegAddr*/0x3C28, /*atbOcsDisRegValue*/0x00,false, NO_OPN))
	{
		/* Configure OCS3(PIO19) pin as general purpose input */
		if(usb_diag_set_hub_register(hub_dev, /*atbOcsPinDirRegAddr*/0x0831, /*atbOcsInputPinCfgVal*/0xF7, true, AND_OPN) )
		{
			/* Disable port3 PWR functionality */
			if( usb_diag_set_hub_register(hub_dev, /*atbPwrFuncRegAddr*/0x3C08, /*atbPwrFuncDisBitMask*/0x24, false, NO_OPN) )
			{
				/* Configure PRTPWR3(PIO43) as general purpose output pin */
				if(usb_diag_set_hub_register(hub_dev, /*atbPwrPinDirRegAddr*/0x0932, /*atbPwrPinDirBitMask*/0x08, true,OR_OPN) )
				{
					/* Configure GPIO (PIO43_OUT) as HIGH - for enable the port */
					if( usb_diag_set_hub_register(hub_dev, /*atbPwrPinWriteAddr*/0x0936, /*atbPwrEnBitMask*/0x08, true,OR_OPN) )
					{
						bRetval = true;
					}
					else
					{
						usbdiag_trace(USBDIAG_E"Configure PRTPWR3(PIO43) as general purpose output pin is failed");
					}
				}
				else
				{
					 usbdiag_trace(USBDIAG_E"Configure PRTPWR3(PIO43) as general purpose output pin is failed");
				}

			}
			else
			{
				 usbdiag_trace(USBDIAG_E"Disable port3 PWR functionality is failed");
			}
		}
		else
		{
			usbdiag_trace(USBDIAG_E"Configure OCS3(PIO19) pin as general purpose input is failed");
		}
	}
	else
	{
		usbdiag_trace(USBDIAG_E"Disabling port3 OCS functionality is failed");
	}
    if (bRetval == true)
    {
        usb_diag_set_vbus_trans(TRANS_INACTIVE);
    }
	return bRetval;
}
