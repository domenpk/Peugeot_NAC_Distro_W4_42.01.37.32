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
#ifndef _USBDIAG_MON_H_
#define _USBDIAG_MON_H_

#define USB_DIAG_TESTING
//#undef USB_DIAG_TESTING

/*
Wave 2 needs to support the following 4 types of ATBs
--------------------------------------------------------------------------------
  ECU				|	USB Mode		|	IdProduct		|	IdVendor		|
--------------------------------------------------------------------------------
BTA 2 EU			|	FS				|	0x0201			|	0x114F
BTA 3 EU			|	HS				|	0x0102			|
BTA 3S Russia		|	HS				|	0x0103			|
BTA CN				|	HS				|	0xFFFF			|	0xFFFF
---------------------------------------------------------------------------------
*/

#define ATB_HS_MSB			0x01
#define ATB_FS_MSB			0x02
#define ATB_CN_HS_MSB		0xFF
#define CN_ATB_VID							0xFFFF
#define CN_ATB_PID							0xFFFF /* older pid used in initial devices */

#define	USB_DIAG_OPN_ACTIVE		(0xF00)

typedef enum USB_DIAG_DEVICE_SPEED
{
	USB_DIAG_UNKNOWN_SPEED = 0,
	USB_DIAG_FULL_SPEED,
	USB_DIAG_HIGH_SPEED
} EDiagDeviceSpeed;

enum state_of_device
{
	USB_DEV_NOT_ENUMERATED = 0,			/* The device is in the initial state */
	USB_DEV_ENUMERATION_STARTED,		/* The enumeration process has started for this device */
	USB_DEV_CONFIGURED,					/* The enumeration process finished with success */
	USB_DEV_COMM_DISABLED				/* Communication with device is disabled */
};

/* Structure holding main chracteristics of supported ATB devices */
struct usbdiag_device_info
{
	uint16_t idVendor;
	uint16_t idProduct;
	EDiagDeviceSpeed device_speed;
};

struct usbdiag_bf
{
	size_t						size;
	unsigned char				*base;
	dma_addr_t					dma;
	void						*instance;
};

struct usbdiag_device
{
	struct list_head device_link;
	struct usb_device *device;
	enum state_of_device device_state;
	int enumerationCount;
	int usbErrorsCounter;
	unsigned long jiffies_at_discovery_time;
	struct usb_interface *data_interface;
	struct urb *write_urb;
	struct urb *read_urb;
	int	rx_endpoint;
	size_t	readsize;
	int	tx_endpoint;
	size_t	writesize;
	u8 bInterval;
	struct usbdiag_bf read_bf;
	struct usbdiag_bf write_bf;
	struct delayed_work device_enum_work;
	struct delayed_work device_urb_work;
	atomic_t usb_device_count;
	atomic_t urb_was_sent;
	bool  error_warning_occured;
	bool  device_probed;
	struct usb_interface *diag_interface;
	__le16 idVendor;
	__le16 idProduct;
	bool overcurrent_detected;
	enum USB_DIAG_DEVICE_SPEED device_speed;
	u8 portnum;
};

struct usbdiag_bus
{
	struct list_head bus_link;
	struct usb_bus *bus;
};
typedef enum USB_DIAG_VBUS_OFF
{
    TRANS_UNKNOWN = -1,
    TRANS_INACTIVE = 0,
    TRANS_ACTIVE = 1,
    TRANS_VBUS_OFF_ENUM_FAIL = 2        /* Case when VBUS is off by Drv due to max enum failures */
}EDiagVbusTrans;

typedef enum USB_DIAG_TARGET_TYPE
{
    TARGET_UNKNOWN 	= -1,
    TARGET_WX 		= 0,
    TARGET_AIO 		= 1
}ETargetType;

extern const int usb_en_atb_aio_gpio;
extern const int usb_fault_atb_aio_gpio;

int usb_diag_register_usbcore( void );
void usb_diag_deregister_usbcore(void);
int usb_diag_parse_command( unsigned char *buf, size_t len );
void usb_diag_enable_monitoring( bool enable );
bool usb_diag_is_submit_allowed( void );
void usb_diag_force_full_speed_connect(bool forcefullspeed);
void usb_diag_set_vbus_trans(EDiagVbusTrans newState);
ETargetType usb_diag_getTargetType( void );
void usb_diag_setTargetType(ETargetType type);
void usb_diag_freeAIOPins( void );

#ifdef USB_DIAG_TESTING
enum USB_DIAG_TEST_ID
{
	USB_DIAG_TEST_VBUS_OFF_ON = 6,
	USB_DIAG_TEST_FORCE_FULL_SPEED,
	USB_DIAG_TEST_SET_ENUM_COUNT,
	USB_DIAG_TEST_MAX
};

#define USB_DIAG_TEST_VBUS_ACTION_OFF		0
#define USB_DIAG_TEST_VBUS_ACTION_ON		1
#define USB_DIAG_TEST_VBUS_ACTION_OFFON	2

#define USB_DIAG_TEST_FORCE_FULL_SPEED	1
#define USB_DIAG_TEST_FORCE_HIGH_SPEED	0
#endif  //USB_DIAG_TESTING
#endif
