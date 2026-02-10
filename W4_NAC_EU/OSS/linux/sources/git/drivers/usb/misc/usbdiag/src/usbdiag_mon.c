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
 *  Date            Author					Reason
 *  24.08.2016      Sergiu Leu				(MRNEVSgp#25660) USB Diag AIO adapting
 *  03.01.2017      Sergiu Leu				(MRNEVSgp#37789) Raise DTC U18A1-00 when usb link is deactivated
 *  08.05.2017      Ionut Frunza            PSAExSgp#4753 - send USB_DEVICE_CTRL 3 times acc. to  GEN-INFO-TS-RESEAUCPUSB.0464 (2), GEN-INFO-TS-RESEAUCPUSB.0465 (2)
 *                                          remove the code corresponding to (MRNEVSgp#37789)
 *  17.11.2017      Eugeniu Ceban           USB requirements conformance update (MRNEVSgp#42812, MRNEVSgp#42813, MRNEVSgp#42816)
 *  15.12.2017      Eugeniu Ceban           usbdiag Full Speed mode device detection fix (only for Wave4)
 *  22.01.2018      Eugeniu Ceban           Add device list based ATB detection (MRNEVSgp#46821)
 *  19.04.2018      Ceban Eugeniu           (WaveXRbt#3055) Wave4 FETE 105: Increase Time out for BTA USB enumeration
 *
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
#include "usbdiag.h"
#include "usbdiag_trace.h"
#include "usbdiag_device.h"
#include "usbdiag_interface.h"
#include "usbdiag_devnode.h"
#include "usbdiag_mon.h"

struct usb_device *g_hub_dev = NULL;

/* Added for force full speed - Start */
#include <linux/io.h>
#define IO_ADDRESS(x)   (void __iomem *)ioremap_nocache(x,sizeof(void*))

/* USBC_n_PORTSC1 Register --> PFSC (24Bit) */
#define PFSC_MASK         		(0x01000000U)
#define PFSC_BIT_FIELD 		(24)
#define USBC_UH1_PORTSC1   	(0x02184384U)
/* Added for force full speed - End */

#define DEVICE_COM_LOSS_INTERVAL 				1000U		/* in ms */
#define DEVICE_INTERRUPT_QUERY_INTERVAL 		128U		/* in ms */
#define DEVICE_ENUM_INTERVAL					2000U		/* in ms */
#define DEVICE_ERROR_CHECK_INTERVAL				1000U		/* in ms */
#define DEVICE_ATTACH_CHECK_INTERVAL			15000U		/* in ms */
#define DEVICE_LIFECYCLE_CTRL_MESSAGE_INTERVAL  50U		    /* in ms */

#define MAX_ENUMERATION_HS_ATTEMPTS		(3U)
#define MAX_ENUMERATION_FS_ATTEMPTS		(3U)
#define MAX_ENUMERATION_ATTEMPTS			(MAX_ENUMERATION_HS_ATTEMPTS + MAX_ENUMERATION_FS_ATTEMPTS)
#define CTRL_MSGS_IN_SEQ                3

#define USB_IN_TRANSFER					1

#define SETUP_PACKET_BYTE_1				0x80U
#define SETUP_PACKET_BYTE_2				0x06U

#define INTERRUPT_BUFFER_SIZE			6U /* bytes */
#define BULK_BUFFER_SIZE				2U /* bytes */

#define USB_DEVICE_STS_OFFSET			0U
#define CONNECTED_MASK					0x01U

#define DEVICE_CONNECTED				1U
#define DEVICE_DISCONNECTED				0U

#define USB_ERROR_RATE_WARNING_MIN		100U
#define USB_ERROR_RATE_WARNING_MAX		1000U

const int usb_en_atb_aio_gpio 	 = (1 * 32 + 28); /* gpio2[28] */
const int usb_fault_atb_aio_gpio = (1 * 32 + 26); /* gpio2[26] */
static atomic_t targetType =  ATOMIC_INIT(TARGET_UNKNOWN);

struct device_discovered
{
	struct work_struct device_discovery_work;
	struct usb_device *device;
};

struct error_notification
{
	struct work_struct error_notification_work;
	struct usb_device *device;
};

typedef enum USBDIAG_CAN_STATE
{
    CAN_STATE_UNINITIALIZED,
    CAN_STATE_OFF,
    CAN_STATE_ON,

} USBDIAG_CAN_STATE_E;

static char* g_DiagString[USB_DIAG_ID_MAX] =
{
	"USB_DIAG_ID_DEV_STATE",	/*!< USB device power state */
	"USB_DIAG_ID_ERROR_RATE",   /*!< USB device error rate has reached a threshold */
	"USB_DIAG_ID_FULL_SPEED",   /*!< USB device is in full speed mode (12 Mbit/s) */
	"USB_DIAG_ID_LINK_DISABLED" /*!< USB device communication is disabled */
};

static char* g_DiagDTCStateString[2] =
{
	"ABSENT",
	"PRESENT"
};

static volatile EDiagVbusTrans g_vbus_trans_sts = TRANS_UNKNOWN;
static inline bool usb_diag_is_monitoring_on( void );
static void usb_diag_send_dtc_buffer(enum USB_DIAG_MESSAGE_ID dtc_type, int dtc_state, short int vid, short int pid );
static void usb_diag_send_warning_buffer(enum USB_DIAG_MESSAGE_ID wrn_type, short int vid, short int pid, int port );
static void usb_diag_bus_deinit(struct usb_bus *ubus);
static int usb_diag_notify(  struct notifier_block *self,
					   	     unsigned long action,
					   	     void *dev );
static void usb_diag_bus_init( struct usb_bus *ubus );
static void usb_diag_error_notification(struct work_struct *work);
static void usb_diag_send_error_notif( struct usb_device *udev );
static inline void usb_diag_device_init( struct usbdiag_device *udev, struct usb_device *device );
static struct usbdiag_device *usb_diag_device_add( struct usb_device *device );
static void usb_diag_device_dereference( struct usbdiag_device *udev );
static void usb_diag_device_remove( struct usbdiag_device *udev );
static void usb_diag_device_discovery_callback(struct work_struct *work);
static void usb_diag_handle_device(struct usb_device *udev );
static bool usb_diag_is_my_device(struct usb_device *udev_to_look );
static bool usb_diag_is_device_monitorable(struct usb_device *udev_to_look );
static void usb_diag_submit(struct usb_bus *ubus, struct urb *urb);
static void usb_diag_submit_error(struct usb_bus *ubus, struct urb *urb, int error);
static void usb_diag_complete(struct usb_bus *ubus, struct urb *urb, int status);
static struct urb * usbdiag_alloc_read_buffer( struct usbdiag_device *diag_dev );
static void usbdiag_free_read_buffer( struct usbdiag_device *diag_dev );
static struct urb * usbdiag_alloc_write_buffer( struct usbdiag_device *diag_dev );
static struct usbdiag_device * usb_diag_lookup_device(struct usb_device *udev_to_look );
static void usb_diag_device_urb_callback(struct work_struct *work);
static void usbdiag_read_int_callback(struct urb *urb);
static void usbdiag_write_bulk_callback(struct urb *urb);
static int usb_diag_create_workqueues( struct workqueue_struct **workqueue );
static void usb_diag_device_error_callback(struct work_struct *work);
static void usb_diag_device_enum_callback(struct work_struct *work);
static void usb_diag_device_attach_timeout_callback(struct work_struct *work);
static int usbdiag_init_urbs( struct usbdiag_device *diag_dev );
static void usbdiag_submit_device_alive_work( struct usbdiag_device *diag_dev, unsigned int delay );
static int usbdiag_submit_read_urb( struct usbdiag_device *diag_dev );
static void usb_diag_destroy_device_list( struct workqueue_struct **workqueue );
static int usb_diag_probe( struct usb_interface *intf, const struct usb_device_id *id );
static void usb_diag_kill_urbs( struct usbdiag_device *diag_dev );
static void usb_diag_disconnect( struct usb_interface *intf );
static int usb_diag_send_can_state( USBDIAG_CAN_STATE_E can_state );
static int usb_diag_send_bulk_req( struct usbdiag_device *diag_dev, USBDIAG_CAN_STATE_E can_state );
static bool usb_diag_bus_is_present( int bus_num);
static void usb_diag_destroy_bus_list( void );
static void usb_diag_initAIOPins( void );
static void atb_device_lifecycle_control(struct work_struct *work);


#ifdef CONFIG_PM
static int usb_diag_suspend(struct usb_interface *intf, pm_message_t message);
static int usb_diag_resume(struct usb_interface *intf);
static int usb_diag_reset_resume(struct usb_interface *intf);
#endif

static struct usb_mon_operations g_usbmon = {
	.urb_submit =	usb_diag_submit,
	.urb_submit_error = usb_diag_submit_error,
	.urb_complete =	usb_diag_complete,
};

static struct notifier_block g_notify_nb = {
	.notifier_call = 	usb_diag_notify,
};

static DEFINE_MUTEX(g_usbmon_lock);											/* lock for parsing the device list */
static LIST_HEAD(g_usbmon_devices);											/* All devices we know: struct usbdiag_device */
static LIST_HEAD(g_usbmon_bus);

static unsigned char 				g_comm_buffer[MAXIMUM_MESSAGE_SIZE];	/* Communication buffer between driver and user mode */
static bool 						g_monitoring_enabled = true;			/* flag to control the monitoring of the ATB/DVD */
static struct workqueue_struct 		*g_workqueue = NULL;					/* The workqueue on which all work items are executing */
static 								DEFINE_SPINLOCK(g_submit_lock);			/* A spinlock to protect the g_submit_allowed flag */
static bool							g_submit_allowed = true;				/* A flag to permit or deny queue-ing on g_workqueue */
static struct delayed_work 			g_error_check_work;						/* Work item that executes once per second to check the error rate */
static struct delayed_work 			g_device_attach_timeout_work;			/* Work item that executes 12 Second after driver start to check the device attach status */
DECLARE_DELAYED_WORK(g_device_control_work, atb_device_lifecycle_control);  /* Work item that sends USB_DEVICE_CTRL message when CAN network goes to normal or to sleep  */
static atomic_t                     g_received_can_state = ATOMIC_INIT(CAN_STATE_UNINITIALIZED);
static atomic_t                     g_engine_crank_state = ATOMIC_INIT(ENGINE_CRANK_ON);
static bool 			     		g_is_overcurrent_processing;

static const struct usb_device_id 	usb_diag_ids[] =
{
	{ USB_INTERFACE_INFO(USB_SUBCLASS_VENDOR_SPEC, 0xFF, 0xFF) }, /* interface we are interested in */
	{ }
};

MODULE_DEVICE_TABLE(usb, usb_diag_ids);

static struct usb_driver g_usb_diag_driver = {
	.name =		"usbdiag_conti",
	.probe =	usb_diag_probe,
	.disconnect =	usb_diag_disconnect,
#ifdef CONFIG_PM
	.suspend =	usb_diag_suspend,
	.resume =	usb_diag_resume,
	.reset_resume =	usb_diag_reset_resume,
#endif
	.id_table =	usb_diag_ids,
#ifdef CONFIG_PM
	.supports_autosuspend = 1,
#endif
};

void usb_diag_set_vbus_trans( EDiagVbusTrans newState )
{
    g_vbus_trans_sts = newState;
}

static volatile EDiagVbusTrans usb_diag_get_vbus_trans(void)
{
    return g_vbus_trans_sts;
}
/*! \fn inline bool usb_diag_is_submit_allowed( void )
    \brief Returns the global flag value that permits or restricts queue-ing work
    \retval If true queue-ing is allowed, false otherwise
*/
inline bool usb_diag_is_submit_allowed( void )
{
	return g_submit_allowed;
}

/*! \fn static inline bool usb_diag_is_monitoring_on( void )
    \brief Returns the global flag value that permits or restricts monitoring of ATB device
    \retval If true queue-ing is allowed, false otherwise
*/
static inline bool usb_diag_is_monitoring_on( void )
{
	return g_monitoring_enabled;
}

/*! \fn static void usb_diag_send_dtc_buffer(enum USB_DIAG_MESSAGE_ID dtc_type, int dtc_state, short int vid, short int pid )
    \brief Sends a DTC notification to user mode
    \param[in] dtc_type - The type of the dtc
    \param[in] dtc_state - The state of the dtc(present or absent)
    \param[in] vid - The VID of the device on which the dtc occurred
    \param[in] pid - The PID of the device on which the dtc occurred
    \retval None
*/
static void usb_diag_send_dtc_buffer(enum USB_DIAG_MESSAGE_ID dtc_type, int dtc_state, short int vid, short int pid )
{
	if( dtc_state >= 0 && dtc_state <= 1 )
	{
		g_comm_buffer[0] = USB_DIAG_TYPE_DTC;
		g_comm_buffer[1] = dtc_type;
		g_comm_buffer[2] = (char)dtc_state;
		memcpy(g_comm_buffer + 3, &vid, sizeof(short int) );
		memcpy(g_comm_buffer + 5, &pid, sizeof(short int) );
		usbdiag_trace(USBDIAG_I"Sending DTC: type = %s : state = %s : vid = 0x%04x : pid = 0x%04x\n",
				g_DiagString[dtc_type],
				g_DiagDTCStateString[dtc_state],
				vid,
				pid );
		(void)usb_diag_send_message_to_client(g_comm_buffer, 7);
	}
}

/*! \fn static void usb_diag_send_warning_buffer(enum USB_DIAG_MESSAGE_ID wrn_type, short int vid, short int pid, int port )
    \brief Sends a warning notification to user mode
    \param[in] wrn_type - The type of the warning
    \param[in] vid - The VID of the device on which the warning occurred
    \param[in] pid - The PID of the device on which the warning occurred
    \param[in] port - The port on which the warning occurred
    \retval None
*/
static void usb_diag_send_warning_buffer(enum USB_DIAG_MESSAGE_ID wrn_type, short int vid, short int pid, int port )
{
	g_comm_buffer[0] = USB_DIAG_TYPE_WARNING;
	g_comm_buffer[1] = wrn_type;
	memcpy(g_comm_buffer + 2, &vid, sizeof(short int) );
	memcpy(g_comm_buffer + 4, &pid, sizeof(short int) );
	memcpy(g_comm_buffer + 6, &port, sizeof(int) );
	usbdiag_trace(USBDIAG_I"Sending WARNING: type = %s : vid = 0x%04x : pid = 0x%04x : port = %d\n",
					g_DiagString[wrn_type],
					vid,
					pid,
					port);
	(void)usb_diag_send_message_to_client(g_comm_buffer, 10);
}

/*! \fn static void usb_diag_dissolve(struct usb_bus *ubus)
    \brief Deinitialize the monitored bus
    \param[in] ubus - The bus that is monitored
    \retval None
*/
static void usb_diag_bus_deinit(struct usb_bus *ubus)
{
	if( ubus != NULL )
	{
		if (ubus->monitored)
		{
			ubus->monitored = 0;
			mb();
		}

		ubus->mon_bus = NULL;
		mb();
	}
}

/*! \fn static int usb_diag_notify(  struct notifier_block *self, unsigned long action,void *dev )
    \brief Called by the kernel in case a usb device is added/removed or a usb bus is added/removed
    \param[in] self - The usb_notifier_list
    \param[in] action - The action that occurred either bus insert/removal, or device insert/removal
    \param[in] dev - If the action is USB_BUS_ADD/USB_BUS_REMOVE then dev is a usb_device struct;
    				 If the action is USB_DEVICE_ADD/USB_DEVICE_REMOVE then dev is a usb_bus struct;
    \retval NOTIFY_OK
*/
static int usb_diag_notify(  struct notifier_block *self,
					   	     unsigned long action,
					   	     void *dev )
{
	struct usb_bus *ubus = NULL;
	struct usbdiag_bus *diag_notify = NULL;
	struct usbdiag_bus *next = NULL;
	bool present = false;

	switch (action)
	{
	case USB_BUS_ADD:
		ubus = (struct usb_bus*)dev;
		usbdiag_trace(USBDIAG_I"added  bus = %d\n",ubus->busnum);
		diag_notify = kmalloc(sizeof(struct usbdiag_bus), GFP_KERNEL);
		if(NULL != diag_notify)
		{
			mutex_lock(&g_usbmon_lock);
			present = usb_diag_bus_is_present(ubus->busnum);
			if( true == present )
			{
				mutex_unlock(&g_usbmon_lock);
				kfree(diag_notify);
				break;
			}
			else
			{
				diag_notify->bus = ubus;
				list_add_tail(&diag_notify->bus_link, &g_usbmon_bus);
				usbdiag_trace(USBDIAG_I"adding automotive bus = %d\n",ubus->busnum);
				usb_diag_bus_init(ubus);
			}
			mutex_unlock(&g_usbmon_lock);
		}

		break;
	case USB_BUS_REMOVE:
		ubus = (struct usb_bus*)dev;
		mutex_lock(&g_usbmon_lock);
		list_for_each_entry_safe(diag_notify, next, &g_usbmon_bus, bus_link)
		{
			if( diag_notify->bus->busnum == ubus->busnum )
			{
				list_del(&diag_notify->bus_link);
				usb_diag_bus_deinit(ubus);
				kfree(diag_notify);
				usbdiag_trace(USBDIAG_I"removed automotive bus = %d\n",ubus->busnum);
				break;
			}
		}
		mutex_unlock(&g_usbmon_lock);
		break;
	case USB_DEVICE_ADD:
		break;

	case USB_DEVICE_REMOVE:
		break;
	}
	return NOTIFY_OK;
}

/*! \fn static int usb_diag_bus_is_present( int bus_num)
    \brief Verify if the bus is already added in the buses list
    \param[in] bus_num - The bus number that must be searched in the list
    \retval True - in case the bus is already in the buses list, false - otherwise
 */

static bool usb_diag_bus_is_present( int bus_num)
{
	bool present = false;
	struct usbdiag_bus *diag_notify = NULL;

	list_for_each_entry (diag_notify, &g_usbmon_bus, bus_link)
	{
		if( bus_num == diag_notify->bus->busnum )
		{
			present = true;
			break;
		}
	}
	return present;
}

/*! \fn static void usb_diag_bus_init( struct usb_bus *ubus )
    \brief Creates and inits the required structures to monitor the bus
    \param[in] ubus - The bus that needs to be monitored
    \retval None
*/
static void usb_diag_bus_init( struct usb_bus *ubus )
{
	ubus->mon_bus = NULL;
	ubus->monitored = 1;
    usbdiag_trace(USBDIAG_I"Inited bus %d\n",ubus->busnum);
}

/*! \fn static void usb_diag_error_notification(struct work_struct *work)
    \brief Called in case there is an USB protocol error on a monitored device
    \param[in] work - The work object
    \retval None
*/
static void usb_diag_error_notification(struct work_struct *work)
{
	struct error_notification *error_notif = container_of(work, struct error_notification, error_notification_work);
	struct usbdiag_device *diag_dev = NULL;
	struct usb_device *udev = NULL;

	mutex_lock(&g_usbmon_lock);
	udev =  error_notif->device;
	if( ( diag_dev = usb_diag_lookup_device( udev ) ) == NULL )
	{
		/* the device is not monitored currently so ignore the error */
	}
	else if( ( diag_dev->device_state == USB_DEV_CONFIGURED ) || (diag_dev->device_state == USB_DEV_ENUMERATION_STARTED ) )
	{
		 if(diag_dev->overcurrent_detected == false)
		{
			diag_dev->usbErrorsCounter++;
			usbdiag_trace(USBDIAG_I"Increasing usbErrorsCounter = %d \n",diag_dev->usbErrorsCounter);
		}
		else
		{
			usbdiag_trace(USBDIAG_I"Overcurrent Case - NOT Increasing usbErrorsCounter = %d \n",diag_dev->usbErrorsCounter);
		}
	}

	kfree(error_notif);
	mutex_unlock(&g_usbmon_lock);
	usb_put_dev(udev);
}

/*! \fn static void usb_diag_send_error_notif( struct usb_device *udev )
    \brief Schedules a work item to process the URB error
    \param[in] work - The work item
    \retval None
*/
static void usb_diag_send_error_notif( struct usb_device *udev )
{
	struct error_notification *error_notif = NULL;
	unsigned long flags;

	spin_lock_irqsave(&g_submit_lock, flags);
	if( true == usb_diag_is_submit_allowed() )
	{
		if( g_workqueue != NULL )
		{
			if( ( error_notif = kzalloc(sizeof(struct error_notification), GFP_ATOMIC) ) == NULL )
			{
                usbdiag_trace(USBDIAG_E"Cannot allocate memory for error notification, serious error");
			}
			else
			{
				usb_get_dev(udev);
				error_notif->device = udev;
				INIT_WORK(&(error_notif->error_notification_work), usb_diag_error_notification);
				queue_work(g_workqueue, &(error_notif->error_notification_work));
			}
		}
	}
	spin_unlock_irqrestore(&g_submit_lock, flags);
}

/*! \fn static inline void usb_diag_device_init( struct usbdiag_device *udev, struct usb_device *device )
    \brief Initializes the members of usbdiag_device structure
    \param[in] udev - The structure to initialize
    \param[in] device - The device that was added
    \retval None
*/
static inline void usb_diag_device_init( struct usbdiag_device *udev, struct usb_device *device )
{
	uint8_t idx = 0;
	udev->device = device;
	udev->idVendor = device->descriptor.idVendor;
	udev->idProduct = device->descriptor.idProduct;
	udev->portnum = device->portnum;
	udev->device_state = USB_DEV_ENUMERATION_STARTED;
	usbdiag_trace(USBDIAG_I"udev->device_state = USB_DEV_ENUMERATION_STARTED\n");
	udev->usbErrorsCounter = 0;
	udev->jiffies_at_discovery_time = jiffies;
	udev->error_warning_occured = false;
	udev->device_probed = false;
	udev->overcurrent_detected = false;
	g_is_overcurrent_processing = false;
	atomic_set(&udev->urb_was_sent, 0);
	udev->device_speed = USB_DIAG_UNKNOWN_SPEED; /* default speed value for unknown devices */

	/* Search in supported device list and set speed */
	for (idx = 0; idx < SUPPORTED_DIAG_DEVICES_CNT; ++idx)
	{
		if ((udev->idVendor == SUPPORTED_DIAG_DEVICES[idx].idVendor) &&
		    (udev->idProduct == SUPPORTED_DIAG_DEVICES[idx].idProduct))
			{
				udev->device_speed = SUPPORTED_DIAG_DEVICES[idx].device_speed;
				usbdiag_trace(USBDIAG_I"[usb_diag_device_init] Detected supported device: VID=0x%04X PID=0x%04X\n",udev->idVendor, udev->idProduct);
				break;
			}
	}
	if (udev->device_speed == USB_DIAG_UNKNOWN_SPEED)
	{
		usbdiag_trace(USBDIAG_I"[usb_diag_device_init] Detected unsupported device: VID=0x%04X PID=0x%04X\n",udev->idVendor, udev->idProduct);
	}
	/* Reset "USB speed reduced to Full Speed" and "USB link disabled" DTCs */
	/* when a new device is initialized (MRNEVSgp#42812) */
	usb_diag_send_dtc_buffer( USB_DIAG_ID_FULL_SPEED,
							  DTC_STATE_ABSENT,
							  udev->device->descriptor.idVendor,
							  udev->device->descriptor.idProduct );
	usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
							  DTC_STATE_ABSENT,
							  udev->device->descriptor.idVendor,
							  udev->device->descriptor.idProduct );
}

/*! \fn static usbdiag_device *usb_diag_device_add( struct usb_device *device )
    \brief Adds the respective device to the monitoring system
    \param[in] device - The device that was added
    \retval In case of success non null pointer, NULL otherwise
*/
static struct usbdiag_device *usb_diag_device_add( struct usb_device *device )
{
	struct usbdiag_device *udev = NULL;

	if ((udev = kzalloc(sizeof(struct usbdiag_device), GFP_KERNEL)) == NULL)
	{
        usbdiag_trace(USBDIAG_E"error adding device VID: 0x%x, PID: 0x%x, PORT: %d\n",device->descriptor.idVendor, device->descriptor.idProduct, device->portnum);
	}
	else
	{
		unsigned long flags;

		usb_diag_device_init(udev,device);
		usb_get_dev(device);
		atomic_set(&udev->usb_device_count, 1);
		INIT_DELAYED_WORK(&(udev->device_enum_work), usb_diag_device_enum_callback);

		spin_lock_irqsave(&g_submit_lock, flags);
		if( true == usb_diag_is_submit_allowed() )
		{
			if( g_workqueue != NULL )
			{
				//Host_tr13 - Transition from READY_X state to UNCONFIGURED_X state
				usbdiag_trace(USBDIAG_I"Increment enumerationCount for first time enumeration\n");
				udev->enumerationCount = 1;

				usbdiag_trace(USBDIAG_I"Queuing usb_diag_device_enum_callback\n");
				queue_delayed_work(g_workqueue, &(udev->device_enum_work), msecs_to_jiffies(DEVICE_ENUM_INTERVAL));
			}
		}
		spin_unlock_irqrestore(&g_submit_lock, flags);

		INIT_DELAYED_WORK(&(udev->device_urb_work), usb_diag_device_urb_callback);
	}
	return udev;
}

/*! \fn static void usb_diag_device_dereference( struct usbdiag_device *udev )
    \brief Dereferences all the usb_device structures already referenced
    \param[in] udev - The structure which has the object that needs to be dereferenced
    \retval None
*/
static void usb_diag_device_dereference( struct usbdiag_device *udev )
{
	if( atomic_read(&udev->usb_device_count) > 0 )
	{
		int i = 0;
		int ref_count = atomic_read(&udev->usb_device_count);
        usbdiag_trace(USBDIAG_I"struct usb_device is still referenced = %d, dereferencing...\n",ref_count);
		for( i = 0; i < ref_count; i++)
		{
			usb_put_dev(udev->device);
		}
		atomic_set(&udev->usb_device_count, 0);
	}
	udev->device = NULL;
}

/*! \fn static void usb_diag_device_dereference( struct usbdiag_device *udev )
    \brief Destroys a usbdiag_device structure
    \param[in] udev - The structure which must be destroyed
    \retval None
*/
static void usb_diag_device_remove( struct usbdiag_device *udev )
{
	cancel_delayed_work_sync( &udev->device_enum_work ); /* we're not using flush_delayed_work_sync because
														  ** that function doesn't wait for the timevalue in which the work item must be executed,
														  **  but schedules it immediately we could have some inconsistencies if we don't wait for the specified timeout,
														  **  because of this we use cancel_delayed_work_sync, which cancels the work item if it's not executing,
														  **  or waits for it to finish if it's executing */
	cancel_delayed_work_sync( &udev->device_urb_work );
	/* we can do this(without the protection of a mutex) because all of the work items that could have worked with the structure are now gone,
	 * or are blocked from submitting new work */
	usb_diag_device_dereference(udev);
    usbdiag_trace(USBDIAG_I"Removing device VID: 0x%x, PID: 0x%x, PORT: %d\n",udev->idVendor, udev->idProduct, udev->portnum);
	kfree(udev);
}

/*! \fn static void usb_diag_device_discovery_callback(struct work_struct *work)
    \brief Work item executed when a device on the automotive bus receives the get device descriptor command
    \param[in] work - The work object
    \retval None
*/
static void usb_diag_device_discovery_callback(struct work_struct *work)
{
	struct device_discovered *dev_discovered = container_of(work, struct device_discovered, device_discovery_work);
	struct usbdiag_device *diag_dev = NULL;
	struct usb_device *udev = NULL;

	mutex_lock(&g_usbmon_lock);
	udev = dev_discovered->device;
	if( ( diag_dev = usb_diag_lookup_device( udev ) ) == NULL )
	{
		if(usb_diag_is_my_device( udev ) == true)
		{
        		usbdiag_trace(USBDIAG_I"Can't find device,adding...\n");
			diag_dev = usb_diag_device_add(udev);
			list_add_tail(&diag_dev->device_link, &g_usbmon_devices);
	 		usbdiag_trace(USBDIAG_I"Added ATB device into USBMON -  VID:0x%x, PID:0x%x, PORT: %d, BUS: %d\n",diag_dev->device->descriptor.idVendor,diag_dev->device->descriptor.idProduct, diag_dev->device->portnum,diag_dev->device->bus->busnum);

			usbdiag_trace(USBDIAG_I"Cancel ATTACH_TIMOUT work item\n");
			/* ATB device attached and identified, immediately Cancel attach timeout work item from workqueue  */
			cancel_delayed_work( &g_device_attach_timeout_work );
		}
	}
	else
	{
		if( ( diag_dev->device_state == USB_DEV_NOT_ENUMERATED ) || ( diag_dev->device_state == USB_DEV_CONFIGURED ) )
		{
			usb_diag_device_dereference(diag_dev); /* release the old device since we lost it */
			usb_diag_device_init(diag_dev, udev);
			cancel_delayed_work( &diag_dev->device_enum_work ); /* cancel any work already pending */

            		usbdiag_trace(USBDIAG_I"handling device VID: 0x%x PID: 0x%x PORT: %d ENUM_COUNT = %d BUS = %d\n",
					       diag_dev->device->descriptor.idVendor,
					       diag_dev->device->descriptor.idProduct,
					       diag_dev->device->portnum,
					       diag_dev->enumerationCount,
					       udev->bus->busnum);

			/* After 3 failed attempts in HS mode driver will force FS reconnection and will try again */
			/* it is need to separate the case when a HS device had 3 failed HS attempts and then 3 failed FS attempts */
			/* with the case of a FS device with 3 failed attempts */
			if( ((diag_dev->enumerationCount > MAX_ENUMERATION_ATTEMPTS) && (USB_DIAG_HIGH_SPEED == diag_dev->device_speed)) ||
			    ((diag_dev->enumerationCount > MAX_ENUMERATION_FS_ATTEMPTS) && (USB_DIAG_FULL_SPEED == diag_dev->device_speed)) )
			{
				//Host_tr9 : Transition from FS_ENUM_ATTEMPT_X to FAULT_X

				/* need to disable the connection with the device, switch Vbus off */
				usbdiag_trace(USBDIAG_E"disabling communication with device...\n");
				usbdiag_trace(USBDIAG_E"VBUS OFF - MAX Enumeration count (%d) reached\n", diag_dev->enumerationCount);
                usb_diag_set_vbus_trans(TRANS_VBUS_OFF_ENUM_FAIL);
				usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);

				diag_dev->device_state = USB_DEV_COMM_DISABLED;
				usbdiag_trace(USBDIAG_E"diag_dev->device_state = USB_DEV_COMM_DISABLED\n");

				usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
										  DTC_STATE_PRESENT,
										  diag_dev->device->descriptor.idVendor,
										  diag_dev->device->descriptor.idProduct );

				usb_diag_send_warning_buffer( USB_DIAG_ID_LINK_DISABLED,
											  diag_dev->device->descriptor.idVendor,
											  diag_dev->device->descriptor.idProduct,
											  diag_dev->device->portnum );
			}
			else
			{
				unsigned long flags;

				spin_lock_irqsave(&g_submit_lock, flags);
				if( true == usb_diag_is_submit_allowed() )
				{
					if( g_workqueue != NULL )
					{
						usb_get_dev(udev); /* get the new device */
						atomic_set(&diag_dev->usb_device_count, 1);
						usbdiag_trace(USBDIAG_I"Queuing usb_diag_device_enum_callback\n");
						queue_delayed_work(g_workqueue, &(diag_dev->device_enum_work), msecs_to_jiffies(DEVICE_ENUM_INTERVAL));
					}
				}
				spin_unlock_irqrestore(&g_submit_lock, flags);
			}
		}
		else
		{
			usbdiag_trace(USBDIAG_I"diag_dev->device_state = %d\n", diag_dev->device_state);
		}
	}

	mutex_unlock(&g_usbmon_lock);
	kfree(dev_discovered);
	usb_put_dev(udev);
}

/*! \fn static void usb_diag_handle_device(struct usb_device *udev )
    \brief 	Schedules a work item to add it to the monitoring list
    \param[in] udev - The device that is being enumerated by the usbcore
    \retval None
*/
static void usb_diag_handle_device(struct usb_device *udev )
{
	struct device_discovered *dev_discovered = NULL;
	unsigned long flags;

	spin_lock_irqsave(&g_submit_lock, flags);
	if( true == usb_diag_is_submit_allowed() )
	{
		if( ( dev_discovered = kzalloc(sizeof(struct device_discovered), GFP_ATOMIC) ) == NULL )
		{
            usbdiag_trace(USBDIAG_E"Cannot allocate memory for discovered device,serious error");
		}
		else
		{
			if( g_workqueue != NULL )
			{
				usb_get_dev(udev);
				dev_discovered->device = udev;
				INIT_WORK(&(dev_discovered->device_discovery_work), usb_diag_device_discovery_callback);
				queue_work(g_workqueue, &(dev_discovered->device_discovery_work));
			}
			else
			{
				kfree(dev_discovered);
			}
		}
	}
	spin_unlock_irqrestore(&g_submit_lock, flags);
}

/*! \fn static bool usb_diag_is_my_device(struct usb_device *udev_to_look )
    \brief Checks if the device passed as a parameter is the ATB
    \param[in] udev_to_look - The device that must be checked
    \retval true - in case the device must be monitored, false - otherwise
*/
static bool usb_diag_is_my_device(struct usb_device *udev_to_look )
{
	return usb_diag_is_valid_pidnum(udev_to_look);
}

/*! \fn static bool usb_diag_is_device_monitorable(struct usb_device *udev_to_look )
    \brief Checks if the device passed as a parameter is a device that we must monitor
    \param[in] udev_to_look - The device that must be checked
    \retval true - in case the device must be monitored, false - otherwise
*/
static bool usb_diag_is_device_monitorable(struct usb_device *udev_to_look )
{
	bool bMyDevice = false;

	if( true == usb_diag_is_monitoring_on() )
	{
		if( udev_to_look != NULL )
		{
			if( 0 != udev_to_look->descriptor.idVendor || 0 != udev_to_look->descriptor.idProduct )
			{
				if( usb_diag_is_valid_pidnum( udev_to_look ) == true )
				{
					bMyDevice = true;
				}
			}
		}
	}
	return bMyDevice;
}

/*! \fn static void usb_diag_submit(struct usb_bus *ubus, struct urb *urb)
    \brief Called by the kernel in case a urb was submitted
    \param[in] ubus - The usb bus on which the request was submitted
    \param[in] urb - The request that was issued
    \retval None
*/
static void usb_diag_submit(struct usb_bus *ubus, struct urb *urb)
{

}

/*! \fn static void usb_diag_submit_error(struct usb_bus *ubus, struct urb *urb, int error)
    \brief Called by the kernel in case the urb could not be processed
    \param[in] ubus - The usb bus on which the request was submitted
    \param[in] urb - The request that was issued and failed
    \param[in] error - The code of the error that occurred
    \retval None
*/
static void usb_diag_submit_error(struct usb_bus *ubus, struct urb *urb, int error)
{
	if( true == usb_diag_is_device_monitorable( urb->dev ) )
	{
		usb_diag_send_error_notif( urb->dev);
	}
}


/*! \fn static void usb_diag_complete(struct usb_bus *ubus, struct urb *urb, int status)
    \brief Called by the kernel in case a urb is completed, in interrupt context,cannot sleep!!!
    \param[in] ubus - The usb bus on which the request was submitted
    \param[in] urb - The request that was issued
    \param[in] status - The status code of the urb
    \retval None
*/
static void usb_diag_complete(struct usb_bus *ubus, struct urb *urb, int status)
{
	struct usb_device *usb_dev = NULL;

	usb_dev = urb->dev;

	if( true == usb_diag_is_device_monitorable( usb_dev ) )
	{
		if( usb_endpoint_type(&urb->ep->desc) == USB_ENDPOINT_XFER_CONTROL )
		{
			if( USB_IN_TRANSFER == usb_urb_dir_in(urb) )
			{
				if( ( urb->setup_packet[0] == SETUP_PACKET_BYTE_1 )
						&& ( urb->setup_packet[1] == SETUP_PACKET_BYTE_2 ) )
				{
					usb_diag_handle_device(usb_dev);
				}
			}
		}

		if( status != 0 )
		{
			usb_diag_send_error_notif( usb_dev );
		}
	}
}

/*! \fn int usb_diag_register_usbcore( void )
    \brief Register this driver to usbcore and usbmon notifications for the automotive bus
    \retval Zero indicates success, negative number error
*/
int usb_diag_register_usbcore( void )
{
	int rc = -ENODEV;
	struct usb_bus *ubus = NULL;
	struct usbdiag_bus *diag_notify = NULL;
	g_submit_allowed = true;

	if( usb_diag_create_workqueues(&g_workqueue) >= 0 )
	{
		if (usb_mon_register(&g_usbmon) != 0)
		{
			usb_diag_destroy_device_list(&g_workqueue);
            usbdiag_trace(USBDIAG_E"unable to register with usbmon\n");
            printk(USBDIAG_E"unable to register with usbmon\n");
			rc = -ENODEV;
		}
		else
		{
            usbdiag_trace(USBDIAG_I"registered to usbmon successfully\n");
            printk(USBDIAG_I"registered to usbmon successfully\n");
			rc = 0;
			mutex_lock(&g_usbmon_lock);
			mutex_lock(&usb_bus_list_lock);

			list_for_each_entry (ubus, &usb_bus_list, bus_list)
			{
				diag_notify = kmalloc(sizeof(struct usbdiag_bus), GFP_KERNEL);
				if(NULL != diag_notify)
				{
					diag_notify->bus = ubus;
					list_add_tail(&diag_notify->bus_link, &g_usbmon_bus);
					usbdiag_trace(USBDIAG_I"adding automotive bus = %d\n",ubus->busnum);
					printk(USBDIAG_I"adding automotive bus = %d\n",ubus->busnum);
					usb_diag_bus_init(ubus);
				}
			}
			usb_register_notify(&g_notify_nb);
			mutex_unlock(&usb_bus_list_lock);
			mutex_unlock(&g_usbmon_lock);

			rc = usb_register(&g_usb_diag_driver);
			if( 0 == rc )
			{
				INIT_DELAYED_WORK(&g_error_check_work, usb_diag_device_error_callback);
				usbdiag_trace(USBDIAG_I"Queuing usb_diag_device_error_callback\n");
				queue_delayed_work(g_workqueue, &g_error_check_work, msecs_to_jiffies(DEVICE_ERROR_CHECK_INTERVAL)); /* start the error monitoring work item */

				INIT_DELAYED_WORK(&g_device_attach_timeout_work, usb_diag_device_attach_timeout_callback);
				usbdiag_trace(USBDIAG_I"Queuing usb_diag_device_attach_timeout_callback \n");
				queue_delayed_work(g_workqueue, &g_device_attach_timeout_work, msecs_to_jiffies(DEVICE_ATTACH_CHECK_INTERVAL)); /* start the attach timeout work item */

				usbdiag_trace(USBDIAG_I"ready for ATB\n");
				printk(USBDIAG_I"ready for ATB\n");

				if(usb_diag_getTargetType() == TARGET_UNKNOWN)
				{
                    usb_diag_setTargetType(TARGET_AIO);
					usbdiag_trace(USBDIAG_I"Init ATB PINs for AIO\n");
					usb_diag_initAIOPins();
				}
				else
				{
					usbdiag_trace(USBDIAG_I"Target type: %d\n", usb_diag_getTargetType());
				}
			}
			else
			{
				usbdiag_trace(USBDIAG_E"can't register to usbcore\n");
				printk(USBDIAG_E"can't register to usbcore\n");
				rc = -ENODEV;
				usb_mon_deregister();
				usb_unregister_notify(&g_notify_nb);
				usb_diag_destroy_device_list(&g_workqueue);
				mutex_lock(&g_usbmon_lock);
				usb_diag_destroy_bus_list();
				mutex_unlock(&g_usbmon_lock);
			}

		}
	}
	return rc;
}

void usb_diag_initAIOPins()
{
	/* init usb_en_atb_aio pin as Output LOW - for enable the port */
	gpio_request_one(usb_en_atb_aio_gpio, GPIOF_DIR_OUT | GPIOF_INIT_LOW | GPIOF_EXPORT, NULL);
	/* init atb fault pin */
	gpio_request_one(usb_fault_atb_aio_gpio, GPIOF_DIR_IN | GPIOF_EXPORT, NULL);
}

void usb_diag_setTargetType(ETargetType type)
{
	switch(type)
	{
	case TARGET_WX:
		usb_diag_set_vbus = &usb_diag_set_vbusWx;
		usb_diag_freeAIOPins();
		atomic_set(&targetType, TARGET_WX);
		usbdiag_trace(USBDIAG_I"Active target is WaveX\n");
		break;
	case TARGET_AIO:
		usb_diag_initAIOPins();
		usb_diag_set_vbus = &usb_diag_set_vbusAIO;
		atomic_set(&targetType, TARGET_AIO);
		usbdiag_trace(USBDIAG_I"Active target is AIO\n");
		usb_diag_set_vbus_trans(TRANS_INACTIVE);
		break;
	default:
		atomic_set(&targetType, TARGET_UNKNOWN);
		usbdiag_trace(USBDIAG_E"Set unknown target type\n");
	}
}
ETargetType usb_diag_getTargetType( void )
{
	return atomic_read(&targetType);
}

void usb_diag_freeAIOPins( void )
{
	if(usb_diag_getTargetType() == TARGET_AIO)
	{
		usbdiag_trace(USBDIAG_I"release AIO PINs\n");
		gpio_free(usb_en_atb_aio_gpio);
		gpio_free(usb_fault_atb_aio_gpio);
	}
}

/*! \fn void usb_diag_destroy_bus_list( void )
    \brief Destroy the buses list
    \retval None
 */
void usb_diag_destroy_bus_list( void )
{
	struct usbdiag_bus *diag_notify = NULL;
	struct usbdiag_bus *next = NULL;
	list_for_each_entry_safe (diag_notify, next, &g_usbmon_bus, bus_link)
	{
		list_del(&diag_notify->bus_link);
		usb_diag_bus_deinit(diag_notify->bus);
		kfree(diag_notify);
	}
}

/*! \fn static struct urb * usbdiag_alloc_read_buffer( struct usbdiag_device *diag_dev )
    \brief Allocates the read URB
    \param[in] diag_dev - The device for which the URB is allocated
    \retval Returns the address of allocated URB, in case of error returns NULL
*/
static struct urb * usbdiag_alloc_read_buffer( struct usbdiag_device *diag_dev )
{
	struct urb *read_urb = NULL;

	diag_dev->read_bf.instance = diag_dev;
	diag_dev->read_bf.base = usb_alloc_coherent(  diag_dev->device,
												  diag_dev->readsize,
												  GFP_KERNEL,
												  &diag_dev->read_bf.dma );
	if( diag_dev->read_bf.base != NULL )
	{
		read_urb = usb_alloc_urb(0, GFP_KERNEL);
		if( read_urb != NULL )
		{
			usb_fill_int_urb( read_urb,
							  diag_dev->device,
							  diag_dev->rx_endpoint,
							  diag_dev->read_bf.base,
							  diag_dev->readsize,
							  usbdiag_read_int_callback,
							  &diag_dev->read_bf,
							  diag_dev->bInterval );
			read_urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
			read_urb->transfer_dma = diag_dev->read_bf.dma;
			diag_dev->read_urb = read_urb;
		}
		else
		{
			usb_free_coherent( 	diag_dev->device,
								diag_dev->readsize,
								diag_dev->read_bf.base,
								diag_dev->read_bf.dma );
		}
	}
	return read_urb;
}

/*! \fn static void usbdiag_free_read_buffer( struct usbdiag_device *diag_dev )
    \brief Frees the read URB
    \param[in] diag_dev - The device for which the read URB must be freed
    \retval None
*/
static void usbdiag_free_read_buffer( struct usbdiag_device *diag_dev )
{
	if( diag_dev->read_bf.base != NULL )
	{
		usb_free_coherent( 	diag_dev->device,
							diag_dev->readsize,
							diag_dev->read_bf.base,
							diag_dev->read_bf.dma );
	}

	if( diag_dev->read_urb != NULL )
	{
		usb_free_urb( diag_dev->read_urb );
	}

}

/*! \fn static struct urb * usbdiag_alloc_write_buffer( struct usbdiag_device *diag_dev )
    \brief Allocates the write URB
    \param[in] diag_dev - The device for which the URB is allocated
    \retval Returns the address of allocated URB, in case of error returns NULL
*/
static struct urb * usbdiag_alloc_write_buffer( struct usbdiag_device *diag_dev )
{
	struct urb *write_urb = NULL;

	diag_dev->write_bf.instance = diag_dev;
	diag_dev->write_bf.base = usb_alloc_coherent( diag_dev->device,
												  diag_dev->writesize,
												  GFP_KERNEL,
												  &diag_dev->write_bf.dma );
	if( diag_dev->write_bf.base != NULL )
	{
		write_urb = usb_alloc_urb(0, GFP_KERNEL);
		if( write_urb != NULL )
		{
			usb_fill_bulk_urb( write_urb,
							   diag_dev->device,
							   diag_dev->tx_endpoint,
							   NULL,
							   diag_dev->writesize,
							   usbdiag_write_bulk_callback,
							   &diag_dev->write_bf );

			write_urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
			write_urb->transfer_dma = diag_dev->write_bf.dma;
			write_urb->transfer_buffer = diag_dev->write_bf.base;
			diag_dev->write_urb = write_urb;
		}
		else
		{
			usb_free_coherent( 	diag_dev->device,
								diag_dev->writesize,
								diag_dev->write_bf.base,
								diag_dev->write_bf.dma );
		}
	}
	return write_urb;
}

/*! \fn static struct usbdiag_device * usb_diag_lookup_device(struct usb_device *udev_to_look )
    \brief Returns the corresponding usbdiag_device struct for the usb_device passed as parameter(if found)
    \param[in] udev_to_look - The device that must be searched
    \retval Returns the address of the device if found, otherwise returns NULL
*/
static struct usbdiag_device * usb_diag_lookup_device(struct usb_device *udev_to_look )
{
	struct usbdiag_device *diag_dev = NULL;
	bool foundDevice = false;

	list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
	{
		if( ( diag_dev->idVendor == udev_to_look->descriptor.idVendor)
				&& ( diag_dev->idProduct == udev_to_look->descriptor.idProduct )
				&& ( diag_dev->portnum == udev_to_look->portnum ) )
		{
			foundDevice = true;
			break;
		}
	}

	if( false == foundDevice )
	{
		diag_dev = NULL;
	}
	return diag_dev;
}

/*! \fn static void usb_diag_device_urb_callback(struct work_struct *work)
    \brief Called when the urb timeout expires for the specified device
    	   The function checks will reset the device
    \param[in] work - The reference to the work object
    \retval None
*/
static void usb_diag_device_urb_callback(struct work_struct *work)
{
	struct usbdiag_device *diag_dev = container_of(work, struct usbdiag_device, device_urb_work.work);

	mutex_lock(&g_usbmon_lock);

	if( diag_dev != NULL )
	{
		if( diag_dev->device_probed == true )
		{
			usbdiag_trace(USBDIAG_W"COM_LOSS : Device not responding: vid = 0x%04x pid = 0x%04x port = %d, device_state = %d\n",
							  diag_dev->idVendor,
							  diag_dev->idProduct,
							  diag_dev->portnum,
							  diag_dev->device_state );

			// COM_LOSS Failure
			//Host_tr3: Transition from HIGH_SPEED_MODE_X to UNCONFIGURED_X (or)
			//Host_tr4: Transition from CONFIGURED_FULL_SPEED_X to UNCONFIGURED_X (or)
			//Host_tr7: Transition from FULL_SPEED_MODE_X to UNCONFIGURED_X (or)
			usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
						  DTC_STATE_PRESENT,
						  diag_dev->device->descriptor.idVendor,
						  diag_dev->device->descriptor.idProduct );
			usbdiag_trace(USBDIAG_W"VBUS OFF/ON - COM_LOSS The urb was not successful,reseting device...\n");
            usb_diag_set_vbus_trans(TRANS_ACTIVE);
			usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
			usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
            usb_diag_set_vbus_trans(TRANS_INACTIVE);
			diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
		}
		else
		{
			/* Device disappeared, nothing to do */
			usbdiag_trace(USBDIAG_I"Device has disappeared, do nothing...\n");
		}
	}
	mutex_unlock(&g_usbmon_lock);
}

/*! \fn static void usbdiag_read_int_callback(struct urb *urb)
    \brief This function is called by the OS when the interrupt urb has completed,
    		it checks the status of the urb and sets the corresponding flag
    \param[in] urb - The urb that was sent
    \retval None
*/
static void usbdiag_read_int_callback(struct urb *urb)
{
	struct usbdiag_bf *rbf = urb->context;
	struct usbdiag_device *diag_dev =(struct usbdiag_device *) rbf->instance;
	unsigned char device_info = 0U;
	unsigned char *buffer = NULL;
	int rc;
	bool received_status = false;

	if( diag_dev != NULL )
	{
		if( urb->status == 0 )
		{
			if( urb->actual_length >= INTERRUPT_BUFFER_SIZE )
			{
				buffer = (unsigned char*)urb->transfer_buffer;
				if( buffer != NULL )
				{
					device_info = buffer[USB_DEVICE_STS_OFFSET];
					if( ( device_info & CONNECTED_MASK ) == DEVICE_CONNECTED )
					{
						received_status = true;
						//usbdiag_trace(USBDIAG_I"ATB DEVICE_CONNECTED\n");
					}
					else
					{
						usbdiag_trace(USBDIAG_E"ATB DEVICE NOT CONNECTED = 0x%02X\n",device_info);
					}
				}
				else
				{
					usbdiag_trace(USBDIAG_E"URB buffer is NULL\n");
				}
			}
			else
			{
				usbdiag_trace(USBDIAG_E"URB length = %d\n",urb->actual_length);
			}
		}
		else
		{
			usbdiag_trace(USBDIAG_W"Interrupt URB status is negative, rc = %d\n",urb->status);
		}

		rc = usbdiag_submit_read_urb(diag_dev);
		if( rc != 0 )
		{
			/* cannot submit the urb so force the com loss callback to execute immediately */
			usbdiag_trace(USBDIAG_W"Cannot submit interrupt urb, scheduling timeout work immediately\n");
			usbdiag_submit_device_alive_work(diag_dev,1);
		}
		else if( true == received_status )
		{
			usbdiag_submit_device_alive_work(diag_dev,DEVICE_COM_LOSS_INTERVAL);
		}
	}
}

/*! \fn static void usbdiag_write_bulk_callback(struct urb *urb)
    \brief This function is called by the OS when the bulk urb has completed
    \param[in] urb - The urb that was sent
    \retval None
*/
static void usbdiag_write_bulk_callback(struct urb *urb)
{
	struct usbdiag_bf *wbf = urb->context;
	struct usbdiag_device *diag_dev =(struct usbdiag_device *) wbf->instance;

	atomic_set(&diag_dev->urb_was_sent, 0);
}

/*! \fn static int usb_diag_create_workqueues( struct workqueue_struct **workqueue )
    \brief Creates the necessary workqueues
    \param[out] workqueue - The workqueue in which to create
    \retval >=0 in case of success, negative in case of error
*/
static int usb_diag_create_workqueues( struct workqueue_struct **workqueue )
{
	int rc = 0;

	*workqueue = create_workqueue("usbdiag_queue");
	if(*workqueue == NULL )
	{
        usbdiag_trace(USBDIAG_E"Cannot create workqueue,exiting\n");
		rc = -ENOMEM;
	}
	return rc;
}

/*! \fn static void usb_diag_device_error_callback(struct work_struct *work)
    \brief Called periodically to calculate the error rate for each device that is monitored
    \param[in] work - The reference to the work object
    \retval None
*/
static void usb_diag_device_error_callback(struct work_struct *work)
{
	struct usbdiag_device *diag_dev = NULL;
	bool mustResetDevices = false;
	unsigned long delta_time = 0;
	unsigned long error_rate = 0;
	unsigned long flags;

	mutex_lock(&g_usbmon_lock);
	list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
	{
		if( ( USB_DEV_COMM_DISABLED != diag_dev->device_state ) && ( USB_DEV_NOT_ENUMERATED != diag_dev->device_state ) && ( diag_dev->device != NULL ) )
		{
			delta_time = jiffies_to_msecs( jiffies - diag_dev->jiffies_at_discovery_time );
			if( delta_time == 0U )
			{
				delta_time = 1U; /* so we don't have division by zero */
			}
			error_rate = ( diag_dev->usbErrorsCounter * 1000U )/ delta_time;
			if( ( error_rate >= USB_ERROR_RATE_WARNING_MIN ) && ( error_rate < USB_ERROR_RATE_WARNING_MAX ) && ( diag_dev->error_warning_occured == false ) )
			{
				/* send message to CONN */
				diag_dev->error_warning_occured = true;
                		usbdiag_trace(USBDIAG_W"Sending notification to CONN, error rate = %d\n",error_rate);
				usb_diag_send_warning_buffer( USB_DIAG_ID_ERROR_RATE,
						diag_dev->device->descriptor.idVendor,
						diag_dev->device->descriptor.idProduct,
						diag_dev->device->portnum);
			}
			else if( error_rate >= USB_ERROR_RATE_WARNING_MAX )
			{
				/* need to reconnect to the device */
                		usbdiag_trace(USBDIAG_W"Error rate bigger than 1000, reseting, error rate = %d\n",error_rate);
				mustResetDevices = true;
			}
			else if( ( diag_dev->error_warning_occured == true ) && ( error_rate < USB_ERROR_RATE_WARNING_MIN/2U ) ) /* so we don't have frequent bouncing between error ON and error OFF */
			{
                		usbdiag_trace(USBDIAG_I"error rate small, setting the warning flag to false = %d\n",error_rate);
				diag_dev->error_warning_occured = false;
			}
			diag_dev->usbErrorsCounter = 0U;
			diag_dev->jiffies_at_discovery_time = jiffies;
		}
	}

	if( true == mustResetDevices )
	{
		list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
		{
			if( ( USB_DEV_COMM_DISABLED != diag_dev->device_state ) && ( USB_DEV_NOT_ENUMERATED != diag_dev->device_state ) )
			{
				// USB Error Failure
				//Host_tr3: Transition from HIGH_SPEED_MODE_X to UNCONFIGURED_X (or)
				//Host_tr4: Transition from CONFIGURED_FULL_SPEED_X to UNCONFIGURED_X (or)
				//Host_tr7: Transition from FULL_SPEED_MODE_X to UNCONFIGURED_X (or)
				usbdiag_trace(USBDIAG_W"VBUS OFF/ON : Due to usbErrorsCounter > 1000 \n");
                usb_diag_set_vbus_trans(TRANS_ACTIVE);
				usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
				usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
                usb_diag_set_vbus_trans(TRANS_INACTIVE);
				diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
			}
		}
	}

	spin_lock_irqsave(&g_submit_lock, flags);
	if( true == usb_diag_is_submit_allowed() )
	{
		if( g_workqueue != NULL )
		{
			queue_delayed_work(g_workqueue, &g_error_check_work, msecs_to_jiffies(DEVICE_ERROR_CHECK_INTERVAL));
		}
	}
	spin_unlock_irqrestore(&g_submit_lock, flags);

	mutex_unlock(&g_usbmon_lock);
}

/*! \fn static void usb_diag_device_enum_callback(struct work_struct *work)
    \brief Called when the enumeration timeout expires for the specified device
    	   The function checks the state of the device,and if the device is not configured resets it
    \param[in] work - The reference to the work object
    \retval None
*/
static void usb_diag_device_attach_timeout_callback(struct work_struct *work)
{
	usbdiag_trace(USBDIAG_I"ATTACH_TIMEOUT : Sending DTC : LINK DISABLE \n");

	usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
							  DTC_STATE_PRESENT,
							  0,
							  0);

	usb_diag_send_warning_buffer( USB_DIAG_ID_LINK_DISABLED,
								0,
								0,
								0);
}

/*! \fn static void usb_diag_device_enum_callback(struct work_struct *work)
    \brief Called when the enumeration timeout expires for the specified device
    	   The function checks the state of the device,and if the device is not configured resets it
    \param[in] work - The reference to the work object
    \retval None
*/
static void usb_diag_device_enum_callback(struct work_struct *work)
{
	struct usbdiag_device *diag_dev = container_of(work, struct usbdiag_device, device_enum_work.work);
	bool	goodEnumeration = false;
    	USBDIAG_CAN_STATE_E can_state = CAN_STATE_UNINITIALIZED;

	mutex_lock(&g_usbmon_lock);
	if( diag_dev != NULL )
	{
		if( diag_dev->device != NULL )
		{
			if( diag_dev->device_state == USB_DEV_ENUMERATION_STARTED )
			{
				goodEnumeration = usb_diag_is_device_configured(diag_dev->device);
				if( false == goodEnumeration )
				{
					/* Timeout has passed and the device is still not configured, need to retry */
					// ENUM_TIMEOUT Failure
					// Host_tr4 : Transition from HS_ENUM_ATTEMPT_X to UNCONFIGURED_X (or)
					// Host_tr8 : Retry on FS_ENUM_ATTEMPT_X

					usb_put_dev(diag_dev->device);
					atomic_dec(&diag_dev->usb_device_count);

					if ( (diag_dev->enumerationCount == MAX_ENUMERATION_HS_ATTEMPTS) && (USB_DIAG_HIGH_SPEED == diag_dev->device_speed) )
					{
						/* All continueous 3 enumeration are failed, so, only in case of HS ATB,
						force full speed enumeration setting and trigger VBUS reset */
					//Host_tr5 : Transition from HS_ENUM_ATTEMPT_X to FS_ENUM_ATTEMPT_X, due to all first 3 enumeration failed
						// Only for HS ATB device, force FS enum from next enumeration
						/* Set "USB link disabled" DTC after 3 HS attempts (MRNEVSgp#42813) */
						usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
	                        					  DTC_STATE_PRESENT,
												  diag_dev->device->descriptor.idVendor,
												  diag_dev->device->descriptor.idProduct );

						usbdiag_trace(USBDIAG_I"Force HS ATB enumeration in FS, diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);
						usb_diag_force_full_speed_connect(true);
					}

					usbdiag_trace(USBDIAG_W"VBUS OFF/ON - ENUM NOT success after 2Sec ENUM Timeout \n");
                    usb_diag_set_vbus_trans(TRANS_ACTIVE);
					usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
					usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
                    usb_diag_set_vbus_trans(TRANS_INACTIVE);
					diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
				}
				else //Either HS or FS enumeration is successful
				{
					int rc = 0;

					usbdiag_trace(USBDIAG_I"ENUM success diag_dev->device_state == USB_DEV_CONFIGURED \n");
					diag_dev->device_state = USB_DEV_CONFIGURED;

					if( USB_SPEED_HIGH == diag_dev->device->speed ) //Connected Speed is HS
					{
						usbdiag_trace(USBDIAG_I"ATB currently connected in HIGH_SPEED, diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);

						if ( diag_dev->enumerationCount <= MAX_ENUMERATION_HS_ATTEMPTS )
						{
							// Host_tr2 : Transition from UNCONFIGURED_X to HIGH_SPEED_MODE_X

							//Reset the enumerationCount to 0 after every successful HS enumeration
							diag_dev->enumerationCount = 0;
							usbdiag_trace(USBDIAG_I"ATB in HIGH_SPEED_MODE_X, SET diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);

							usb_diag_send_dtc_buffer( USB_DIAG_ID_FULL_SPEED,
								  DTC_STATE_ABSENT,
								  diag_dev->device->descriptor.idVendor,
								  diag_dev->device->descriptor.idProduct );

							usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
								  DTC_STATE_ABSENT,
								  diag_dev->device->descriptor.idVendor,
								  diag_dev->device->descriptor.idProduct );
						}
						else if ( diag_dev->enumerationCount > MAX_ENUMERATION_HS_ATTEMPTS )
						{
							/* There is possibility of quick contineous VBUS reset before enumeration callback workqueue scheduled
							     So, in case of HS ATB, enumerationCount goes > MAX_ENUMERATION_HS_ATTEMPTS and still it will connect in HS
							     So, in this case, enumerationCount will NOT be reset to 0, instead force full speed enumeration setting,
							     so that next enumeration will be in FS  */
							usbdiag_trace(USBDIAG_W"ATB wrongly in HIGH_SPEED_MODE_X even after diag_dev->enumerationCount > 3  \n");

							//Host_tr5 : Transition from HS_ENUM_ATTEMPT_X to FS_ENUM_ATTEMPT_X
							// Only for HS ATB device, force FS enum from next enumeration
							if ( diag_dev->device_speed == USB_DIAG_HIGH_SPEED )
							{
								usbdiag_trace(USBDIAG_I"Force ATB enumeration only in FS, diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);
								usb_diag_force_full_speed_connect(true);
							}
						}
					}
					else if( USB_SPEED_FULL == diag_dev->device->speed ) //Connected Speed is FS
					{
						usbdiag_trace(USBDIAG_I"ATB currently connected in FULL_SPEED, diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);
						if ( (diag_dev->enumerationCount == MAX_ENUMERATION_HS_ATTEMPTS) && (diag_dev->device_speed == USB_DIAG_HIGH_SPEED) )
						{
							/* There is possibility of HS ATB connect in FS always due to some reason. So in this case,
							     make sure, force full speed settings done after enumerationCount = 3.
							     so that subsequent enumeration (from enumerationCount - 4 to 6) are ensured to happen in FS */

							//Host_tr5 : Transition from HS_ENUM_ATTEMPT_X to FS_ENUM_ATTEMPT_X
							// Only for HS ATB device, force FS enum from next enumeration
							usbdiag_trace(USBDIAG_I"Force ATB enumeration only in FS, diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);
							usb_diag_force_full_speed_connect(true);
						}

						// In case enumerationCount exceeds allowed limit of enumerations usb_diag_device_discovery_callback will shutdown the VBUS
						if ( ((USB_DIAG_FULL_SPEED == diag_dev->device_speed) && (diag_dev->enumerationCount <= MAX_ENUMERATION_FS_ATTEMPTS)) ||
						 	 ((USB_DIAG_HIGH_SPEED == diag_dev->device_speed) && (diag_dev->enumerationCount <= (MAX_ENUMERATION_FS_ATTEMPTS + MAX_ENUMERATION_HS_ATTEMPTS))) )
						{
							//Host_tr6 : FULL_SPEED_MODE_X
							// Host_tr14 : Transition from UNCONFIGURED_X to CONFIGURED_FULL_SPEED_X
							// The requirement imply that even if a HS device connected in FS mode (CONFIGURED_FULL_SPEED_X) it
							// will still need to retry and connect in HS mode. As we already are in FS mode there is no reason to force
							// 3 aditional VBUS resets as device is already succesfully enumerated and configured.
							diag_dev->enumerationCount = 0;

							usbdiag_trace(USBDIAG_I"[DTC for LnkDisClr] ATB in FULL_SPEED_MODE_X, SET diag_dev->enumerationCount = %d\n", diag_dev->enumerationCount);

							// Don't send "Reduce to Full Speed" DTC in case of FS ATB
							// Send only "Reduce to Full Speed" DTC in case of HS ATB
							if ( diag_dev->device_speed == USB_DIAG_HIGH_SPEED )
							{
								usb_diag_send_dtc_buffer( USB_DIAG_ID_FULL_SPEED,
											DTC_STATE_PRESENT,
											diag_dev->device->descriptor.idVendor,
											diag_dev->device->descriptor.idProduct );

								usb_diag_send_warning_buffer( USB_DIAG_ID_FULL_SPEED,
											diag_dev->device->descriptor.idVendor,
											diag_dev->device->descriptor.idProduct,
											diag_dev->device->portnum );

							}
							// Clear "LINK_DISABLED" DTC as device is successfully enumerated
							usb_diag_send_dtc_buffer( USB_DIAG_ID_LINK_DISABLED,
										DTC_STATE_ABSENT,
										diag_dev->device->descriptor.idVendor,
										diag_dev->device->descriptor.idProduct );
						}
					}

					usb_put_dev(diag_dev->device);
					atomic_dec(&diag_dev->usb_device_count);

					// Start monitoring COM_LOSS in case of good enumeration either in HS or FS
					// Host_tr14 : CONFIGFURED_FULL_SPEED_X
					// Host_tr2   : HIGH_SPEED_MODE_X
					// Host_tr6 : FULL_SPEED_MODE_X
					rc = usbdiag_submit_read_urb(diag_dev);
					if( rc != 0 )
					{
						usbdiag_trace(USBDIAG_I"Can't submit urb, scheduled com loss callback immediately\n");
						usbdiag_submit_device_alive_work(diag_dev,1);
					}
					else
					{
						usbdiag_submit_device_alive_work(diag_dev,DEVICE_COM_LOSS_INTERVAL);
					}
				}
			}
		}
		else if( diag_dev->device_probed == true )
		{
			/* Device disappeared without disconnecting, this is unexpected so restart the vbus */
			usbdiag_trace(USBDIAG_E"VBUS OFF/ON - Device has disappeared, reset vbus\n");
            usb_diag_set_vbus_trans(TRANS_ACTIVE);
			usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
			usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
            usb_diag_set_vbus_trans(TRANS_INACTIVE);
			diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
		}
		else
		{
			/* Device disappeared by itself, do nothing */
			usbdiag_trace(USBDIAG_W"Device has disappeared by itself, do nothing...\n");
		}
	}

	mutex_unlock(&g_usbmon_lock);

	if (goodEnumeration)
    	{
       	 	can_state = (USBDIAG_CAN_STATE_E)atomic_read(&g_received_can_state);
        	if ((CAN_STATE_ON == can_state) ||
            	     (CAN_STATE_OFF == can_state))
        	{
            		queue_delayed_work(g_workqueue, &g_device_control_work, msecs_to_jiffies(0));
        	}
        	else
        	{
        		usbdiag_trace(USBDIAG_I"CAN state invalid = %d\n",can_state);
        	}
    	}
}

/*! \fn static int usbdiag_init_urbs( struct usbdiag_device *diag_dev )
    \brief Initializes the read and write URBs
    \param[in] diag_dev - The device in which to initialize the URBs
    \retval >=0 In case of success, <0 in case of error
*/
static int usbdiag_init_urbs( struct usbdiag_device *diag_dev )
{
	int rc = -ENOMEM;

	diag_dev->read_urb = usbdiag_alloc_read_buffer( diag_dev );
	if( diag_dev->read_urb != NULL )
	{
		diag_dev->write_urb = usbdiag_alloc_write_buffer( diag_dev );
		if( NULL == diag_dev->write_urb )
		{
			usbdiag_free_read_buffer(diag_dev);
		}
		else
		{
			rc = 0;
		}
	}
	return rc;
}

/*! \fn static void usbdiag_submit_device_alive_work( struct usbdiag_device *diag_dev, unsigned int delay )
    \brief Submits the read URB to start monitoring the communication
    \param[in] diag_dev - The device which holds the read URB
    \param[in] delay - Delay in milliseconds for queue_delayed_work
    \retval None
*/
static void usbdiag_submit_device_alive_work( struct usbdiag_device *diag_dev, unsigned int delay )
{
	unsigned long flags;

	if( diag_dev != NULL )
	{
		spin_lock_irqsave(&g_submit_lock, flags);
		if( true == usb_diag_is_submit_allowed() )
		{
			if( g_workqueue != NULL )
			{
				cancel_delayed_work(&(diag_dev->device_urb_work));
				queue_delayed_work(g_workqueue, &(diag_dev->device_urb_work), msecs_to_jiffies(delay));
			}
		}
		else
		{
			usbdiag_trace(USBDIAG_W"Cannot queue delayed work, submition disabled\n");
		}
		spin_unlock_irqrestore(&g_submit_lock, flags);
	}
}

/*! \fn static int usbdiag_submit_read_urb( struct usbdiag_device *diag_dev )
    \brief Submits the read URB to monitor the communication
    \param[in] diag_dev - The device which holds the read URB
    \param[in] submit_work - Should submit the device alive timeout work
    \retval == 0 In case of success, <0 in case of error
*/
static int usbdiag_submit_read_urb( struct usbdiag_device *diag_dev )
{
	int rc = -ENODEV;

	if( true == diag_dev->device_probed )
	{
		rc = usb_submit_urb(diag_dev->read_urb, GFP_KERNEL);
		if (rc < 0)
		{
			if( rc == -EPERM )
			{
				/* This means that the device is being removed, so do not trigger a device reset */
				rc = 0;
				usbdiag_trace(USBDIAG_W"usb_submit_urb returned -EPERM, device is disconnecting will not trigger a vbus reset\n");
			}
			else
			{
				usbdiag_trace(USBDIAG_W"Cannot submit read urb, rc = %d!\n",rc);
			}
		}
		else
		{
			rc = 0;
		}
	}
	else
	{
        usbdiag_trace(USBDIAG_W"can't start monitoring because the device is not probed\n");
	}
	return rc;
}

/*! \fn static void usb_diag_destroy_device_list( struct workqueue_struct **workqueue )
    \brief Destroys all the devices that are monitored
    \param[in/out] workqueue - The workqueue on which the work items are scheduled
    \retval None
*/
static void usb_diag_destroy_device_list( struct workqueue_struct **workqueue )
{
	struct usbdiag_device *diag_dev = NULL;
	struct usbdiag_device *next = NULL;
	unsigned long flags;

	spin_lock_irqsave(&g_submit_lock, flags);
	g_submit_allowed = false;
	spin_unlock_irqrestore(&g_submit_lock, flags);

	flush_workqueue(*workqueue);
	cancel_delayed_work_sync( &g_error_check_work );
	cancel_delayed_work( &g_device_attach_timeout_work );

	mutex_lock(&g_usbmon_lock);
    usbdiag_trace(USBDIAG_I"Removing devices in list");
    list_for_each_entry_safe(diag_dev, next, &g_usbmon_devices, device_link)
	{
		list_del(&diag_dev->device_link);
		mutex_unlock(&g_usbmon_lock);
		usb_diag_device_remove(diag_dev);
		mutex_lock(&g_usbmon_lock);
	}
	mutex_unlock(&g_usbmon_lock);

	destroy_workqueue(*workqueue);
	*workqueue = NULL;

}

/*! \fn void usb_diag_deregister_usbcore(void)
    \brief De-register this driver from usbcore and usbmon notifications for the automotive bus
    \retval None
 */
void usb_diag_deregister_usbcore(void)
{
	usb_deregister(&g_usb_diag_driver);
	usb_mon_deregister(); /* this must be done before destroying the diag_dev in order to prevent new work items being scheduled on the workqueue */
	usb_unregister_notify(&g_notify_nb);

	mutex_lock(&g_usbmon_lock);
	usb_diag_destroy_bus_list();
	mutex_unlock(&g_usbmon_lock);

	usb_diag_destroy_device_list(&g_workqueue);
    usbdiag_trace(USBDIAG_I"monitoring deinited\n");
}

/*! \fn static int usb_diag_probe(struct usb_interface *intf, const struct usb_device_id *id)
    \brief Called by the OS when the device that we registered for is being enumerated
    \param[in] intf - The interface we registered for
    \param[in] id - The device id
    \retval 0 in case we will accept this device, < 0 otherwise
*/
static int usb_diag_probe(struct usb_interface *intf, const struct usb_device_id *id)
{
	struct usb_device *usb_dev = interface_to_usbdev(intf);
	struct usb_host_interface *iface_desc = NULL;
	struct usb_endpoint_descriptor *endpoint = NULL;
	struct usb_endpoint_descriptor *bulk_endp = NULL;
	struct usb_endpoint_descriptor *int_endp = NULL;
	struct usbdiag_device *diag_dev = NULL;
	int i = 0;
	int rc = -ENODEV;

	if( usb_dev != NULL && usb_dev->bus != NULL )
	{
		if (usb_diag_is_my_device (usb_dev) == true)
	     	{
			usbdiag_trace( USBDIAG_I"connected vid = 0x%x, pid = 0x%x, port = %d\n", usb_dev->descriptor.idVendor, usb_dev->descriptor.idProduct, usb_dev->portnum );
			if( usb_diag_is_monitoring_on() == false )
			{
				usbdiag_trace( USBDIAG_I" monitoring disabled, exiting\n" );
				return rc;
			}

			iface_desc = intf->cur_altsetting;
			for (i = 0; i < iface_desc->desc.bNumEndpoints; ++i)
			{
				endpoint = &iface_desc->endpoint[i].desc;
				if( ( endpoint->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK) == USB_ENDPOINT_XFER_BULK )
				{
					if( !( endpoint->bEndpointAddress & USB_DIR_IN ) )
					{
						bulk_endp = endpoint;
						usbdiag_trace(USBDIAG_I"found OUT bulk endpoint\n");
						usbdiag_trace(USBDIAG_I"address = %d, max packet size = %d\n",endpoint->bEndpointAddress,endpoint->wMaxPacketSize);
					}
				}
				else if( ( endpoint->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK) == USB_ENDPOINT_XFER_INT )
				{
					if( endpoint->bEndpointAddress & USB_DIR_IN )
					{
						int_endp = endpoint;
						usbdiag_trace(USBDIAG_I"found IN interrupt endpoint\n");
						usbdiag_trace(USBDIAG_I"address = %d, max packet size = %d\n",endpoint->bEndpointAddress,endpoint->wMaxPacketSize);
					}
				}
			}

			if( ( bulk_endp != NULL ) && ( int_endp != NULL ) )
			{
				if( g_workqueue != NULL )
				{
					flush_workqueue(g_workqueue); /* we must be sure that the discovery work has executed, before we try to finish the probe operation */
					/* the flush_workqueue ensures that all the work items that were scheduled before this point in time,
				 	* have finished, since the usbmon notification of URB comes before the probe function, we are sure that
				 	* the discovery work has finished
				 	*/
					usbdiag_trace(USBDIAG_I"done flushing workqueue\n");
				}
				else
				{
					usbdiag_trace(USBDIAG_W"g_workqueue is NULL return with error\n");
					return rc;
				}

				mutex_lock(&g_usbmon_lock);
				if( ( diag_dev = usb_diag_lookup_device( usb_dev ) ) == NULL )
				{
					usbdiag_trace(USBDIAG_E"Can't find device, can't continue probe operation\n");
					mutex_unlock(&g_usbmon_lock);
					return rc;
				}

				if( (diag_dev->device_state != USB_DEV_COMM_DISABLED) && (diag_dev->device_state != USB_DEV_NOT_ENUMERATED))
				{
					diag_dev->readsize = le16_to_cpu(int_endp->wMaxPacketSize);
					diag_dev->rx_endpoint = usb_rcvintpipe(usb_dev, int_endp->bEndpointAddress);
					diag_dev->bInterval = int_endp->bInterval;
					diag_dev->diag_interface = intf;
					diag_dev->writesize = le16_to_cpu(bulk_endp->wMaxPacketSize);
					diag_dev->tx_endpoint = usb_sndbulkpipe(usb_dev, bulk_endp->bEndpointAddress);
					diag_dev->device = usb_dev;

					if( usbdiag_init_urbs( diag_dev ) >= 0 )
					{
						usb_set_intfdata(intf, diag_dev);
						diag_dev->device_probed = true;
						rc = 0;
					}
					else
					{
						usbdiag_trace(USBDIAG_E"can't init urbs\n");
					}
				}
				else
				{
					usbdiag_trace(USBDIAG_W"not probing device because communication is closed or the device is not enumerated = %d\n",diag_dev->device_state);
					mutex_unlock(&g_usbmon_lock);
					return rc;
				}

				mutex_unlock(&g_usbmon_lock);
				if( 0 == rc )
				{
					usbdiag_trace(USBDIAG_I"ATB Device probed successfully, diag_dev->device_probed = true\n");
				}
			}
			else
			{
				usbdiag_trace(USBDIAG_E"couldn't find endpoint descriptors\n");
			}
		}
		else if(usb_dev->descriptor.idVendor == 0x0424 && usb_dev->descriptor.idProduct == 0x2530)
		{
			usbdiag_trace(USBDIAG_I"USB_HUB detected\n");
			usb_diag_setTargetType(TARGET_WX);
			g_hub_dev = interface_to_usbdev(intf);
			if(usb_diag_config_hub_register(g_hub_dev) == true)
			{
				usbdiag_trace(USBDIAG_I"USB_HUB probed successfully\n");
				rc = 0;
			}
			else
			{
				usbdiag_trace(USBDIAG_I"usb_hub initialize is failed\n");
			}
		}
		else
		{
			/* No action required by USBDiag driver for this probe callback */
		}
	}
	return rc;
}

/*! \fn static void usb_diag_kill_urbs( struct usbdiag_device *diag_dev )
    \brief Kills all the associated urbs and frees the buffers from the specific device
    \param[in] diag_dev - The device for which the urbs must killed and freed
    \retval None
*/
static void usb_diag_kill_urbs( struct usbdiag_device *diag_dev )
{
	struct usb_device *usb_dev = NULL;

	if( diag_dev != NULL )
	{
		usbdiag_trace(USBDIAG_I"killing diag_dev\n");
		if( diag_dev->diag_interface != NULL )
		{
			usb_dev = interface_to_usbdev(diag_dev->diag_interface);
			usb_set_intfdata(diag_dev->diag_interface, NULL);
		}

		if( diag_dev->read_urb != NULL )
		{
			usb_kill_urb(diag_dev->read_urb);
			diag_dev->read_urb = NULL;
		}

		if( diag_dev->write_urb != NULL )
		{
			usb_kill_urb(diag_dev->write_urb);
			diag_dev->write_urb = NULL;
		}

		if( usb_dev != NULL )
		{
			usbdiag_trace(USBDIAG_I"killing usb_dev\n");

			if( diag_dev->write_bf.base != NULL )
			{
				usbdiag_trace(USBDIAG_I"freeing write_bf.base\n");
				usb_free_coherent( usb_dev, diag_dev->writesize, diag_dev->write_bf.base, diag_dev->write_bf.dma);
				memset(&(diag_dev->write_bf), 0, sizeof(diag_dev->write_bf));
			}

			if( diag_dev->read_bf.base != NULL )
			{
				usbdiag_trace(USBDIAG_I"freeing read_bf.base\n");
				usb_free_coherent( usb_dev, diag_dev->readsize, diag_dev->read_bf.base, diag_dev->read_bf.dma);
				memset(&(diag_dev->read_bf), 0, sizeof(diag_dev->read_bf));
			}
		}
	}
}

/*! \fn static int usb_diag_probe(struct usb_interface *intf, const struct usb_device_id *id)
    \brief Called by the OS when the device that we registered for has disappeared
    \param[in] intf - The interface we registered for
    \retval None
*/
static void usb_diag_disconnect(struct usb_interface *intf)
{
	struct usb_device *usb_dev = interface_to_usbdev(intf);
	struct usbdiag_device *diag_dev = usb_get_intfdata(intf);

	mutex_lock(&g_usbmon_lock);
	if( ( diag_dev != NULL ) && ( usb_dev != NULL ) )
	{
		usb_diag_kill_urbs(diag_dev);
		diag_dev->device_probed = false;
		diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
		usb_diag_device_dereference(diag_dev);
		usbdiag_trace(USBDIAG_I"diag_dev->device_probed = false, diag_dev->device_state = USB_DEV_NOT_ENUMERATED\n");
        usbdiag_trace(USBDIAG_I"disconnected vid = 0x%x, pid = 0x%x, port = %d\n",usb_dev->descriptor.idVendor, usb_dev->descriptor.idProduct, usb_dev->portnum);
	}
	else
	{
        usbdiag_trace(USBDIAG_I"disconnected usb interface but device is null dd=%p ud=%p\n", diag_dev, usb_dev);
	}
    mutex_unlock(&g_usbmon_lock);
}

/*! \fn int usb_diag_parse_command( unsigned char *buf, size_t len )
    \brief Parses the buffer coming from user mode and takes appropriate action
    \param[in] buf - The buffer that holds the command
    \param[in] len - The length of the command
    \retval Zero indicates success, negative number error
*/
int usb_diag_parse_command( unsigned char *buf, size_t len )
{
	struct usbdiag_device *diag_dev = NULL;
	int ret = -1;

	if( len >= MINIMUM_MESSAGE_SIZE )
	{
        	usbdiag_trace(USBDIAG_I"Received command message with len = %d\n", len);
		if( buf[0] == USB_DIAG_TYPE_COMMAND )
		{
            		usbdiag_trace(USBDIAG_I"Received ATB COMMAND\n");
			if( buf[1] == USB_DIAG_ID_DEV_STATE )
			{
                		usbdiag_trace(USBDIAG_I"Received CAN STATE from user space = %d\n",buf[2]);
                		if (USB_DEV_ON == buf[2])
                		{
                			atomic_set(&g_received_can_state,CAN_STATE_ON);
                			ret = 0;
                    		queue_delayed_work(g_workqueue, &g_device_control_work, msecs_to_jiffies(0));
                		}
                		else
                		{
                    			if (USB_DEV_OFF == buf[2])
                    			{
                    				atomic_set(&g_received_can_state,CAN_STATE_OFF);
                    				ret = 0;
                    				queue_delayed_work(g_workqueue, &g_device_control_work, msecs_to_jiffies(0));
                    			}
                    			else
                    			{
                        			usbdiag_trace(USBDIAG_W"Received CAN STATE inval %d\n", buf[2]);
                    			}
                		}
                		mb();
			}
			else if( USB_DIAG_ID_ENGINE_CRANK == buf[1] )
			{
				usbdiag_trace(USBDIAG_I"Received ENGINE CRANK state from user space = %d\n",buf[2]);
				if( ENGINE_CRANK_OFF == buf[2] || ENGINE_CRANK_ON == buf[2] )
				{
					atomic_set(&g_engine_crank_state,buf[2]);
					ret = 0;
				}
				else
				{
					usbdiag_trace(USBDIAG_E"Received invalid ENGINE CRANK state from user space = %d\n",buf[2]);
				}
			}
			else if (USB_DIAG_ID_OVERCURRET_DETECTED == buf[1])
			{
                EDiagVbusTrans currState = usb_diag_get_vbus_trans();
				usbdiag_trace(USBDIAG_I"Received Overcurrent Detection action from user space = %d\n",buf[2]);

				mutex_lock(&g_usbmon_lock);
				list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
				{
					usbdiag_trace(USBDIAG_I"Overcurrent Detected after ATB connected atleast 1 time.\n");
					if(OVERCURRENT_ACTION_VBUS_OFF == buf[2])
					{
    					if (TRANS_INACTIVE == currState)
    					{
    						diag_dev->overcurrent_detected = true;
    						usbdiag_trace(USBDIAG_I"Vbus OFF for Overcurrent Detection\n");
    						usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
    						ret = 0;
    					}
                        else if ((TRANS_ACTIVE == currState) || (TRANS_VBUS_OFF_ENUM_FAIL == currState))
                        {
    						usbdiag_trace(USBDIAG_I"Request for VBUS_OFF. CurrState: %d \n", currState);
                            ret = USB_DIAG_OPN_ACTIVE;
                        }
                        else
                        {
    						usbdiag_trace(USBDIAG_I"UnknownStatus of VBUS\n");
                            ret = -1;
                        }
					}
					else if(OVERCURRENT_ACTION_VBUS_ON == buf[2])
					{

                        if (TRANS_INACTIVE == currState)
                        {
    						diag_dev->overcurrent_detected = false;
    						usbdiag_trace(USBDIAG_I"Vbus ON for Overcurrent Detection\n");
    						usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
    						diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
    						ret = 0;
                        }
                        else if ((TRANS_ACTIVE == currState) || (TRANS_VBUS_OFF_ENUM_FAIL == currState))
                        {
    						usbdiag_trace(USBDIAG_I"Request for VBUS_ON. CurrState: %d \n", currState);
                            ret = USB_DIAG_OPN_ACTIVE;
                        }
                        else
                        {
    						usbdiag_trace(USBDIAG_I"UnknownStatus of VBUS: ON request \n");
                            ret = -1;
                        }
					}
					else
					{
						usbdiag_trace(USBDIAG_W"Invalid action for Overcurrent Detection \n");
						ret = -1;
					}

					//usbdiag_trace(USBDIAG_I"diag_device->device_probled = %d \n",diag_dev->device_probed);

					/* set flag to true to avoid, "Overcurrent Detected before ATB never connected." */
					g_is_overcurrent_processing = true;
				}
				mutex_unlock(&g_usbmon_lock);

				if(g_is_overcurrent_processing == false)
				{
					usbdiag_trace(USBDIAG_I"Overcurrent Detected before ATB never connected. \n");
					if(OVERCURRENT_ACTION_VBUS_OFF == buf[2])
					{
       				    if (TRANS_INACTIVE == currState)
        				{
    						usbdiag_trace(USBDIAG_I"Vbus OFF for Overcurrent Detection(No DevAtt)\n");
    						usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, false);
    						ret = 0;
        				}
                        else if ((TRANS_ACTIVE == currState) || (TRANS_VBUS_OFF_ENUM_FAIL == currState))
                        {
    						usbdiag_trace(USBDIAG_I"Request for VBUS_OFF(No DevAtt). CurrState: %d \n", currState);
                            ret = USB_DIAG_OPN_ACTIVE;
                        }
                        else
                        {
    						usbdiag_trace(USBDIAG_I"Invalid state of VBUS(No DevAtt): Request for VBUS_OFF(No DevAtt)\n");
                            ret = -1;
                        }
					}
					else if(OVERCURRENT_ACTION_VBUS_ON == buf[2])
					{
                        if (TRANS_INACTIVE == currState)
                        {
                        	usbdiag_trace(USBDIAG_I"Vbus ON for Overcurrent Detection. (No DevAtt) \n");
                        	usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, false);
                        	ret = 0;
                        }
                        else if ((TRANS_ACTIVE == currState) || (TRANS_VBUS_OFF_ENUM_FAIL == currState))
                        {
                            usbdiag_trace(USBDIAG_I"Request for VBUS_ON(No DevAtt). CurrState: %d \n", currState);
                            ret = USB_DIAG_OPN_ACTIVE;       /* Unique code to return when action is already done */
                        }
                        else
                        {
                        	usbdiag_trace(USBDIAG_I"Invalid state of VBUS(No DevAtt): Request for VBUS_ON(No DevAtt)\n");
                            ret = -1;
                        }
					}
					else
					{
						usbdiag_trace(USBDIAG_W"Invalid action for Overcurrent Detection \n");
						ret = -1;
					}
				}

				/* Reset the flag to default value */
				g_is_overcurrent_processing = false;
			}
			else if (USB_DIAG_TEST_VBUS_OFF_ON == buf[1])
			{
				mutex_lock(&g_usbmon_lock);
				list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
				{
					if(USB_DIAG_TEST_VBUS_ACTION_ON == buf[2])
					{
						usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
						diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
					}
					else if(USB_DIAG_TEST_VBUS_ACTION_OFF == buf[2])
					{
						usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
					}
					else if(USB_DIAG_TEST_VBUS_ACTION_OFFON == buf[2])
					{
						usb_diag_set_vbus(USB_DIAG_VBUS_OFF,diag_dev,g_hub_dev, true);
						usb_diag_set_vbus(USB_DIAG_VBUS_ON,diag_dev,g_hub_dev, true);
						diag_dev->device_state = USB_DEV_NOT_ENUMERATED;
					}
				}
				mutex_unlock(&g_usbmon_lock);
			}
#ifdef USB_DIAG_TESTING
			else if (USB_DIAG_TEST_FORCE_FULL_SPEED == buf[1])
			{
				if(USB_DIAG_TEST_FORCE_FULL_SPEED == buf[2])
				{
					usb_diag_force_full_speed_connect(true);
				}
				else if(USB_DIAG_TEST_FORCE_HIGH_SPEED == buf[2])
				{
					usb_diag_force_full_speed_connect(false);
				}
			}
			else if (USB_DIAG_TEST_SET_ENUM_COUNT == buf[1])
			{
				mutex_lock(&g_usbmon_lock);
				list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
				{
					int TempEnumCount = (int) buf[2];
					if( (TempEnumCount >= 0) && (TempEnumCount <= 7))
					{
						diag_dev->enumerationCount = TempEnumCount;
						usbdiag_trace(USBDIAG_I"New enumerationCount = %d \n", diag_dev->enumerationCount);
					}
					else
					{
						usbdiag_trace(USBDIAG_W"Invalid enumerationCount\n");
					}
				}
				mutex_unlock(&g_usbmon_lock);
			}
#endif //USB_DIAG_TESTING
			else
			{
                		usbdiag_trace(USBDIAG_W"Received unknown sub command with value = %d\n", buf[1]);
			}
		}
		else
		{
			usbdiag_trace(USBDIAG_W"Received unknown command with value = %d\n", buf[0]);
		}
	}
	else
	{
        usbdiag_trace(USBDIAG_W"Command message is too short = %d\n", len);
	}
	return ret;
}

/*! \fn static int usb_diag_send_can_state( USBDIAG_CAN_STATE_E can_state )
    \brief Iterates over all the devices and sends the DEVICE_CTRL command
    \param[in] can_state - Either CAN_STATE_OFF, or CAN_STATE_ON
    \retval Zero indicates success, negative number error
*/
static int usb_diag_send_can_state( USBDIAG_CAN_STATE_E can_state )
{
	struct usbdiag_device *diag_dev = NULL;
	int rc = 0;

	if( ( can_state != CAN_STATE_OFF ) && ( can_state != CAN_STATE_ON ) )
	{
		usbdiag_trace(USBDIAG_W"Received can state is invalid = %d\n", can_state);
		rc = -EINVAL;
	}
	else
	{
		char foundDevice = 0;
		usbdiag_trace(USBDIAG_I"Received can state = %d\n", can_state);
		mutex_lock(&g_usbmon_lock);
		list_for_each_entry (diag_dev, &g_usbmon_devices, device_link)
		{
			foundDevice = 1;
            		if( USB_DEV_CONFIGURED == diag_dev->device_state )
			{
				if( atomic_read(&diag_dev->urb_was_sent) == 0 )
				{
					usbdiag_trace( USBDIAG_I"Sending can state to device: vid = 0x%04x pid = 0x%04x port = %d\n",
								   diag_dev->idVendor,
								   diag_dev->idProduct,
								   diag_dev->portnum );
					(void)usb_diag_send_bulk_req(diag_dev,can_state);
				}
				else
				{
                    			usbdiag_trace(USBDIAG_W"Can't send URB because a send is pending, VID = 0x%x, PID = 0x%x, PORT = %d\n",diag_dev->idVendor, diag_dev->idProduct, diag_dev->portnum);
				}
			}
            		else
            		{
                		usbdiag_trace(USBDIAG_W"Device not configured: VID = 0x%x, PID = 0x%x, PORT = %d conf = %d\n",diag_dev->idVendor, diag_dev->idProduct, diag_dev->portnum, diag_dev->device_state);
            		}
		}

		if( foundDevice == 0 )
		{
			usbdiag_trace(USBDIAG_I"Can't send can state, device list is empty\n");
		}
		mutex_unlock(&g_usbmon_lock);
	}

	return rc;
}

/*! \fn static int usb_diag_send_bulk_req( struct usbdiag_device *diag_dev, USBDIAG_CAN_STATE_E can_state )
    \brief Sends the bulk request to notify the device of the can state
    \param[in] diag_dev - The device that must be checked
    \param[in] can_state - The state of the CAN
    \retval Zero indicates success, negative number error
*/
static int usb_diag_send_bulk_req( struct usbdiag_device *diag_dev, USBDIAG_CAN_STATE_E can_state )
{
	int rc = -ENODEV;
	unsigned char *buf = NULL;

   	if ( true == diag_dev->device_probed )
	{
		if( diag_dev->write_urb != NULL )
		{
			if( diag_dev->write_urb->transfer_buffer != NULL)
			{
				buf = (unsigned char *)diag_dev->write_urb->transfer_buffer;
				buf[0] = 0xFFU;			/* All the functions must be activated */
                		if( CAN_STATE_ON == can_state )
				{
					buf[1] = 0x0U;
				}
				else
				{
					buf[1] = 0x1U;
				}
				diag_dev->write_urb->transfer_buffer_length = BULK_BUFFER_SIZE;
                		atomic_set(&diag_dev->urb_was_sent, 1);
                		rc = usb_submit_urb(diag_dev->write_urb, GFP_KERNEL);
				if (rc < 0)
				{
                    			usbdiag_trace(USBDIAG_W"Cannot submit urb!\n");
                    			atomic_set(&diag_dev->urb_was_sent, 0);
				}
				else
				{
					rc = 0;
					usbdiag_trace(USBDIAG_I"Sent bulk urb with contents: [0x%02X 0x%02X]\n",buf[0],buf[1]);
				}
			}
            		else
            		{
               	 	usbdiag_trace(USBDIAG_W"Write URB transfer buffer is NULL");
            		}
		}
        	else
        	{
            		usbdiag_trace(USBDIAG_W"Write URB is NULL");
        	}
	}
	else
	{
        	usbdiag_trace(USBDIAG_W"can't send URB because the device is not probed\n");
	}
	return rc;
}

/*! \fn void usb_diag_enable_monitoring( bool enable )
    \brief Enables or disables the monitoring of ATB/DVD devices
    \param[in] enable - Enable or disable the monitoring
    \retval None
*/
void usb_diag_enable_monitoring( bool enable )
{
	if( ( false == g_monitoring_enabled ) && ( true == enable ) )
	{
		g_monitoring_enabled = true;
		usb_diag_register_usbcore();
        usbdiag_trace(USBDIAG_I"Enabled monitoring\n");
	}
	else if( ( true == g_monitoring_enabled ) && ( false == enable ) )
	{
		usb_diag_deregister_usbcore();
        usbdiag_trace(USBDIAG_I"Disabled monitoring\n");
        g_monitoring_enabled = false;
	}
}

#ifdef CONFIG_PM
/*! \fn static int usb_diag_suspend(struct usb_interface *intf, pm_message_t message)
    \brief Called by the OS when it wants to suspend the device
    \param[in] intf - The interface we registered for
    \param[in] message- The pm message
    \retval 0 In case we can suspend, < 0 otherwise
*/
static int usb_diag_suspend(struct usb_interface *intf, pm_message_t message)
{
    usbdiag_trace(USBDIAG_W"suspend not supported\n");
	return -1;
}

/*! \fn static int usb_diag_resume(struct usb_interface *intf)
    \brief Called by the OS when it wants to resume the device
    \param[in] intf - The interface we registered for
    \retval 0 In case we can resume, < 0 otherwise
*/
static int usb_diag_resume(struct usb_interface *intf)
{
    usbdiag_trace(USBDIAG_W"resume not supported\n");
	return -1;
}

/*! \fn static int usb_diag_reset_resume(struct usb_interface *intf)
    \brief Called by the OS when it wants to reset-resume the device
    \param[in] intf - The interface we registered for
    \retval 0 In case we can reset-resume, < 0 otherwise
*/
static int usb_diag_reset_resume(struct usb_interface *intf)
{
    usbdiag_trace(USBDIAG_W"reset_resume not supported\n");
	return -1;
}

#endif /* CONFIG_PM */

/*! \fn void usb_diag_force_full_speed_connect(bool forcefullspeed)
    \brief The function force the enumeration in the desired speed
    \param[in] forcefullspeed - Bool value true - Full speed, false - High speed
    \retval None
*/
void usb_diag_force_full_speed_connect(bool forcefullspeed)
{
	unsigned int pfsc = 0;
	unsigned long regval = 0;

	regval = readl(IO_ADDRESS(USBC_UH1_PORTSC1));
	usbdiag_trace(USBDIAG_I"Before USBC_UH1_PORTSC1 = 0x%lx\n", regval);

	if(forcefullspeed)
	{
		regval |= (1 << PFSC_BIT_FIELD);

	}
	else
	{
		regval &= ~(1 << PFSC_BIT_FIELD);
	}

	usbdiag_trace(USBDIAG_I"After USBC_UH1_PORTSC1 = 0x%lx\n", regval);

	writel(regval, IO_ADDRESS(USBC_UH1_PORTSC1));

	pfsc = (unsigned int)((readl(IO_ADDRESS(USBC_UH1_PORTSC1)) >> PFSC_BIT_FIELD) & 1);

	usbdiag_trace(USBDIAG_I"USBC_UH1_PORTSC1-->pfsc = %d\n", pfsc);
}

static void atb_device_lifecycle_control(struct work_struct *work)
{
	/* This delayed_work callback realizes the sequence of 3 x USB_DEVICE_CTRL messages with 50ms in between
	 *  when CAN state changes between NORMAL/ COM_OFF and MISE_EN_VEILLE
	 *  [according to GEN-INFO-TS-RESEAU-CPUSB.0464(2), GEN-INFO-TS-RESEAU-CPUSB.0465(2)] */

	static int send_counter = 0;
	/* current_can_state : represents the current CAN state for  which control message has to be sent 3 times in a raw.
	 * In case CAN lifecycle state changes while sending the current control message sequence,
	 * new_can_state will be used to trigger the new sequence of control messages */
	static USBDIAG_CAN_STATE_E current_can_state = CAN_STATE_UNINITIALIZED;
	USBDIAG_CAN_STATE_E new_can_state = CAN_STATE_UNINITIALIZED;

	if (send_counter == 0){
		/* Take current CAN state once per sequence (3 x USB_DEVICE_CTRL messages with 50ms in between) */
		current_can_state = (USBDIAG_CAN_STATE_E)atomic_read(&g_received_can_state);
		usbdiag_trace(USBDIAG_I"Begin ATB device control sequence. CAN state:%d", current_can_state);

	}

	if (send_counter < CTRL_MSGS_IN_SEQ){
		(void)usb_diag_send_can_state(current_can_state);
		send_counter ++;
		usbdiag_trace(USBDIAG_I"send  ATB device control message no :%d", send_counter);
	} /* no else because condition is updated in if branch */

	if (send_counter < CTRL_MSGS_IN_SEQ){
		queue_delayed_work(g_workqueue, &g_device_control_work, msecs_to_jiffies(DEVICE_LIFECYCLE_CTRL_MESSAGE_INTERVAL));
	}

	if (send_counter == CTRL_MSGS_IN_SEQ){
		send_counter = 0;
		usbdiag_trace(USBDIAG_I"Finished ATB device control sequence");
		new_can_state = (USBDIAG_CAN_STATE_E)atomic_read(&g_received_can_state);
		/* while sending the control message for one CAN state, the CAN state changed
		 * and is now time to schedule the control message sequence for new CAN state */
		if (new_can_state != current_can_state) {
			usbdiag_trace(USBDIAG_I"CAN state changed while ATB device control sequence");
			current_can_state = new_can_state;
			queue_delayed_work(g_workqueue, &g_device_control_work, msecs_to_jiffies(0));
		}
	}

}
