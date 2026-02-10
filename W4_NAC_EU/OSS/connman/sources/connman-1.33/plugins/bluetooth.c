/*
 *
 *  Connection Manager
 *
 *  Copyright (C) 2013  Intel Corporation. All rights reserved.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 2 as
 *  published by the Free Software Foundation.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <netinet/ether.h>
#include <glib.h>

#include <gio/gio.h>

#define CONNMAN_API_SUBJECT_TO_CHANGE
#include <connman/plugin.h>
#include <connman/technology.h>
#include <connman/device.h>
#include <connman/inet.h>
#include <connman/dbus.h>
#include <connman/log.h>

G_BEGIN_DECLS


/* ------------------------------------------------------------------------ */
/* Declarations for com.contiautomotive.Bluetooth.Manager */

#define BLUETOOTH_TYPE_MANAGER (bluetooth_manager_get_type ())
#define BLUETOOTH_MANAGER(o) (G_TYPE_CHECK_INSTANCE_CAST ((o), BLUETOOTH_TYPE_MANAGER, BluetoothManager))
#define BLUETOOTH_IS_MANAGER(o) (G_TYPE_CHECK_INSTANCE_TYPE ((o), BLUETOOTH_TYPE_MANAGER))
#define BLUETOOTH_MANAGER_GET_IFACE(o) (G_TYPE_INSTANCE_GET_INTERFACE ((o), BLUETOOTH_TYPE_MANAGER, BluetoothManagerIface))

struct _BluetoothManager;
typedef struct _BluetoothManager BluetoothManager;
typedef struct _BluetoothManagerIface BluetoothManagerIface;

struct _BluetoothManagerIface
{
  GTypeInterface parent_iface;


  gboolean (*handle_connect) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation,
    GVariant *arg_bt_addr,
    guint arg_service);

  gboolean (*handle_activate_service) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation,
    guint arg_service);

  gboolean (*handle_deactivate_service) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation,
    guint arg_service);

  gboolean (*handle_disconnect) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation,
    GVariant *arg_bt_addr,
    guint arg_service);

  gboolean (*handle_get_device_list) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation);

  gboolean (*handle_get_host_address) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation);

  gboolean (*handle_get_host_name) (
    BluetoothManager *object,
    GDBusMethodInvocation *invocation);

  void (*all_disconnected) (
    BluetoothManager *object,
    guint arg_payload);

  void (*authentication_status) (
    BluetoothManager *object,
    GVariant *arg_dev_list);

  void (*bt_svc_status) (
    BluetoothManager *object,
    guint arg_status);

  void (*service_activation_status) (
    BluetoothManager *object,
    GVariant *arg_status);

  void (*connection_status) (
    BluetoothManager *object,
    GVariant *arg_payload);

  void (*device_list_change) (
    BluetoothManager *object,
    GVariant *arg_devices);

  void (*services_discovered) (
    BluetoothManager *object,
    GVariant *arg_service_list);

};

GType bluetooth_manager_get_type (void) G_GNUC_CONST;

GDBusInterfaceInfo *bluetooth_manager_interface_info (void);
guint bluetooth_manager_override_properties (GObjectClass *klass, guint property_id_begin);
/* ---- */

#define BLUETOOTH_TYPE_MANAGER_PROXY (bluetooth_manager_proxy_get_type ())
#define BLUETOOTH_MANAGER_PROXY(o) (G_TYPE_CHECK_INSTANCE_CAST ((o), BLUETOOTH_TYPE_MANAGER_PROXY, BluetoothManagerProxy))
#define BLUETOOTH_MANAGER_PROXY_CLASS(k) (G_TYPE_CHECK_CLASS_CAST ((k), BLUETOOTH_TYPE_MANAGER_PROXY, BluetoothManagerProxyClass))
#define BLUETOOTH_MANAGER_PROXY_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), BLUETOOTH_TYPE_MANAGER_PROXY, BluetoothManagerProxyClass))
#define BLUETOOTH_IS_MANAGER_PROXY(o) (G_TYPE_CHECK_INSTANCE_TYPE ((o), BLUETOOTH_TYPE_MANAGER_PROXY))
#define BLUETOOTH_IS_MANAGER_PROXY_CLASS(k) (G_TYPE_CHECK_CLASS_TYPE ((k), BLUETOOTH_TYPE_MANAGER_PROXY))

typedef struct _BluetoothManagerProxy BluetoothManagerProxy;
typedef struct _BluetoothManagerProxyClass BluetoothManagerProxyClass;
typedef struct _BluetoothManagerProxyPrivate BluetoothManagerProxyPrivate;

struct _BluetoothManagerProxy
{
  /*< private >*/
  GDBusProxy parent_instance;
  BluetoothManagerProxyPrivate *priv;
};

struct _BluetoothManagerProxyClass
{
  GDBusProxyClass parent_class;
};

GType bluetooth_manager_proxy_get_type (void) G_GNUC_CONST;

G_END_DECLS


/** BT device list size */
#define BTMGR_DEVICE_LIST_SIZE      20

/** BT num of maximum supported services */
#define BTMGR_SERVICE_LIST_SIZE     20

/** BT class of device length */
#define BTMGR_COD_LEN               0x03

/** Bluetooth device address length */
#define BTMGR_BT_ADDR_LEN           0x06

/** BT device name length (248 max) */
#define BTMGR_BT_NAME_LEN           21
#define BTMGR_BT_NAME_BUF_SIZE      ((4 * BTMGR_BT_NAME_LEN) + 1)

#define BTSVC_BUS_NAME "com.contiautomotive.Bluetooth.MgrService"
#define BT_OBJECT_PATH "/com/contiautomotive/Bluetooth/BtObject"
#define BT_SERVICE     "com.contiautomotive.Bluetooth"
#define BT_MANAGER_INTERFACE            "com.contiautomotive.Bluetooth.Manager"
#define BTSVC_STATUS   "BtSvcStatus"

#define BLUEZ_SERVICE			"org.bluez"
#define BLUEZ_MANAGER_INTERFACE		BLUEZ_SERVICE ".Manager"
#define BLUEZ_ADAPTER_INTERFACE		BLUEZ_SERVICE ".Adapter"
#define BLUEZ_DEVICE_INTERFACE		BLUEZ_SERVICE ".Device"
#define BLUEZ_NETWORK_INTERFACE		BLUEZ_SERVICE ".Network"
#define BLUEZ_NETWORK_SERVER		BLUEZ_SERVICE ".NetworkServer"

#define LIST_ADAPTERS			"ListAdapters"
#define ADAPTER_ADDED			"AdapterAdded"
#define ADAPTER_REMOVED			"AdapterRemoved"
#define DEVICE_REMOVED			"DeviceRemoved"

#define PROPERTY_CHANGED		"PropertyChanged"
#define GET_PROPERTIES			"GetProperties"
#define SET_PROPERTY			"SetProperty"

#define CONNECT				"Connect"
#define DISCONNECT			"Disconnect"

#define REGISTER			"Register"
#define UNREGISTER			"Unregister"

#define UUID_NAP	"00001116-0000-1000-8000-00805f9b34fb"

#define TIMEOUT 5000

char btobjectpath[]= "/com/contiautomotive/Bluetooth/BtObject";

static const unsigned char null_bdaddr[]={0,0,0,0,0,0,0};
static const unsigned char null_name[] = {0x00};
/* Bluetooth service specific defines & Data */
/** Device info structure for device list*/
/** Device info about profile and state */
#define BTMGR_CLIENT_SERVICE_NUMBER (6)
#define HFP_SERVICE (0)
#define SPP_SERVICE (1)
#define A2DP_SERVICE (2)
#define MSG_SERVICE (3)
#define DUN_SERVICE  (4)
#define PAN_SERVICE  (5)
#define BT_MAX_PAN_DEVICES 10


/** BTMGR Service API response message status */
typedef enum
{
    RESP_SUCCESS,
    RESP_FAILURE,
    RESP_TIMEOUT,
    RESP_SEARCH_CANCELING,
    RESP_DEVICE_SEARCH_ONGOING,
    RESP_SERVICE_SEARCH_ONGOING,
    RESP_SEARCH_FAILED,
    RESP_SEARCH_FINISHED,
    RESP_PASSKEY_INVALID,
    RESP_PASSKEY_REQUESTED,
    RESP_ALREADY_PAIRED,
    RESP_PAIRING_ONGOING,
    RESP_PAIRING_FAILED,
    RESP_PAIRING_FINISHED,
    RESP_ALREADY_CONNECTED,
    RESP_SERVICE_NOT_SUPPORTED,
    RESP_MAX_DEVICES_ACHIEVED,
    RESP_CONNECTION_REJECTED,
    RESP_CONNECTING,
    RESP_CONNECT_FINISHED,
    RESP_CONNECT_FAILED,
    RESP_DISCONNECTING,
    RESP_DISCONNECT_FAILED,
    RESP_DISCONNECTED,
    RESP_RECONNECTING,
    RESP_RECONNECT_FINISHED,
    RESP_RECONNECT_FAILED,
    RESP_RECONNECT_EMPTY_DEV_LIST,
    RESP_LINK_LOSS_RECONNECTING,
    RESP_RECONNECTION_STOPPED,
    RESP_PAGE_TIMEOUT,
    RESP_READY,
    RESP_SHUTDOWN,
    RESP_OFF
} BTMGR_RESP_STATUS;

/** The value of connection status */
typedef enum
{
    CONNECT_ERROR = 0,
    CONNECTED,
    CONNECTING,
    DISCONNECT_FAILED,
    DISCONNECTED,
    CONNECTION_LOST,
    DISCONNECTING
} BTMGR_CONNECTION_TYPE;

typedef enum
{
    ICP_PROFILE_UUID = 0x1100,
    SPP_PROFILE_UUID = 0x1101,
    LAP_PROFILE_UUID = 0x1102,
    DUN_PROFILE_UUID = 0x1103,
    OBEX_IR_MC_SYNC_SERVICE_UUID = 0x1104,
    OBEX_OBJECT_PUSH_SERVICE_UUID = 0x1105,
    OBEX_FILE_TRANSFER_UUID = 0x1106,
    HS_PROFILE_UUID = 0x1108,
    CTP_PROFILE_UUID = 0x1109,
    AUDIO_SOURCE_UUID = 0x110A,
    AUDIO_SINK_UUID = 0x110B,
    AV_REMOTE_CONTROL_TARGET_UUID = 0x110C,
    ADVANCED_AUDIO_PROFILE_UUID = 0x110D,
    AV_REMOTE_CONTROL_UUID = 0x110E,
    FAX_PROFILE_UUID = 0x1111,
    HEADSET_AG_SERVICE_UUID = 0x1112,
    PAN_PANU_PROFILE_UUID = 0x1115,
    PAN_NAP_PROFILE_UUID = 0x1116,
    PAN_GN_PROFILE_UUID = 0x1117,
    DIRECT_PRINTING_UUID = 0x1118,
    REFERENCE_PRINTING_UUID = 0x1119,
    OBEX_IMAGING_UUID = 0x111A,
    OBEX_IMAGING_RESPONDER_UUID = 0x111B,
    HF_PROFILE_UUID = 0x111E,
    HFG_PROFILE_UUID = 0x111F,
    BASIC_PRINTING_UUID = 0x1122,
    PRINTING_STATUS_UUID = 0x1123,
    HID_PROFILE_UUID = 0x1124,
    HCR_PROFILE_UUID = 0x1125,
    SIM_ACCESS_PROFILE_UUID = 0x112D,
    OBEX_PBA_SERVER_PROFILE_UUID = 0x112F,
    PNP_INFORMATION_UUID = 0x1200,
    VIDEO_SOURCE_UUID = 0x1303,
    VIDEO_SINK_UUID = 0x1304,

    GENERIC_SERVICE              = 0x0000,
    IGNORE_SERVICE               = 0xffff     /* use to skip service discovery */
} BTMGR_SERVICE_TYPE;

typedef struct
{
    unsigned short int                profile_status;
    BTMGR_SERVICE_TYPE                profile_service;
} DevProfileStatusPayload;

typedef struct
{
 unsigned int isvalid;
 char *device_path;
 unsigned char bt_addr[BTMGR_BT_ADDR_LEN];
 struct connman_network *network;
}CONNMAN_BT_REF;


CONNMAN_BT_REF devlist[BT_MAX_PAN_DEVICES];


/* Profiles supported */
typedef struct BTMGR_SERIVICE_SUPPORTED_PAYLOAD__
   {
      unsigned char handsfree:1;
      unsigned char audio_video:1;
      unsigned char spp:1;
      unsigned char pbap:1;
      unsigned char opp:1;
      unsigned char dun:1;
      unsigned char pan:1;
    }BTMGR_SERIVICE_SUPPORTED;

typedef struct
{
   char                dev_name[BTMGR_BT_NAME_BUF_SIZE];
   unsigned char            bt_addr[BTMGR_BT_ADDR_LEN];
   unsigned short int       dev_class[BTMGR_COD_LEN];
   DevProfileStatusPayload      dev_state[BTMGR_CLIENT_SERVICE_NUMBER];
   BTMGR_SERVICE_TYPE           services[BTMGR_SERVICE_LIST_SIZE];
   BTMGR_SERIVICE_SUPPORTED	service_conn_status;
}DevStatusPayload;

typedef struct
{
    unsigned short int     clientSysState;
    unsigned short int     bt_addr[BTMGR_BT_ADDR_LEN];
    BTMGR_SERVICE_TYPE     services;
} ClientSysStatusPayload;

ClientSysStatusPayload client_sys[BTMGR_CLIENT_SERVICE_NUMBER];
DevStatusPayload sysDevList[BTMGR_DEVICE_LIST_SIZE];

typedef enum
{
  PLUGIN_CONNECTING = 0x00,
  PLUGIN_UNINITIALIZED,
  PLUGIN_POWEROFF,
  PLUGIN_INITIALIZED,
  PLUGIN_DISCONNECTING,
  PLUGIN_CONNECTED,
  PLUGIN_DISCONNECTED,
  PLUGIN_CONNECT_ERROR
}BT_STATES;

typedef struct
{
        BT_STATES state;
}BLUETOOTH_STATE;
unsigned char check_device_removed;
unsigned char removed_bdaddr[BTMGR_BT_ADDR_LEN];
unsigned char services_discovered;


char host_btaddr[6];
char host_name[BTMGR_BT_NAME_BUF_SIZE];
unsigned char new_paired_bt_addr[BTMGR_BT_ADDR_LEN];
unsigned char services_discovered_bt_addr[BTMGR_BT_ADDR_LEN];
unsigned char new_paired = FALSE;
unsigned int initial_network_check = FALSE;

unsigned char bt_chip_enabled = FALSE;

static DBusConnection *connection;

static BluetoothManager *btmgr_proxy_g = NULL;
static GHashTable *bluetooth_devices = NULL;
static GHashTable *bluetooth_networks = NULL;
static GHashTable *pending_networks = NULL;

static guint BTSVCWatchId;

static struct connman_network *bt_network_backup;

static void bt_process_dbus_error(GError *error);
void TrustedDeviceListHandler(BluetoothManager *bus_proxy, GVariant* payload);
static void remove_device_networks(struct connman_device *device);

typedef struct
{
  GDBusArgInfo parent_struct;
  gboolean use_gvariant;
} _ExtendedGDBusArgInfo;

typedef struct
{
  GDBusMethodInfo parent_struct;
  const gchar *signal_name;
  gboolean pass_fdlist;
} _ExtendedGDBusMethodInfo;

typedef struct
{
  GDBusSignalInfo parent_struct;
  const gchar *signal_name;
} _ExtendedGDBusSignalInfo;

typedef struct
{
  GDBusPropertyInfo parent_struct;
  const gchar *hyphen_name;
  gboolean use_gvariant;
} _ExtendedGDBusPropertyInfo;

typedef struct
{
  GDBusInterfaceInfo parent_struct;
  const gchar *hyphen_name;
} _ExtendedGDBusInterfaceInfo;

typedef struct
{
  const _ExtendedGDBusPropertyInfo *info;
  guint prop_id;
  GValue orig_value; /* the value before the change */
} ChangedProperty;

static void
_changed_property_free (ChangedProperty *data)
{
  g_value_unset (&data->orig_value);
  g_free (data);
}

static gboolean
_g_strv_equal0 (gchar **a, gchar **b)
{
  gboolean ret = FALSE;
  guint n;
  if (a == NULL && b == NULL)
    {
      ret = TRUE;
      goto out;
    }
  if (a == NULL || b == NULL)
    goto out;
  if (g_strv_length (a) != g_strv_length (b))
    goto out;
  for (n = 0; a[n] != NULL; n++)
    if (g_strcmp0 (a[n], b[n]) != 0)
      goto out;
  ret = TRUE;
out:
  return ret;
}

static gboolean
_g_variant_equal0 (GVariant *a, GVariant *b)
{
  gboolean ret = FALSE;
  if (a == NULL && b == NULL)
    {
      ret = TRUE;
      goto out;
    }
  if (a == NULL || b == NULL)
    goto out;
  ret = g_variant_equal (a, b);
out:
  return ret;
}

G_GNUC_UNUSED static gboolean
_g_value_equal (const GValue *a, const GValue *b)
{
  gboolean ret = FALSE;
  g_assert (G_VALUE_TYPE (a) == G_VALUE_TYPE (b));
  switch (G_VALUE_TYPE (a))
    {
      case G_TYPE_BOOLEAN:
        ret = (g_value_get_boolean (a) == g_value_get_boolean (b));
        break;
      case G_TYPE_UCHAR:
        ret = (g_value_get_uchar (a) == g_value_get_uchar (b));
        break;
      case G_TYPE_INT:
        ret = (g_value_get_int (a) == g_value_get_int (b));
        break;
      case G_TYPE_UINT:
        ret = (g_value_get_uint (a) == g_value_get_uint (b));
        break;
      case G_TYPE_INT64:
        ret = (g_value_get_int64 (a) == g_value_get_int64 (b));
        break;
      case G_TYPE_UINT64:
        ret = (g_value_get_uint64 (a) == g_value_get_uint64 (b));
        break;
      case G_TYPE_DOUBLE:
        ret = (g_value_get_double (a) == g_value_get_double (b));
        break;
      case G_TYPE_STRING:
        ret = (g_strcmp0 (g_value_get_string (a), g_value_get_string (b)) == 0);
        break;
      case G_TYPE_VARIANT:
        ret = _g_variant_equal0 (g_value_get_variant (a), g_value_get_variant (b));
        break;
      default:
        if (G_VALUE_TYPE (a) == G_TYPE_STRV)
          ret = _g_strv_equal0 (g_value_get_boxed (a), g_value_get_boxed (b));
        else
          g_critical ("_g_value_equal() does not handle type %s", g_type_name (G_VALUE_TYPE (a)));
        break;
    }
  return ret;
}

static void
_utf8_strncpy(char* dest, char* src, int max_len, int dest_size)
{
        char *str_end = NULL;
        int src_len;
        int dest_len;

        /* Get pointer to end of valid data (str_end) */
        g_utf8_validate(src, dest_size - 1, (const gchar **)&str_end);

        /* Select length of output string */
        src_len = g_utf8_strlen(src, str_end - src);
        dest_len = src_len > max_len ? max_len : src_len;

        /* Copy valid chars to destination buffer */
        memset(dest, 0, dest_size);
        g_utf8_strncpy(dest, src, dest_len);
}

/* ------------------------------------------------------------------------
 * Code for interface com.contiautomotive.Bluetooth.Manager
 * ------------------------------------------------------------------------
 */

/**
 * SECTION:BluetoothManager
 * @title: BluetoothManager
 * @short_description: Generated C code for the com.contiautomotive.Bluetooth.Manager D-Bus interface
 *
 * This section contains code for working with the <link linkend="gdbus-interface-com-contiautomotive-Bluetooth-Manager.top_of_page">com.contiautomotive.Bluetooth.Manager</link> D-Bus interface in C.
 */

/* ---- Introspection data for com.contiautomotive.Bluetooth.Manager ---- */

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_connect_IN_ARG_bt_addr =
{
  {
    -1,
    "bt_addr",
    "ay",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_connect_IN_ARG_service =
{
  {
    -1,
    "service",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_connect_IN_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_connect_IN_ARG_bt_addr,
  &_bluetooth_manager_method_info_connect_IN_ARG_service,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_connect =
{
  {
    -1,
    "Connect",
    (GDBusArgInfo **) &_bluetooth_manager_method_info_connect_IN_ARG_pointers,
    NULL,
    NULL
  },
  "handle-connect",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_disconnect_IN_ARG_bt_addr =
{
  {
    -1,
    "bt_addr",
    "ay",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_disconnect_IN_ARG_service =
{
  {
    -1,
    "service",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_disconnect_IN_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_disconnect_IN_ARG_bt_addr,
  &_bluetooth_manager_method_info_disconnect_IN_ARG_service,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_disconnect =
{
  {
    -1,
    "Disconnect",
    (GDBusArgInfo **) &_bluetooth_manager_method_info_disconnect_IN_ARG_pointers,
    NULL,
    NULL
  },
  "handle-disconnect",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_get_device_list_OUT_ARG_dev_list =
{
  {
    -1,
    "dev_list",
    "a(sayayauuuuuuuu)",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_get_device_list_OUT_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_get_device_list_OUT_ARG_dev_list,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_get_device_list =
{
  {
    -1,
    "GetDeviceList",
    NULL,
    (GDBusArgInfo **) &_bluetooth_manager_method_info_get_device_list_OUT_ARG_pointers,
    NULL
  },
  "handle-get-device-list",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_get_host_address_OUT_ARG_bt_addr =
{
  {
    -1,
    "bt_addr",
    "ay",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_get_host_address_OUT_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_get_host_address_OUT_ARG_bt_addr,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_get_host_address =
{
  {
    -1,
    "GetHostAddress",
    NULL,
    (GDBusArgInfo **) &_bluetooth_manager_method_info_get_host_address_OUT_ARG_pointers,
    NULL
  },
  "handle-get-host-address",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_activate_service_IN_ARG_service =
{
  {
    -1,
    "service",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_activate_service_IN_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_activate_service_IN_ARG_service,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_activate_service =
{
  {
    -1,
    "ActivateService",
    (GDBusArgInfo **) &_bluetooth_manager_method_info_activate_service_IN_ARG_pointers,
    NULL,
    NULL
  },
  "handle-activate-service",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_deactivate_service_IN_ARG_service =
{
  {
    -1,
    "service",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_deactivate_service_IN_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_deactivate_service_IN_ARG_service,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_deactivate_service =
{
  {
    -1,
    "DeactivateService",
    (GDBusArgInfo **) &_bluetooth_manager_method_info_deactivate_service_IN_ARG_pointers,
    NULL,
    NULL
  },
  "handle-deactivate-service",
  FALSE
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_method_info_get_host_name_OUT_ARG_host_name =
{
  {
    -1,
    "host_name",
    "s",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_method_info_get_host_name_OUT_ARG_pointers[] =
{
  &_bluetooth_manager_method_info_get_host_name_OUT_ARG_host_name,
  NULL
};

static const _ExtendedGDBusMethodInfo _bluetooth_manager_method_info_get_host_name =
{
  {
    -1,
    "GetHostName",
    NULL,
    (GDBusArgInfo **) &_bluetooth_manager_method_info_get_host_name_OUT_ARG_pointers,
    NULL
  },
  "handle-get-host-name",
  FALSE
};

static const _ExtendedGDBusMethodInfo * const _bluetooth_manager_method_info_pointers[] =
{
  &_bluetooth_manager_method_info_connect,
  &_bluetooth_manager_method_info_disconnect,
  &_bluetooth_manager_method_info_get_device_list,
  &_bluetooth_manager_method_info_get_host_address,
  &_bluetooth_manager_method_info_activate_service,
  &_bluetooth_manager_method_info_deactivate_service,
  &_bluetooth_manager_method_info_get_host_name,
  NULL
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_connection_status_ARG_payload =
{
  {
    -1,
    "payload",
    "(uayu)",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_connection_status_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_connection_status_ARG_payload,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_connection_status =
{
  {
    -1,
    "ConnectionStatus",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_connection_status_ARG_pointers,
    NULL
  },
  "connection-status"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_all_disconnected_ARG_payload =
{
  {
    -1,
    "payload",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_all_disconnected_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_all_disconnected_ARG_payload,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_all_disconnected =
{
  {
    -1,
    "AllDisconnected",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_all_disconnected_ARG_pointers,
    NULL
  },
  "all-disconnected"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_authentication_status_ARG_dev_list =
{
  {
    -1,
    "dev_list",
    "(uay)",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_authentication_status_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_authentication_status_ARG_dev_list,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_authentication_status =
{
  {
    -1,
    "AuthenticationStatus",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_authentication_status_ARG_pointers,
    NULL
  },
  "authentication-status"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_services_discovered_ARG_service_list =
{
  {
    -1,
    "service_list",
    "(uayayau)",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_services_discovered_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_services_discovered_ARG_service_list,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_services_discovered =
{
  {
    -1,
    "ServicesDiscovered",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_services_discovered_ARG_pointers,
    NULL
  },
  "services-discovered"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_device_list_change_ARG_devices =
{
  {
    -1,
    "devices",
    "(uay)",
    NULL
  },
  TRUE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_device_list_change_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_device_list_change_ARG_devices,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_device_list_change =
{
  {
    -1,
    "DeviceListChange",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_device_list_change_ARG_pointers,
    NULL
  },
  "device-list-change"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_bt_svc_status_ARG_status =
{
  {
    -1,
    "status",
    "u",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_bt_svc_status_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_bt_svc_status_ARG_status,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_bt_svc_status =
{
  {
    -1,
    "BtSvcStatus",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_bt_svc_status_ARG_pointers,
    NULL
  },
  "bt-svc-status"
};

static const _ExtendedGDBusArgInfo _bluetooth_manager_signal_info_service_activation_status_ARG_status =
{
  {
    -1,
    "status",
    "(uub)",
    NULL
  },
  FALSE
};

static const _ExtendedGDBusArgInfo * const _bluetooth_manager_signal_info_service_activation_status_ARG_pointers[] =
{
  &_bluetooth_manager_signal_info_service_activation_status_ARG_status,
  NULL
};

static const _ExtendedGDBusSignalInfo _bluetooth_manager_signal_info_service_activation_status =
{
  {
    -1,
    "ServiceActivationStatus",
    (GDBusArgInfo **) &_bluetooth_manager_signal_info_service_activation_status_ARG_pointers,
    NULL
  },
  "service-activation-status"
};

static const _ExtendedGDBusSignalInfo * const _bluetooth_manager_signal_info_pointers[] =
{
  &_bluetooth_manager_signal_info_connection_status,
  &_bluetooth_manager_signal_info_all_disconnected,
  &_bluetooth_manager_signal_info_authentication_status,
  &_bluetooth_manager_signal_info_services_discovered,
  &_bluetooth_manager_signal_info_device_list_change,
  &_bluetooth_manager_signal_info_bt_svc_status,
  &_bluetooth_manager_signal_info_service_activation_status,
  NULL
};

static const _ExtendedGDBusInterfaceInfo _bluetooth_manager_interface_info =
{
  {
    -1,
    "com.contiautomotive.Bluetooth.Manager",
    (GDBusMethodInfo **) &_bluetooth_manager_method_info_pointers,
    (GDBusSignalInfo **) &_bluetooth_manager_signal_info_pointers,
    NULL,
    NULL
  },
  "manager",
};


/**
 * bluetooth_manager_interface_info:
 *
 * Gets a machine-readable description of the <link linkend="gdbus-interface-com-contiautomotive-Bluetooth-Manager.top_of_page">com.contiautomotive.Bluetooth.Manager</link> D-Bus interface.
 *
 * Returns: (transfer none): A #GDBusInterfaceInfo. Do not free.
 */
GDBusInterfaceInfo *
bluetooth_manager_interface_info (void)
{
  return (GDBusInterfaceInfo *) &_bluetooth_manager_interface_info;
}

/**
 * bluetooth_manager_override_properties:
 * @klass: The class structure for a #GObject<!-- -->-derived class.
 * @property_id_begin: The property id to assign to the first overridden property.
 *
 * Overrides all #GObject properties in the #BluetoothManager interface for a concrete class.
 * The properties are overridden in the order they are defined.
 *
 * Returns: The last property id.
 */
guint
bluetooth_manager_override_properties (GObjectClass *klass, guint property_id_begin)
{
  return property_id_begin - 1;
}


/**
 * BluetoothManager:
 *
 * Abstract interface type for the D-Bus interface <link linkend="gdbus-interface-com-contiautomotive-Bluetooth-Manager.top_of_page">com.contiautomotive.Bluetooth.Manager</link>.
 */

/**
 * BluetoothManagerIface:
 * @parent_iface: The parent interface.
 * @handle_connect: Handler for the #BluetoothManager::handle-connect signal.
 * @handle_deactivate_service: Handler for the #BluetoothManager::handle-deactivate-service signal.
 * @handle_disconnect: Handler for the #BluetoothManager::handle-disconnect signal.
 * @handle_activate_service: Handler for the #BluetoothManager::handle-activate-service signal.
 * @handle_get_device_list: Handler for the #BluetoothManager::handle-get-device-list signal.
 * @handle_get_host_address: Handler for the #BluetoothManager::handle-get-host-address signal.
 * @handle_get_host_name: Handler for the #BluetoothManager::handle-get-host-name signal.
 * @all_disconnected: Handler for the #BluetoothManager::all-disconnected signal.
 * @authentication_status: Handler for the #BluetoothManager::authentication-status signal.
 * @bt_svc_status: Handler for the #BluetoothManager::bt-svc-status signal.
 * @service_activation_status: Handler for the #BluetoothManager::service-activation-status signal.
 * @connection_status: Handler for the #BluetoothManager::connection-status signal.
 * @device_list_change: Handler for the #BluetoothManager::device-list-change signal.
 * @services_discovered: Handler for the #BluetoothManager::services-discovered signal.
 *
 * Virtual table for the D-Bus interface <link linkend="gdbus-interface-com-contiautomotive-Bluetooth-Manager.top_of_page">com.contiautomotive.Bluetooth.Manager</link>.
 */

static void
bluetooth_manager_default_init (BluetoothManagerIface *iface)
{
    /* GObject signals for incoming D-Bus method calls: */
    /**
    * BluetoothManager::handle-connect:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    * @arg_bt_addr: Argument passed by remote caller.
    * @arg_service: Argument passed by remote caller.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.Connect">Connect()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_connect() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-connect",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_connect),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    3,
                    G_TYPE_DBUS_METHOD_INVOCATION, G_TYPE_VARIANT, G_TYPE_UINT);

    /**
    * BluetoothManager::handle-disconnect:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    * @arg_bt_addr: Argument passed by remote caller.
    * @arg_service: Argument passed by remote caller.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.Disconnect">Disconnect()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_disconnect() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-disconnect",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_disconnect),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    3,
                    G_TYPE_DBUS_METHOD_INVOCATION, G_TYPE_VARIANT, G_TYPE_UINT);

    /**
    * BluetoothManager::handle-get-device-list:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetDeviceList">GetDeviceList()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_get_device_list() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-get-device-list",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_get_device_list),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    1,
                    G_TYPE_DBUS_METHOD_INVOCATION);

    /**
    * BluetoothManager::handle-get-host-address:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetHostAddress">GetHostAddress()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_get_host_address() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-get-host-address",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_get_host_address),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    1,
                    G_TYPE_DBUS_METHOD_INVOCATION);

    /**
    * BluetoothManager::handle-activate-service:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    * @arg_service: Argument passed by remote caller.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.ActivateService">ActivateService()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_activate_service() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-activate-service",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_activate_service),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    2,
                    G_TYPE_DBUS_METHOD_INVOCATION, G_TYPE_UINT);

    /**
    * BluetoothManager::handle-deactivate-service:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    * @arg_service: Argument passed by remote caller.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.DeactivateService">DeactivateService()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_deactivate_service() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-deactivate-service",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_deactivate_service),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    2,
                    G_TYPE_DBUS_METHOD_INVOCATION, G_TYPE_UINT);

    /**
    * BluetoothManager::handle-get-host-name:
    * @object: A #BluetoothManager.
    * @invocation: A #GDBusMethodInvocation.
    *
    * Signal emitted when a remote caller is invoking the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetHostName">GetHostName()</link> D-Bus method.
    *
    * If a signal handler returns %TRUE, it means the signal handler will handle the invocation (e.g. take a reference to @invocation and eventually call bluetooth_manager_complete_get_host_name() or e.g. g_dbus_method_invocation_return_error() on it) and no order signal handlers will run. If no signal handler handles the invocation, the %G_DBUS_ERROR_UNKNOWN_METHOD error is returned.
    *
    * Returns: %TRUE if the invocation was handled, %FALSE to let other signal handlers run.
    */
    g_signal_new ("handle-get-host-name",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, handle_get_host_name),
                    g_signal_accumulator_true_handled,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_BOOLEAN,
                    1,
                    G_TYPE_DBUS_METHOD_INVOCATION);

    /* GObject signals for received D-Bus signals: */
    /**
    * BluetoothManager::connection-status:
    * @object: A #BluetoothManager.
    * @arg_payload: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.ConnectionStatus">"ConnectionStatus"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("connection-status",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, connection_status),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_VARIANT);

    /**
    * BluetoothManager::all-disconnected:
    * @object: A #BluetoothManager.
    * @arg_payload: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.AllDisconnected">"AllDisconnected"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("all-disconnected",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, all_disconnected),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_UINT);

    /**
    * BluetoothManager::authentication-status:
    * @object: A #BluetoothManager.
    * @arg_dev_list: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.AuthenticationStatus">"AuthenticationStatus"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("authentication-status",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, authentication_status),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_VARIANT);

    /**
    * BluetoothManager::services-discovered:
    * @object: A #BluetoothManager.
    * @arg_service_list: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.ServicesDiscovered">"ServicesDiscovered"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("services-discovered",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, services_discovered),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_VARIANT);

    /**
    * BluetoothManager::device-list-change:
    * @object: A #BluetoothManager.
    * @arg_devices: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.DeviceListChange">"DeviceListChange"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("device-list-change",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, device_list_change),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_VARIANT);

    /**
    * BluetoothManager::bt-svc-status:
    * @object: A #BluetoothManager.
    * @arg_status: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.BtSvcStatus">"BtSvcStatus"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("bt-svc-status",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, bt_svc_status),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_UINT);

    /**
    * BluetoothManager::service-activation-status:
    * @object: A #BluetoothManager.
    * @arg_status: Argument.
    *
    * On the client-side, this signal is emitted whenever the D-Bus signal <link linkend="gdbus-signal-com-contiautomotive-Bluetooth-Manager.ServiceActivationStatus">"ServiceActivationStatus"</link> is received.
    *
    * On the service-side, this signal can be used with e.g. g_signal_emit_by_name() to make the object emit the D-Bus signal.
    */
    g_signal_new ("service-activation-status",
                    G_TYPE_FROM_INTERFACE (iface),
                    G_SIGNAL_RUN_LAST,
                    G_STRUCT_OFFSET (BluetoothManagerIface, service_activation_status),
                    NULL,
                    NULL,
                    g_cclosure_marshal_generic,
                    G_TYPE_NONE,
                    1, G_TYPE_VARIANT);

}

typedef BluetoothManagerIface BluetoothManagerInterface;
G_DEFINE_INTERFACE (BluetoothManager, bluetooth_manager, G_TYPE_OBJECT);

/**
 * bluetooth_manager_call_connect_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_bt_addr: Argument to pass with the method invocation.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.Connect">Connect()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_connect() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_connect_sync (
    BluetoothManager *proxy,
    GVariant *arg_bt_addr,
    guint arg_service,
    GCancellable *cancellable,
    GError **error)
{
    GVariant *_ret;
    _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
                                    "Connect",
                                    g_variant_new ("(@ayu)",
                                                   arg_bt_addr,
                                                   arg_service),
                                    G_DBUS_CALL_FLAGS_NONE,
                                    -1,
                                    cancellable,
                                    error);
                                    if (_ret == NULL)
                                    goto _out;
                                    g_variant_get (_ret,
                                    "()");
    g_variant_unref (_ret);
_out:
    return _ret != NULL;
}

/**
 * bluetooth_manager_call_disconnect_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_bt_addr: Argument to pass with the method invocation.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.Disconnect">Disconnect()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_disconnect() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_disconnect_sync (
    BluetoothManager *proxy,
    GVariant *arg_bt_addr,
    guint arg_service,
    GCancellable *cancellable,
    GError **error)
{
    GVariant *_ret;
    _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
                                    "Disconnect",
                                    g_variant_new ("(@ayu)",
                                                   arg_bt_addr,
                                                   arg_service),
                                    G_DBUS_CALL_FLAGS_NONE,
                                    -1,
                                    cancellable,
                                    error);
                                    if (_ret == NULL)
                                    goto _out;
                                    g_variant_get (_ret,
                                    "()");
    g_variant_unref (_ret);
_out:
    return _ret != NULL;
}

/**
 * bluetooth_manager_call_get_device_list_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @out_dev_list: (out): Return location for return parameter or %NULL to ignore.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetDeviceList">GetDeviceList()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_get_device_list() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_get_device_list_sync (
    BluetoothManager *proxy,
    GVariant **out_dev_list,
    GCancellable *cancellable,
    GError **error)
{
    GVariant *_ret;
    _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
                                    "GetDeviceList",
                                    g_variant_new ("()"),
                                    G_DBUS_CALL_FLAGS_NONE,
                                    -1,
                                    cancellable,
                                    error);
                                    if (_ret == NULL)
                                    goto _out;
                                    g_variant_get (_ret,
                                                 "(@a(sayayauuuuuuuu))",
                                    out_dev_list);
    g_variant_unref (_ret);
_out:
    return _ret != NULL;
}

/**
 * bluetooth_manager_call_get_host_address_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @out_bt_addr: (out): Return location for return parameter or %NULL to ignore.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetHostAddress">GetHostAddress()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_get_host_address() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_get_host_address_sync (
    BluetoothManager *proxy,
    GVariant **out_bt_addr,
    GCancellable *cancellable,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
    "GetHostAddress",
    g_variant_new ("()"),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "(@ay)",
                 out_bt_addr);
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/**
 * bluetooth_manager_call_activate_service:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @callback: A #GAsyncReadyCallback to call when the request is satisfied or %NULL.
 * @user_data: User data to pass to @callback.
 *
 * Asynchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.ActivateService">ActivateService()</link> D-Bus method on @proxy.
 * When the operation is finished, @callback will be invoked in the <link linkend="g-main-context-push-thread-default">thread-default main loop</link> of the thread you are calling this method from.
 * You can then call bluetooth_manager_call_activate_service_finish() to get the result of the operation.
 *
 * See bluetooth_manager_call_activate_service_sync() for the synchronous, blocking version of this method.
 */
void
bluetooth_manager_call_activate_service (
    BluetoothManager *proxy,
    guint arg_service,
    GCancellable *cancellable,
    GAsyncReadyCallback callback,
    gpointer user_data)
{
  g_dbus_proxy_call (G_DBUS_PROXY (proxy),
    "ActivateService",
    g_variant_new ("(u)",
                   arg_service),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    callback,
    user_data);
}

/**
 * bluetooth_manager_call_activate_service_finish:
 * @proxy: A #BluetoothManagerProxy.
 * @res: The #GAsyncResult obtained from the #GAsyncReadyCallback passed to bluetooth_manager_call_activate_service().
 * @error: Return location for error or %NULL.
 *
 * Finishes an operation started with bluetooth_manager_call_activate_service().
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_activate_service_finish (
    BluetoothManager *proxy,
    GAsyncResult *res,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_finish (G_DBUS_PROXY (proxy), res, error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "()");
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/**
 * bluetooth_manager_call_activate_service_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.ActivateService">ActivateService()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_activate_service() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_activate_service_sync (
    BluetoothManager *proxy,
    guint arg_service,
    GCancellable *cancellable,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
    "ActivateService",
    g_variant_new ("(u)",
                   arg_service),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "()");
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/**
 * bluetooth_manager_call_deactivate_service:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @callback: A #GAsyncReadyCallback to call when the request is satisfied or %NULL.
 * @user_data: User data to pass to @callback.
 *
 * Asynchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.DeactivateService">DeactivateService()</link> D-Bus method on @proxy.
 * When the operation is finished, @callback will be invoked in the <link linkend="g-main-context-push-thread-default">thread-default main loop</link> of the thread you are calling this method from.
 * You can then call bluetooth_manager_call_deactivate_service_finish() to get the result of the operation.
 *
 * See bluetooth_manager_call_deactivate_service_sync() for the synchronous, blocking version of this method.
 */
void
bluetooth_manager_call_deactivate_service (
    BluetoothManager *proxy,
    guint arg_service,
    GCancellable *cancellable,
    GAsyncReadyCallback callback,
    gpointer user_data)
{
  g_dbus_proxy_call (G_DBUS_PROXY (proxy),
    "DeactivateService",
    g_variant_new ("(u)",
                   arg_service),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    callback,
    user_data);
}

/**
 * bluetooth_manager_call_deactivate_service_finish:
 * @proxy: A #BluetoothManagerProxy.
 * @res: The #GAsyncResult obtained from the #GAsyncReadyCallback passed to bluetooth_manager_call_deactivate_service().
 * @error: Return location for error or %NULL.
 *
 * Finishes an operation started with bluetooth_manager_call_deactivate_service().
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_deactivate_service_finish (
    BluetoothManager *proxy,
    GAsyncResult *res,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_finish (G_DBUS_PROXY (proxy), res, error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "()");
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/**
 * bluetooth_manager_call_deactivate_service_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @arg_service: Argument to pass with the method invocation.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.DeactivateService">DeactivateService()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_deactivate_service() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_deactivate_service_sync (
    BluetoothManager *proxy,
    guint arg_service,
    GCancellable *cancellable,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
    "DeactivateService",
    g_variant_new ("(u)",
                   arg_service),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "()");
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/**
 * bluetooth_manager_call_get_host_name_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @out_host_name: (out): Return location for return parameter or %NULL to ignore.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetHostName">GetHostName()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_call_get_host_name() for the asynchronous version of this method.
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_get_host_name_sync (
    BluetoothManager *proxy,
    gchar **out_host_name,
    GCancellable *cancellable,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
    "GetHostName",
    g_variant_new ("()"),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "(s)",
                 out_host_name);
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}



/**
 * bluetooth_manager_call_get_btsvc_status_sync:
 * @proxy: A #BluetoothManagerProxy.
 * @out_btsvc_status: (out): Return btsvc status.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL.
 *
 * Synchronously invokes the <link linkend="gdbus-method-com-contiautomotive-Bluetooth-Manager.GetBluetoothStatus">GetBluetoothStatus()</link> D-Bus method on @proxy. The calling thread is blocked until a reply is received.
 *
 *
 * Returns: (skip): %TRUE if the call succeded, %FALSE if @error is set.
 */
gboolean
bluetooth_manager_call_get_btsvc_status_sync (
    BluetoothManager *proxy,
    gboolean *out_btsvc_status,
    GCancellable *cancellable,
    GError **error)
{
  GVariant *_ret;
  _ret = g_dbus_proxy_call_sync (G_DBUS_PROXY (proxy),
    "GetBluetoothStatus",
    g_variant_new ("()"),
    G_DBUS_CALL_FLAGS_NONE,
    -1,
    cancellable,
    error);
  if (_ret == NULL)
    goto _out;
  g_variant_get (_ret,
                 "(b)",
                 out_btsvc_status);
  g_variant_unref (_ret);
_out:
  return _ret != NULL;
}

/* ------------------------------------------------------------------------ */

/**
 * BluetoothManagerProxy:
 *
 * The #BluetoothManagerProxy structure contains only private data and should only be accessed using the provided API.
 */

/**
 * BluetoothManagerProxyClass:
 * @parent_class: The parent class.
 *
 * Class structure for #BluetoothManagerProxy.
 */

struct _BluetoothManagerProxyPrivate
{
  GData *qdata;
};

static void bluetooth_manager_proxy_iface_init (BluetoothManagerIface *iface);

G_DEFINE_TYPE_WITH_CODE (BluetoothManagerProxy, bluetooth_manager_proxy, G_TYPE_DBUS_PROXY,
                         G_IMPLEMENT_INTERFACE (BLUETOOTH_TYPE_MANAGER, bluetooth_manager_proxy_iface_init));

static void
bluetooth_manager_proxy_finalize (GObject *object)
{
  BluetoothManagerProxy *proxy = BLUETOOTH_MANAGER_PROXY (object);
  g_datalist_clear (&proxy->priv->qdata);
  G_OBJECT_CLASS (bluetooth_manager_proxy_parent_class)->finalize (object);
}

static void
bluetooth_manager_proxy_get_property (GObject      *object,
  guint         prop_id,
  GValue       *value,
  GParamSpec   *pspec)
{
}

static void
bluetooth_manager_proxy_set_property (GObject      *object,
  guint         prop_id,
  const GValue *value,
  GParamSpec   *pspec)
{
}

static void
bluetooth_manager_proxy_g_signal (GDBusProxy *proxy,
  const gchar *sender_name,
  const gchar *signal_name,
  GVariant *parameters)
{
  _ExtendedGDBusSignalInfo *info;
  GVariantIter iter;
  GVariant *child;
  GValue *paramv;
  guint num_params;
  guint n;
  guint signal_id;
  info = (_ExtendedGDBusSignalInfo *) g_dbus_interface_info_lookup_signal ((GDBusInterfaceInfo *) &_bluetooth_manager_interface_info, signal_name);
  if (info == NULL)
    return;
  num_params = g_variant_n_children (parameters);
  paramv = g_new0 (GValue, num_params + 1);
  g_value_init (&paramv[0], BLUETOOTH_TYPE_MANAGER);
  g_value_set_object (&paramv[0], proxy);
  g_variant_iter_init (&iter, parameters);
  n = 1;
  while ((child = g_variant_iter_next_value (&iter)) != NULL)
    {
      _ExtendedGDBusArgInfo *arg_info = (_ExtendedGDBusArgInfo *) info->parent_struct.args[n - 1];
      if (arg_info->use_gvariant)
        {
          g_value_init (&paramv[n], G_TYPE_VARIANT);
          g_value_set_variant (&paramv[n], child);
          n++;
        }
      else
        g_dbus_gvariant_to_gvalue (child, &paramv[n++]);
      g_variant_unref (child);
    }
  signal_id = g_signal_lookup (info->signal_name, BLUETOOTH_TYPE_MANAGER);
  g_signal_emitv (paramv, signal_id, 0, NULL);
  for (n = 0; n < num_params + 1; n++)
    g_value_unset (&paramv[n]);
  g_free (paramv);
}

static void
bluetooth_manager_proxy_g_properties_changed (GDBusProxy *_proxy,
  GVariant *changed_properties,
  const gchar *const *invalidated_properties)
{
  BluetoothManagerProxy *proxy = BLUETOOTH_MANAGER_PROXY (_proxy);
  guint n;
  const gchar *key;
  GVariantIter *iter;
  _ExtendedGDBusPropertyInfo *info;
  g_variant_get (changed_properties, "a{sv}", &iter);
  while (g_variant_iter_next (iter, "{&sv}", &key, NULL))
    {
      info = (_ExtendedGDBusPropertyInfo *) g_dbus_interface_info_lookup_property ((GDBusInterfaceInfo *) &_bluetooth_manager_interface_info, key);
      g_datalist_remove_data (&proxy->priv->qdata, key);
      if (info != NULL)
        g_object_notify (G_OBJECT (proxy), info->hyphen_name);
    }
  g_variant_iter_free (iter);
  for (n = 0; invalidated_properties[n] != NULL; n++)
    {
      info = (_ExtendedGDBusPropertyInfo *) g_dbus_interface_info_lookup_property ((GDBusInterfaceInfo *) &_bluetooth_manager_interface_info, invalidated_properties[n]);
      g_datalist_remove_data (&proxy->priv->qdata, invalidated_properties[n]);
      if (info != NULL)
        g_object_notify (G_OBJECT (proxy), info->hyphen_name);
    }
}

static void
bluetooth_manager_proxy_init (BluetoothManagerProxy *proxy)
{
  proxy->priv = G_TYPE_INSTANCE_GET_PRIVATE (proxy, BLUETOOTH_TYPE_MANAGER_PROXY, BluetoothManagerProxyPrivate);
  g_dbus_proxy_set_interface_info (G_DBUS_PROXY (proxy), bluetooth_manager_interface_info ());
}

static void
bluetooth_manager_proxy_class_init (BluetoothManagerProxyClass *klass)
{
  GObjectClass *gobject_class;
  GDBusProxyClass *proxy_class;

  g_type_class_add_private (klass, sizeof (BluetoothManagerProxyPrivate));

  gobject_class = G_OBJECT_CLASS (klass);
  gobject_class->finalize     = bluetooth_manager_proxy_finalize;
  gobject_class->get_property = bluetooth_manager_proxy_get_property;
  gobject_class->set_property = bluetooth_manager_proxy_set_property;

  proxy_class = G_DBUS_PROXY_CLASS (klass);
  proxy_class->g_signal = bluetooth_manager_proxy_g_signal;
  proxy_class->g_properties_changed = bluetooth_manager_proxy_g_properties_changed;

}

static void
bluetooth_manager_proxy_iface_init (BluetoothManagerIface *iface)
{
}

/**
 * bluetooth_manager_proxy_new_for_bus_sync:
 * @bus_type: A #GBusType.
 * @flags: Flags from the #GDBusProxyFlags enumeration.
 * @name: A bus name (well-known or unique).
 * @object_path: An object path.
 * @cancellable: (allow-none): A #GCancellable or %NULL.
 * @error: Return location for error or %NULL
 *
 * Like bluetooth_manager_proxy_new_sync() but takes a #GBusType instead of a #GDBusConnection.
 *
 * The calling thread is blocked until a reply is received.
 *
 * See bluetooth_manager_proxy_new_for_bus() for the asynchronous version of this constructor.
 *
 * Returns: (transfer full) (type BluetoothManagerProxy): The constructed proxy object or %NULL if @error is set.
 */
BluetoothManager *
bluetooth_manager_proxy_new_for_bus_sync (
    GBusType             bus_type,
    GDBusProxyFlags      flags,
    const gchar         *name,
    const gchar         *object_path,
    GCancellable        *cancellable,
    GError             **error)
{
  GInitable *ret;
  ret = g_initable_new (BLUETOOTH_TYPE_MANAGER_PROXY, cancellable, error, "g-flags", flags, "g-name", name, "g-bus-type", bus_type, "g-object-path", object_path, "g-interface-name", "com.contiautomotive.Bluetooth.Manager", NULL);
  if (ret != NULL)
    return BLUETOOTH_MANAGER (ret);
  else
    return NULL;
}

/**************************************************************************
 print_bt_addr

 Description: print BT address
 **************************************************************************/
static void print_bt_addr(const uint8_t* bt_addr)
{
    DBG("BDADDR = %02x %02x %02x %02x %02x %02x", bt_addr[0],bt_addr[1],bt_addr[2],bt_addr[3],bt_addr[4],bt_addr[5]);
}

static unsigned char get_adapter_address(BluetoothManager *proxy)
{
        GError *error = NULL;
        GVariant *OUT_bt_addr;
        unsigned char result;
        DBG("Trying to Get Host Address ");
        /* Get the host Address */

        if(!bluetooth_manager_call_get_host_address_sync(proxy,&OUT_bt_addr,NULL, &error))
        {
         /* There was an error processing the Address */
         bt_process_dbus_error(error);
         result = FALSE;
        }
        else
        {
            int i=0;
            DBG("Local BT(Host) Address is: ");
            memset (host_btaddr, 0, sizeof(host_btaddr));
            DBG("Host address is :");
            print_bt_addr(host_btaddr);
            {
              GVariantIter *iter;

              g_variant_get (OUT_bt_addr, "ay", &iter);
              while (g_variant_iter_loop (iter, "y", &host_btaddr[i]))
              {
                i++;
                if (i == BTMGR_BT_ADDR_LEN) break;
              }
              g_variant_iter_free (iter);
            }

            g_variant_unref (OUT_bt_addr);
         result = TRUE;
        }

        return result;

}
static unsigned char get_adapter_name(BluetoothManager *proxy)
{
    GError *error = NULL;
    gchar *OUT_host_name;
    unsigned char result;

    /* Get the host name */
    DBG("Get the HostName ");

    if(!bluetooth_manager_call_get_host_name_sync(proxy, &OUT_host_name, NULL, &error))
    {
         /* There was an error processing the name */
         bt_process_dbus_error(error);
         result =FALSE;
    }
    else
    {
        DBG("BT Host name is : %s \n", OUT_host_name);
        /* make local copy */
        _utf8_strncpy(host_name, OUT_host_name, BTMGR_BT_NAME_LEN, BTMGR_BT_NAME_BUF_SIZE);
        g_free(OUT_host_name);
        result = TRUE;
    }
    return result;
}


/*****************************************************************************
* Function name: encap_bt_addr
* Description:
*           the function to encap bt address to g_array
* INPUT:
*           uint8_t *bt_addr
*
* RETURN:  GArray*
*
******************************************************************************/
static GVariant* encap_current_bt_addr(unsigned char* bt_addr)
{
    GVariantBuilder *builder;
    GVariant *value;
    int i;

    builder = g_variant_builder_new (G_VARIANT_TYPE ("ay"));
    for (i = 0; i < 6; i++)
    {
        g_variant_builder_add (builder, "y", bt_addr[i]);
    }
    value = g_variant_new ("ay", builder);
    g_variant_builder_unref (builder);
    return value;
}
static void bt_process_dbus_error(GError *error)
{
    g_printerr ("Error calling method: %s", error->message);
    g_error_free (error);
}



static BLUETOOTH_STATE bt_state;

static int pan_probe(struct connman_network *network)
{
    DBG("pan_probe : network %p", network);
    return 0;
}

static void pan_remove(struct connman_network *network)
{
    DBG("pan_remove : network %p", network);
}
static void disconnect_method_response(struct connman_network *network, const char* interface)
{
    struct connman_service *service;

    service = connman_service_lookup_from_network(network);

    if (!service)
            return;

    DBG("network %p service %p", network, service);
    __connman_service_disconnect(service);
    connman_network_set_connected(network, FALSE);
}

static void connect_method_response(struct connman_network *network, const char* interface, unsigned char status)
{
    DBusMessage *reply;
    DBusError error;
    int index;
    DBG("network %p", network);
    DBG("interface %s", interface);
    index = connman_inet_ifindex(interface);
    /* The index is used for socket communications, which might not be used by our code */
    if(network != NULL)
    {
        connman_network_set_index(network, index);
        if(status == CONNECTED)
        {
            bt_state.state = PLUGIN_CONNECTED;
            connman_network_set_connected(network, TRUE);
        }
        else if(status == CONNECT_ERROR)
        {
            bt_state.state = PLUGIN_CONNECT_ERROR;
            connman_network_set_connected(network, FALSE);
        }
        return;
    }
    else
    {
        DBG("Network is NULL, this wasn't a user request.");
    }
}


static int pan_connect(struct connman_network *network)
{
    /* Pointer to the network is passed */
    const char *path = connman_network_get_string(network, "Path");
    const char *uuid = "nap";
    //DBusMessage *message;
    DBusPendingCall *call;
    GVariant* IN_bt_addr = NULL;
    unsigned int IN_service = PAN_NAP_PROFILE_UUID;
    GError *error = NULL;
    int inc=0;

    if (path == NULL)
    {
        /* There is an error in processing */
        /* TODO : x-paipra */
        DBG("The path parameter is NULL; Cannot proceed further.");
        return -EINVAL;
    }
    DBG("Path for Connect = %s", path);

    /* If already in connecting state do not send any response */
    if(bt_state.state == PLUGIN_CONNECTING)
    {
        DBG("Connection already in progress : No update \n");
        return -EINVAL;
    }

    if(bt_state.state == PLUGIN_DISCONNECTING)
    {
        DBG("Disconnection in progress\n");
        return -EEXIST;
    }


    /* Make a copy of the network stucture. To be used when connection status reply arrives */
    bt_network_backup = network;
    DBG("network %p", network);
    DBG("network %p", bt_network_backup);

    /* Insert code for btsvc specific call */
    /* Need to introduce a wrapper for the code */
    /* Construct the message for the connect method call */
    /* Convert the BDADDR and UUID to the actual required by the DBUS call */
    /* check if the max number of PAN devices allowed is reached */

    for(inc =0;inc<BT_MAX_PAN_DEVICES;inc++)
    {
        if(devlist[inc].isvalid && (strcmp(devlist[inc].device_path,path)==0))
        {
            char *btaddrptr = (char *)&devlist[inc].bt_addr;
            DBG("Path found in local array = %s", devlist[inc].device_path);
            DBG("Path sent for connection  = %s", path);
            DBG("match found, capture the BDADDR after %u iterations",inc);
            IN_bt_addr = encap_current_bt_addr(btaddrptr);
            DBG("got the IN_bt_addr: breaking");
            break;
        }
    }
    if(inc <BT_MAX_PAN_DEVICES)
    {
        DBG("Connecting to the Bluetooth device.");

        if(!bluetooth_manager_call_connect_sync(btmgr_proxy_g,IN_bt_addr,IN_service,NULL,&error))
        {
            /* There was an error processing the Address */
            bt_process_dbus_error(error);
        }
        g_variant_unref (IN_bt_addr);

        bt_state.state = PLUGIN_CONNECTING;
        return -EINPROGRESS;
    }
    else
    {
        DBG("Max number of devices reached. Not connecting.");
        return -EINVAL;
    }

}
static int pan_disconnect(struct connman_network *network)
{
    const char *path = connman_network_get_string(network, "Path");
    DBusMessage *message;
    DBusPendingCall *call;
    GVariant *IN_bt_addr = NULL;
    unsigned int IN_service = PAN_NAP_PROFILE_UUID;
    GError *error = NULL;
    int inc=0;


    DBG("network %p", network);

    if (path == NULL)
    {
        DBG("The path field is empty");
        return -EINVAL;
    }

    if(bt_state.state == PLUGIN_DISCONNECTING)
    {
        DBG("DisConnection already in progress : No update");
        return -EINVAL;
    }
    else if(bt_state.state == PLUGIN_INITIALIZED)
    {
        DBG("Not connected : No update");
        return -EINVAL;
    }

    else if(bt_state.state == PLUGIN_CONNECTED)
    {
        DBG("Proceed with disconnection : No update \n");
        /* Make a copy of the network stucture. To be used when connection status reply arrives */
        bt_network_backup = network;
        DBG("network %p", network);

        /* Construct the message for the connect method call */
        /* Convert the BDADDR and UUID to the actual required by the DBUS call */
    }

    for(inc =0;inc<BT_MAX_PAN_DEVICES;inc++)
    {
        /* check for the path */
        if(devlist[inc].isvalid && (strcmp(devlist[inc].device_path,path)==0))
        {
            char *btaddrptr = (char*)&devlist[inc].bt_addr;
            DBG("Path found in local array = %s", devlist[inc].device_path);
            DBG("Path sent for disconnection  = %s", path);
            DBG("match found, capture the BDADDR after %u iterations",inc);
            IN_bt_addr = encap_current_bt_addr(btaddrptr);
            break;
        }
    }

    if(inc <BT_MAX_PAN_DEVICES)
    {
        if(!bluetooth_manager_call_disconnect_sync(btmgr_proxy_g,IN_bt_addr,PAN_NAP_PROFILE_UUID,NULL,&error))
        {
            /* There was an error processing the Address */
            bt_process_dbus_error(error);
        }
        g_variant_unref (IN_bt_addr);

        bt_state.state = PLUGIN_DISCONNECTING;

        connman_network_ref(network);

        connman_network_set_associating(network, FALSE);

        return -EINPROGRESS;
    }
    else
    {
        DBG("Max number of devices reached. Not disconnecting.");
        return -EINVAL;
    }
}

static struct connman_network_driver pan_driver = {
    .name		= "bluetooth-pan",
    .type		= CONNMAN_NETWORK_TYPE_BLUETOOTH_PAN,
    .probe		= pan_probe,
    .remove		= pan_remove,
    .connect	= pan_connect,
    .disconnect	= pan_disconnect,
};

/* Adds the device identified with the PAN-NAP service to the COnnman network */
/* Convert the BDADDR into the 12 byte hexadecimal format with ":" seperation */
/* Represent the BDADDR in the 48-bit hexadecimal notation with ":" as seperator between words 8*/
/*
/* maintain an array of corresponding bd_addrs and the paths generated */
static void add_new_network(const char* btaddr, const char* name)
{
    char *path,*bd_addr_str;
    struct connman_device *device;
    struct connman_network *network;
    DBusMessage *reply;
    DBusMessageIter uuids;
    const char *parent = NULL,address[18];
    struct ether_addr addr;
    char ident[13];
    int inc=0;
    /* pre-check : check the network is already registered in our list */
    for(inc=0;inc<BT_MAX_PAN_DEVICES;inc++)
    {
        if((devlist[inc].isvalid == 1) && memcmp(devlist[inc].bt_addr,btaddr,BTMGR_BT_ADDR_LEN)==0)
        {
            break;
        }
    }
    if(inc != BT_MAX_PAN_DEVICES)
    {
        DBG(" Device is already in the list, return");
        return;
    }

    /* Step 1 : Create the path for the device added : this is a virtual path and is really not the place where the object is installed.*/
    /* Example: */
    /* /com/contiautomotive/Bluetooth/BtObject/ABCDEF10 */
    bd_addr_str = malloc((BTMGR_BT_ADDR_LEN*2)+1);
    if(bd_addr_str)
    {
        memset(bd_addr_str, 0, sizeof(bd_addr_str));
        sprintf(bd_addr_str , "%02X%02X%02X%02X%02X%02X",
            btaddr[0],
            btaddr[1],
            btaddr[2],
            btaddr[3],
            btaddr[4],
            btaddr[5]);
    }
    else
    {
        return;
    }
    path = malloc(strlen(btobjectpath)+1+BTMGR_BT_ADDR_LEN*2+1);
    if(path)
    {
        memset(path, 0, sizeof(path));
        sprintf(path,"%s%s%s",btobjectpath,"/",bd_addr_str);
    }
    else
    {
        if(bd_addr_str) free(bd_addr_str);
        return;
    }

    // copy the path and BDADDR to the local structure for future cross-reference.
    for(inc=0;inc<BT_MAX_PAN_DEVICES;inc++)
    {
        if(devlist[inc].isvalid == 0)
        {
            /* this location is not occupied. */
            devlist[inc].device_path = strdup(path);
            memcpy(devlist[inc].bt_addr,btaddr,BTMGR_BT_ADDR_LEN);
            devlist[inc].isvalid = 1;
            DBG(" add_new_network: Device successfully added to local device list at position %d",inc);
            DBG(" add_new_network: Device path is %s",devlist[inc].device_path);
            DBG(" add_new_network: Device address print");
            print_bt_addr(devlist[inc].bt_addr);
            break;
        }
    }
    if(inc == BT_MAX_PAN_DEVICES)
    {
        DBG(" MAX Devices reached: Cannot add anymore devices");
        if(path) free(path);
        if(bd_addr_str) free(bd_addr_str);
        return;
    }
    else
    {
        /* Step 1: Check whether any device with the name appears in the bluetooth_devices list */
        device = g_hash_table_lookup(bluetooth_devices, btobjectpath);
        if (device == NULL)
        {
            DBG("There is no such device as the %s",btobjectpath);
            if(path) free(path);
            if(bd_addr_str) free(bd_addr_str);
            return;
        }
        /* Step 2: Convert the BDADDR to a ethernet address, spaced by : */
        if (devlist[inc].bt_addr == NULL)
        {
            DBG("Bluetooth Address not specified");
            if(path) free(path);
            if(bd_addr_str) free(bd_addr_str);
            return;
        }

        /* Step 3: Convert the Ethernet address to BDADDR to a ethernet address, spaced by : */
        DBG(" Convert the badaddr to a ethernet address");
        bdaddrtostring(btaddr,address);
        DBG("Ethernet type adress : %s",address);

        /* Step 4: Convert the Ethernet address to network address: */
        DBG(" Convert the address to a network ");
        ether_aton_r(address, &addr);

        /* Step 5: Convert the network address to address as recognized by Connman: */
        snprintf(ident, 13, "%02x%02x%02x%02x%02x%02x",
                            addr.ether_addr_octet[0],
                            addr.ether_addr_octet[1],
                            addr.ether_addr_octet[2],
                            addr.ether_addr_octet[3],
                            addr.ether_addr_octet[4],
                            addr.ether_addr_octet[5]);

        DBG(" Check whether the network is present in the respective adapter ");
        network = connman_device_get_network(device, ident);
        if (network != NULL)
        {
            DBG("add_new_network : network is already present");
            if(path) free(path);
            if(bd_addr_str) free(bd_addr_str);
            return;
        }
        DBG(" Device is a new network. Add it in the adapter");
        network = connman_network_create(ident,CONNMAN_NETWORK_TYPE_BLUETOOTH_PAN);
        if (network == NULL)
        {
            DBG("add_new_network : create network returned a failure");
            if(path) free(path);
            if(bd_addr_str) free(bd_addr_str);
            return;
        }
        if(memcmp(devlist[inc].bt_addr,btaddr,BTMGR_BT_ADDR_LEN)==0)
        {
            DBG(" adding network !");
            devlist[inc].network = network;
        }
        DBG(" Set the path for the network = %s",path);
        connman_network_set_string(network, "Path", path);

        DBG(" Set the name for the network = %s",name);
        connman_network_set_name(network, name);

        DBG(" Add the network to the device");

        connman_device_add_network(device, network);

        DBG(" Add the device to the network set group");
        connman_network_set_group(network, ident);

        DBG(" Add the network to the bluetooth networks");
        g_hash_table_replace(bluetooth_networks, g_strdup(path), network);
    }
    if(path) free(path);
    if(bd_addr_str) free(bd_addr_str);
}


static void check_pending_networks(const char *adapter)
{
    GSList *networks, *list;

    networks = g_hash_table_lookup(pending_networks, adapter);
    if (networks == NULL)
        return;

    for (list = networks; list != NULL; list = list->next) {
        char *path = list->data;

        add_network(path);
    }

    g_hash_table_remove(pending_networks, adapter);
}

/* handler for bt_svc_status RESP_OFF */
static gboolean adapter_off(void)
{
    const char *path = btobjectpath;
    struct connman_device *device;
    DBusMessageIter iter, value;
    const char *key;

    DBG("path %s", path);
    DBG("Check whether a device exists with similar path name");

    device = g_hash_table_lookup(bluetooth_devices, path);

    if (device == NULL)
        {
            DBG("No such device in list ");
            return FALSE;
        }
    DBG("Device is matched :setting the powered option");
    connman_device_set_powered(device, FALSE);
        remove_device_networks(device);

        memset(devlist,0,sizeof(devlist));
        memset(sysDevList,0,sizeof(sysDevList));
        memset(services_discovered_bt_addr,0,sizeof(services_discovered_bt_addr));

    bt_state.state = PLUGIN_POWEROFF;
    return TRUE;
}

static gboolean device_removed(const char* device_addr)
{
    /* Step 1: Check if this device exists in the PAN device list  */
    /* Step 2: Get the network path and remove from the hash table */
    const char *network_path;
    struct connman_network *network;
    struct connman_device *device;
    int i;
    DBG("Check if the removed device is a PAN supported device");
    for(i=0;i< BT_MAX_PAN_DEVICES;i++)
    {
        print_bt_addr(device_addr);
        if((devlist[i].isvalid == TRUE) &&(memcmp(device_addr,devlist[i].bt_addr,BTMGR_BT_ADDR_LEN)==0))
        {
            DBG(" The removed device was PAN device, remove it from our network list");
            DBG("the network path = %s",devlist[i].device_path);
            DBG(" Check if the network path exists in the networks list");
            network = g_hash_table_lookup(bluetooth_networks, devlist[i].device_path);
            if (network == NULL)
            {
                DBG("No such device is the bluetooth network list : ");
                return FALSE;
            }
            else
            {
                DBG("The network was found in the bluetooth networks list = %p ",network);
                DBG("Check if the network is registered with the connman list");
                device = connman_network_get_device(network);
                if (device == NULL)
                {
                    DBG(" No device for the network =%p",network);
                    return TRUE;
                }
                else
                {
                    DBG("The network was found in the bluetooth networks list:& the device it was registerd at = %p ",device);
                    DBG("proceed to remove the network from the bluetooth network list");
                    g_hash_table_remove(bluetooth_networks, devlist[i].device_path);
                    devlist[i].isvalid=FALSE;
                    break;
               }
            }
        }
        else
        {
            DBG("Device address is not matched with the removed device, continue...");
        }
    }
    if(i==BT_MAX_PAN_DEVICES)
    {
        DBG("No device was removed !");
    }
    return TRUE;
}
static void remove_device_networks(struct connman_device *device)
{
    GHashTableIter iter;
    gpointer key, value;
    GSList *key_list = NULL;
    GSList *list;

        DBG("");
    if (bluetooth_networks == NULL)
        return;

    g_hash_table_iter_init(&iter, bluetooth_networks);

    while (g_hash_table_iter_next(&iter, &key, &value) == TRUE) {
        struct connman_network *network = value;

        if (connman_network_get_device(network) != device)
            continue;

        key_list = g_slist_prepend(key_list, key);
    }

    for (list = key_list; list != NULL; list = list->next) {
        const char *network_path = list->data;

        g_hash_table_remove(bluetooth_networks, network_path);
    }

    g_slist_free(key_list);
}

static void add_pending_networks(const char *adapter, DBusMessageIter *array)
{
    DBusMessageIter value;
    GSList *list = NULL;

    if (dbus_message_iter_get_arg_type(array) != DBUS_TYPE_ARRAY)
        return;

    dbus_message_iter_recurse(array, &value);

    while (dbus_message_iter_get_arg_type(&value) == DBUS_TYPE_OBJECT_PATH) {
        const char *path;

        dbus_message_iter_get_basic(&value, &path);

        list = g_slist_prepend(list, g_strdup(path));

        dbus_message_iter_next(&value);
    }

    if (list == NULL)
        return;

    g_hash_table_replace(pending_networks, g_strdup(adapter), list);
}

static void add_adapter(void)
{
    char *path = btobjectpath;
    struct connman_device *device;
    DBusMessage *reply;
    DBusMessageIter networks;
    const char address[18];
    char name[BTMGR_BT_NAME_BUF_SIZE];
    bool powered = false, scanning = false;
    struct ether_addr addr;
    char ident[13];
    GError *error = NULL;
    DBG("path %s", path);

    print_bt_addr(host_btaddr);
    if(memcmp(host_btaddr,null_bdaddr,BTMGR_BT_ADDR_LEN)==0)
    {
        DBG("Improper BDADDR");
            goto done;
    }
    DBG("Host Name =%s",host_name);
    if(strcmp(host_name,null_name)==0)
    {
        DBG("Improper Host Name");
        goto done;
    }

    bdaddrtostring(&host_btaddr,address);
    DBG("The address after conversion to a string is %s", address);
    powered = true;
    scanning = false;
    strcpy(name,host_name);

    DBG("Check the hash table for the existing device");
    device = g_hash_table_lookup(bluetooth_devices, path);
    if (device != NULL)
    {
        DBG("There is already such a device, existing, just update");
        goto update;
    }
    DBG("Device to be added for the first time");
    DBG("Convert ethernet address to network address");
    ether_aton_r(address, &addr);
    DBG("Converted ethernet address to network address");

    DBG("Create a ident address from the network address");
    snprintf(ident, 13, "%02x%02x%02x%02x%02x%02x",
                        addr.ether_addr_octet[0],
                        addr.ether_addr_octet[1],
                        addr.ether_addr_octet[2],
                        addr.ether_addr_octet[3],
                        addr.ether_addr_octet[4],
                        addr.ether_addr_octet[5]);
    DBG("Create Connman device");

    device = connman_device_create(ident, CONNMAN_DEVICE_TYPE_BLUETOOTH);
    if (device == NULL)
        goto done;

    DBG("Device Created, add to hash table");
    g_hash_table_insert(bluetooth_devices, g_strdup(path), device);

    DBG("Set the ident for the device");
    connman_device_set_ident(device, ident);

    DBG("Set the device path");
    connman_device_set_string(device, "Path", path);

    if (connman_device_register(device) < 0) {
        DBG("Unable to register the device");
        connman_device_unref(device);
        g_hash_table_remove(bluetooth_devices, path);
        goto done;
    }

update:
    DBG("Device registered ; update the address");
    connman_device_set_string(device, "Address", address);
    DBG("Device registered ; update the name");
    connman_device_set_string(device, "Name", name);
    DBG("Device registered ; update the path");
    connman_device_set_string(device, "Path", path);

    DBG("Device registered ; Set the powered and scanning properties");
    connman_device_set_powered(device, powered);
    connman_device_set_scanning(device, __connman_device_get_service_type(device), scanning);
    bt_state.state= PLUGIN_INITIALIZED;
    if (powered == true)
        {
            GVariant *device_list;
            initial_network_check = true;
            DBG("initial_network_check is TRUE");
            DBG("Device powered up : get the devices associated");
            if(!bluetooth_manager_call_get_device_list_sync(btmgr_proxy_g, &device_list, NULL, &error))
            {
                 /* There was an error processing the name */
                 bt_process_dbus_error(error);
            }
            else
            {
                TrustedDeviceListHandler(btmgr_proxy_g, device_list);
            }
        }
    else
        {
            remove_device_networks(device);
            add_pending_networks(path, &networks);
        }
    return;

done:
    DBG(" Failed to write adapter properties :No BDADDRESS/NAME loaded ");
    return;
}

int bdaddrtostring(const char *bdaddr, char *str)
{
    return sprintf(str, "%2.2X:%2.2X:%2.2X:%2.2X:%2.2X:%2.2X",bdaddr[5], bdaddr[4], bdaddr[3], bdaddr[2], bdaddr[1], bdaddr[0]);
}

int bdaddrtostring_2(const char *bdaddr, char *str)
{
    return sprintf(str, "%2.2X:%2.2X:%2.2X:%2.2X:%2.2X:%2.2X%x",bdaddr[5], bdaddr[4], bdaddr[3], bdaddr[2], bdaddr[1], bdaddr[0],0x00);
}

static void remove_adapter(const char *path)
{
    DBG("path %s", path);

    g_hash_table_remove(bluetooth_devices, path);
    g_hash_table_remove(pending_networks, path);
}

static gboolean adapter_removed(void)
{
    const char *path = btobjectpath;

    remove_adapter(path);
    return TRUE;
}
static void unregister_device(gpointer data)
{
    struct connman_device *device = data;

    DBG("");

    remove_device_networks(device);

    connman_device_unregister(device);
    connman_device_unref(device);
}

static void remove_network(gpointer data)
{
    struct connman_network *network = data;
    struct connman_device *device;

    DBG("network %p", network);

    device = connman_network_get_device(network);
    if (device != NULL)
        connman_device_remove_network(device, network);

    connman_network_unref(network);
}

static void remove_pending_networks(gpointer data)
{
    GSList *list = data;

    g_slist_free_full(list, g_free);
}

static int bluetooth_probe(struct connman_device *device)
{
    GHashTableIter iter;
    gpointer key, value;
    DBG("Bluetooth device driver:  Bluetooth_Probe ");
    DBG("device %p", device);

    if (bluetooth_devices == NULL)
        return -ENOTSUP;

    g_hash_table_iter_init(&iter, bluetooth_devices);
    DBG("Bluetooth Probe:  Initialized the Hash Table iterator");

    while (g_hash_table_iter_next(&iter, &key, &value) == TRUE)
    {
        struct connman_device *device_pan = value;
        DBG("Bluetooth Probe:  Iterating through the Ghash table and finding the key & value pair");
        if (device == device_pan)
        {
            DBG("Bluetooth Probe:  The corresponding device was found in bluetooth devices");
            return 0;
        }
    }
    DBG("Bluetooth Probe:  Unable to find device in bluetooth devices");
    return -ENOTSUP;
}

static void bluetooth_remove(struct connman_device *device)
{
    DBG("device %p", device);
}
static int bluetooth_enable(struct connman_device *device)
{
    GError *error = NULL;
    const char *path = connman_device_get_string(device, "Path");

    DBG("device %p", device);
    if(!bluetooth_manager_call_activate_service_sync(btmgr_proxy_g, PAN_NAP_PROFILE_UUID, NULL, &error))
    {
     /* There was an error processing the Address */
     bt_process_dbus_error(error);
    }

    return 0;
}

static int bluetooth_disable(struct connman_device *device)
{
    GError *error = NULL;
    const char *path = connman_device_get_string(device, "Path");

    DBG("device %p", device);
    if(!bluetooth_manager_call_deactivate_service_sync(btmgr_proxy_g, PAN_NAP_PROFILE_UUID, NULL, &error))
    {
     /* There was an error processing the Address */
     bt_process_dbus_error(error);
    }
    return 0;
}

static struct connman_device_driver bluetooth_driver = {
    .name		= "bluetooth",
    .type		= CONNMAN_DEVICE_TYPE_BLUETOOTH,
    .probe		= bluetooth_probe,
    .remove		= bluetooth_remove,
    .enable		= bluetooth_enable,
    .disable	= bluetooth_disable,
};

static int tech_probe(struct connman_technology *technology)
{
    return 0;
}

static void tech_remove(struct connman_technology *technology)
{
    DBG("");
}

static void server_register_reply(DBusPendingCall *call, void *user_data)
{
    struct connman_technology *technology = user_data;
    DBusError error;
    DBusMessage *reply;

    DBG("");

    reply = dbus_pending_call_steal_reply(call);

    dbus_error_init(&error);

    if (dbus_set_error_from_message(&error, reply) == TRUE) {
        connman_error("%s", error.message);
        dbus_error_free(&error);
        dbus_message_unref(reply);
        dbus_pending_call_unref(call);
        return;
    }

    dbus_message_unref(reply);
    dbus_pending_call_unref(call);

    connman_technology_tethering_notify(technology, TRUE);
}

static void server_unregister_reply(DBusPendingCall *call, void *user_data)
{
    struct connman_technology *technology = user_data;
    DBusError error;
    DBusMessage *reply;

    DBG("");

    reply = dbus_pending_call_steal_reply(call);

    dbus_error_init(&error);

    if (dbus_set_error_from_message(&error, reply) == TRUE) {
        connman_error("%s", error.message);
        dbus_error_free(&error);
        dbus_message_unref(reply);
        dbus_pending_call_unref(call);
        return;
    }

    dbus_message_unref(reply);
    dbus_pending_call_unref(call);

    connman_technology_tethering_notify(technology, FALSE);
}


static void server_register(const char *path, const char *uuid,
                struct connman_technology *technology,
                const char *bridge, bool enabled)
{
    DBusMessage *message;
    DBusPendingCall *call;
    char *command;
    DBG("");
    DBG("path %s enabled %d", path, enabled);
    /* TODO: The code needs to be added for activating NAP server  for the specific adapter*/
#if 0
    command = enabled ? REGISTER : UNREGISTER;

    message = dbus_message_new_method_call(BLUEZ_SERVICE, path,
                    BLUEZ_NETWORK_SERVER, command);
    if (message == NULL)
        return;

    dbus_message_set_auto_start(message, FALSE);

    dbus_message_append_args(message, DBUS_TYPE_STRING, &uuid,
                            DBUS_TYPE_INVALID);

    if (enabled == TRUE)
        dbus_message_append_args(message, DBUS_TYPE_STRING, &bridge,
                            DBUS_TYPE_INVALID);

    if (dbus_connection_send_with_reply(connection, message,
                        &call, TIMEOUT) == FALSE) {
        connman_error("Failed to enable PAN server");
        dbus_message_unref(message);
        return;
    }

    if (call == NULL) {
        connman_error("D-Bus connection not available");
        dbus_message_unref(message);
        return;
    }

    if (enabled == TRUE)
        dbus_pending_call_set_notify(call, server_register_reply,
                        technology, NULL);
    else
        dbus_pending_call_set_notify(call, server_unregister_reply,
                        technology, NULL);

    dbus_message_unref(message);
#endif
}

struct tethering_info {
    struct connman_technology *technology;
    const char *bridge;
};

static void enable_nap(gpointer key, gpointer value, gpointer user_data)
{
    DBG("do nothing");
#if 0
    struct tethering_info *info = user_data;
    struct connman_device *device = value;
    const char *path;



    path = connman_device_get_string(device, "Path");

    server_register(path, "nap", info->technology, info->bridge, TRUE);
#endif
}

static void disable_nap(gpointer key, gpointer value, gpointer user_data)
{
    DBG("do nothing");
#if 0
    struct tethering_info *info = user_data;
    struct connman_device *device = value;
    const char *path;

    DBG("");

    path = connman_device_get_string(device, "Path");

    server_register(path, "nap", info->technology, info->bridge, FALSE);
#endif
}

static int tech_set_tethering(struct connman_technology *technology,
                const char *identifier, const char *passphrase,
                const char *bridge, bool enabled)
{

    struct tethering_info info = {
        .technology	= technology,
        .bridge		= bridge,
    };

    DBG("bridge %s", bridge);

    if (enabled)
        g_hash_table_foreach(bluetooth_devices, enable_nap, &info);
    else
        g_hash_table_foreach(bluetooth_devices, disable_nap, &info);
    DBG("Set Tethering called ");
    return 0;
}

static struct connman_technology_driver tech_driver = {
    .name		= "bluetooth",
    .type		= CONNMAN_SERVICE_TYPE_BLUETOOTH,
    .probe		= tech_probe,
    .remove		= tech_remove,
    .set_tethering	= tech_set_tethering,
};

/**********************************************************************/
/*********************** GENERIC-DBUS-WRAPPERS ************************/
/**********************************************************************/

void TrustedDeviceListHandler(BluetoothManager *proxy, GVariant* payload)
{
    DevStatusPayload dev_info[BTMGR_DEVICE_LIST_SIZE];
    int i=0, j, k, l, bdaddr_match=0,services_bdaddr_match =0;
    GVariantIter *iter;
    GVariant *v;
    guint u;
    DBG ("Receive Trusted Device List");
    /* come here for 4 reasons */
    /* 1. when the adapter is switched ON RESP_READY */
    /* 2. When a new device is paired */
    /* 3. When a device is moved or removed */
    /* 4. Check for services added */

    g_variant_get (payload, "a(sayayauuuuuuuu)", &iter);
    while (g_variant_iter_loop (iter, "@(sayayauuuuuuuu)", &v))
    {
        GVariantIter *iter1;
        gchar *name;
        GVariant *tmp = g_variant_get_child_value(v, 0);
        g_variant_get(tmp, "&s", &name);
        _utf8_strncpy(dev_info[i].dev_name, name, BTMGR_BT_NAME_LEN, BTMGR_BT_NAME_BUF_SIZE);
        g_variant_unref(tmp);
        memcpy(sysDevList[i].dev_name, dev_info[i].dev_name, BTMGR_BT_NAME_BUF_SIZE);

        /* Copy each Bluetooth address byte by byte */
        DBG ("TrustedDeviceListHandler : Retrive the Bluetooth address of the device[%d] %s", i, dev_info[i].dev_name);
        tmp = g_variant_get_child_value(v, 1);
        g_variant_get (tmp, "ay", &iter1);
        j = 0;
        while (g_variant_iter_loop (iter1, "y", &dev_info[i].bt_addr[j]))
        {
            sysDevList[i].bt_addr[j] = dev_info[i].bt_addr[j];
            DBG("%02x", dev_info[i].bt_addr[j]);
            j++;
            if (j == BTMGR_BT_ADDR_LEN)
            break;
        }
        g_variant_iter_free (iter1);
        g_variant_unref(tmp);

        /* check if this is due to a initial network check or due to a paired device getting added */
        if(new_paired == TRUE)
        {
            DBG("Check if the Bluetooth address matches the newly paired device address");
            print_bt_addr(new_paired_bt_addr);
            /* Check if the Bluetooth address matches the newly paired device address */
            if(memcmp(sysDevList[i].bt_addr, new_paired_bt_addr, BTMGR_BT_ADDR_LEN)==0)
            {
          DBG ("TrustedDeviceListHandler : Bluetooth Address matches with the device which was just paired");
          bdaddr_match = 1;
            }
        }
        if(services_discovered == TRUE)
        {
            DBG("Check if the Bluetooth address matches the newly service discovered device");
            print_bt_addr(services_discovered_bt_addr);
            /* Check if the Bluetooth address matches the newly paired device address */
            if(memcmp(sysDevList[i].bt_addr, services_discovered_bt_addr, BTMGR_BT_ADDR_LEN)==0)
            {
          DBG ("TrustedDeviceListHandler : Bluetooth Address matches the newly service discovered device");
          services_bdaddr_match = 1;
            }
        }
        if(initial_network_check == TRUE)
        {
         DBG("Doing an inital check of the networks(devices) present in the device list");
        }


        tmp = g_variant_get_child_value(v, 2);
        g_variant_get (tmp, "ay", &iter1);
        k = 0;
        while (g_variant_iter_loop (iter1, "y", &dev_info[i].dev_class[k]))
        {
            sysDevList[i].dev_class[k] = dev_info[i].dev_class[k];
            k++;
            if (k == BTMGR_COD_LEN)
            break;
        }
        g_variant_iter_free (iter1);
        g_variant_unref(tmp);


        tmp = g_variant_get_child_value(v, 3);
        g_variant_get (tmp, "au", &iter1);
        l = 0;
        while (g_variant_iter_loop (iter1, "u", &dev_info[i].services[l]))
        {
            sysDevList[i].services[l] = dev_info[i].services[l];
            if(sysDevList[i].services[l] == PAN_NAP_PROFILE_UUID)
                {
                    // this network(device) needs to be registered with the connman
                    DBG("Add device to the Connman service list: initial network check = %d ", initial_network_check);
                    if((bdaddr_match ==1 && new_paired==TRUE) ||initial_network_check || (services_bdaddr_match == 1 && services_discovered == TRUE))
                    {
                   DBG ("TrustedDeviceListHandler : Bluetooth Address was a match : the device also supports PAN-NAP role");
                   char *bdaddr_ptr = (char*)&sysDevList[i].bt_addr;
                   char *name_ptr = (char*)&sysDevList[i].dev_name;
                        DBG ("TrustedDeviceListHandler : BT Device Name is : %s",name_ptr);
                        DBG ("TrustedDeviceListHandler : the Bluetooth Address is :");
                        print_bt_addr(bdaddr_ptr);
                        DBG ("TrustedDeviceListHandler : Add this device to the COnnman network list");
                        add_new_network(bdaddr_ptr,name_ptr);
                        bdaddr_match =0;
                        if(new_paired == TRUE)
                        {
                            new_paired = FALSE;
                            /* done with adding the new device information about NAP profile UUID */
                            DBG("Added the new paired devices' PAN-NAP support information ");
                            break;
                        }
                        if(services_discovered == TRUE)
                        {
                            services_discovered = FALSE;
                            DBG("Added the new paired devices' PAN-NAP support information ");
                            break;
                        }
                    }
                }
            l++;
        }
        g_variant_iter_free (iter1);
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 4);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.handsfree = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 5);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.audio_video = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 6);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.spp = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 7);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.pbap = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 8);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.opp = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 9);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.dun = u?1:0;
        g_variant_unref(tmp);

        tmp = g_variant_get_child_value(v, 10);
        g_variant_get(tmp, "u", &u);
        sysDevList[i].service_conn_status.pan = u?1:0;
        g_variant_unref(tmp);

        i++;
    }
    g_variant_iter_free (iter);

    if(i ==0)
    {
       DBG("Device list is empty");
        if(check_device_removed== TRUE)
        {
        /*  A Device was removed, since the dev list is empty, identify whether the device exists in our list and un-register and remove it. */
         DBG("Removing the device");
        device_removed(removed_bdaddr);
        check_device_removed = FALSE;
        }
    }
    else
    {
        DBG("Device list is NOT empty");
    }

    DBG("Done with Initial network check ");
    initial_network_check =FALSE;
    if(new_paired==TRUE)
    {
      DBG("No New Paired device was found matching the BDADDR passed by");
        new_paired=FALSE;
    }
    if(services_discovered==TRUE)
    {
      DBG("No services were discovered with the BDADDR provided");
        services_discovered=FALSE;
    }

    if(check_device_removed)
    {
        DBG(" Got the whole device list");
       DBG(" Check if the removed address exists in the list,  if it doesnt exists the device has been removed and not moved ");
       for(i=0; i<BTMGR_DEVICE_LIST_SIZE ;i++)
       {
          DBG("Removed/Position changed BDADDR");
          print_bt_addr(removed_bdaddr);
          DBG("Current Device in the list");
          print_bt_addr(sysDevList[i].bt_addr);
          /* Check if the Bluetooth address matches the newly paired device address */
          if(memcmp(sysDevList[i].bt_addr, removed_bdaddr, BTMGR_BT_ADDR_LEN)==0)
          {
              DBG ("TrustedDeviceListHandler : device address matched, so the device is just moved ..whew!!!");
              check_device_removed = FALSE;
              break;
          }
       }
       if(i==BTMGR_DEVICE_LIST_SIZE)
       {
           DBG("Device is removed from the list, since it doesnt exists in the device list");
           DBG("Initiate the procedure for removal");
           device_removed(removed_bdaddr);
           check_device_removed = FALSE;
       }
    }
}

static void decode_gValueArray_uayu(GVariant* payload, guint* u1, guint8* ay, size_t size, guint* u3)
{
    int i = 0;
    GVariantIter *iter;
    GVariant *tmp = g_variant_get_child_value(payload, 0);
    g_variant_get(tmp, "u", u1);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 1);
    g_variant_get (tmp, "ay", &iter);
    while (g_variant_iter_loop (iter, "y", &ay[i]))
    {
        i++;
        if (i == size)
        break;
    }
    g_variant_iter_free (iter);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 2);
    g_variant_get(tmp, "u", u3);
    g_variant_unref(tmp);
}

static void decode_gValueArray_uub(GVariant* payload, guint* u1, guint* u2, gboolean* b)
{
    int i = 0;
       GVariantIter *iter;
    GVariant *tmp = g_variant_get_child_value(payload, 0);
    g_variant_get(tmp, "u", u1);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 1);
    g_variant_get(tmp, "u", u2);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 2);
    g_variant_get(tmp, "b", b);
    g_variant_unref(tmp);
}

char* convert_services(BTMGR_SERVICE_TYPE service)
{
    switch (service)
    {
        case SPP_PROFILE_UUID:
            client_sys[SPP_SERVICE].services = service;
            return "SERIAL_PORT";
        case AUDIO_SOURCE_UUID:
            client_sys[A2DP_SERVICE].services = service;
            return "AUDIO_SOURCE";
        case HFG_PROFILE_UUID:
            client_sys[HFP_SERVICE].services =service;
            return "HANDS_FREE_AUDIO";
        case OBEX_OBJECT_PUSH_SERVICE_UUID:
            return "OBJECT_PUSH";
        case DUN_PROFILE_UUID:
            client_sys[DUN_SERVICE].services = service;
                 return "DIAL_UP_NETWORKING";
    case PAN_PANU_PROFILE_UUID:
            client_sys[PAN_SERVICE].services = service;
                 return "PAN_PANU";
        case PAN_NAP_PROFILE_UUID:
            client_sys[PAN_SERVICE].services = service;
                 return "PAN_NAP";
        case PAN_GN_PROFILE_UUID:
            client_sys[PAN_SERVICE].services = service;
                 return "PAN_GN";
    case AV_REMOTE_CONTROL_TARGET_UUID:
       client_sys[A2DP_SERVICE].services = service;
                 return "AV_REMOTE_CONTROL";
    case OBEX_PBA_SERVER_PROFILE_UUID:
       client_sys[SPP_SERVICE].services = service;
                 return "OBEX_PBA_SERVER";
        case GENERIC_SERVICE:
            return "GENERIC_SERVICE";
        case IGNORE_SERVICE:
            return "IGNORE_SERVICE";
        default:
            return " ";
    }
}

char* convert_conn_status(guint conn_status)
{
    switch (conn_status)
    {
        case CONNECT_ERROR:
            return "CONNECT_ERROR";
        case CONNECTED:
            return "CONNECTED";
        case CONNECTING:
            return "CONNECTING";
        case DISCONNECTED:
            return "DISCONNECTED";
        case CONNECTION_LOST:
            return "CONNECTION_LOST";
        case DISCONNECTING:
            return "DISCONNECTING";
        default:
            return "UNKNOWN_STATUS";
    }
}


char* convert_status(BTMGR_RESP_STATUS status)
{
    switch (status)
    {
        case RESP_SUCCESS:
            return "RESP_SUCCESS";
        case RESP_FAILURE:
            return "RESP_FAILURE";
        case RESP_TIMEOUT:
            return "RESP_TIMEOUT";
        case RESP_SEARCH_CANCELING:
            return "RESP_SEARCH_CANCELING";
        case RESP_DEVICE_SEARCH_ONGOING:
            return "RESP_DEVICE_SEARCH_ONGOING";
        case RESP_SERVICE_SEARCH_ONGOING:
            return "RESP_SERVICE_SEARCH_ONGOING";
        case RESP_SEARCH_FAILED:
            return "RESP_SEARCH_FAILED";
        case RESP_SEARCH_FINISHED:
            return "RESP_SEARCH_FINISHED";
        case RESP_PASSKEY_INVALID:
            return "RESP_PASSKEY_INVALID";
        case RESP_PASSKEY_REQUESTED:
            return "RESP_PASSKEY_REQUESTED";
        case RESP_ALREADY_PAIRED:
            return "RESP_ALREADY_PAIRED";
        case RESP_PAIRING_ONGOING:
            return "RESP_PAIRING_ONGOING";
        case RESP_PAIRING_FAILED:
            return "RESP_PAIRING_FAILED";
        case RESP_PAIRING_FINISHED:
            return "RESP_PAIRING_FINISHED";
        case RESP_ALREADY_CONNECTED:
            return "RESP_ALREADY_CONNECTED";
        case RESP_SERVICE_NOT_SUPPORTED:
            return "RESP_SERVICE_NOT_SUPPORTED";
        case RESP_MAX_DEVICES_ACHIEVED:
            return "RESP_MAX_DEVICES_ACHIEVED";
        case RESP_CONNECTION_REJECTED:
            return "RESP_CONNECTION_REJECTED";
        case RESP_CONNECTING:
            return "RESP_CONNECTING";
        case RESP_CONNECT_FINISHED:
            return "RESP_CONNECT_FINISHED";
        case RESP_CONNECT_FAILED:
            return "RESP_CONNECT_FAILED";
        case RESP_DISCONNECTING:
            return "RESP_DISCONNECTING";
        case RESP_DISCONNECT_FAILED:
            return "RESP_DISCONNECT_FAILED";
        case RESP_DISCONNECTED:
            return "RESP_DISCONNECTED";
        case RESP_RECONNECTING:
            return "RESP_RECONNECTING";
        case RESP_RECONNECT_FINISHED:
            return "RESP_RECONNECT_FINISHED";
        case RESP_RECONNECT_FAILED:
            return "RESP_RECONNECT_FAILED";
        case RESP_RECONNECT_EMPTY_DEV_LIST:
            return "RESP_RECONNECT_EMPTY_DEV_LIST";
        case RESP_LINK_LOSS_RECONNECTING:
            return "RESP_LINK_LOSS_RECONNECTING";
        case RESP_RECONNECTION_STOPPED:
            return "RESP_RECONNECTION_STOPPED";
        case RESP_PAGE_TIMEOUT:
            return "RESP_PAGE_TIMEOUT";
        case RESP_READY:
            return "RESP_READY";
        case RESP_SHUTDOWN:
            return "RESP_SHUTDOWN";
        case RESP_OFF:
            return "RESP_OFF";
        default:
            return "ERROR_STATUS";
    }
}


void BTConnectionStatusHandler(BluetoothManager *object, GVariant *payload)
{
    guint conn_status, service,i,inc;
    guint8 addr[BTMGR_BT_ADDR_LEN] = "";
    gboolean device_name_found = FALSE;
    char interface_name[18];
    struct connman_network *temp_network = NULL;

    DBG("Receive ConnectionStatus signal.\r\n ");
    decode_gValueArray_uayu(payload, &conn_status, addr, BTMGR_BT_ADDR_LEN, &service);

    for(i=0;i<BTMGR_DEVICE_LIST_SIZE;i++)
    {
        if(memcmp(sysDevList[i].bt_addr, addr, BTMGR_BT_ADDR_LEN) == 0)
        {
            device_name_found = TRUE;
            DBG("Device name:  %s\n",sysDevList[i].dev_name);
            break;
        }
    }

    if (!device_name_found)
    {
        DBG("Device name is not found \n");
        DBG("Connection status event from a device not in the trusted list");
    }

    for(inc=0;inc<BT_MAX_PAN_DEVICES;inc++)
    {
        if((devlist[inc].isvalid == 1) && memcmp(devlist[inc].bt_addr,addr,BTMGR_BT_ADDR_LEN)==0)
        {
            DBG("Device Found \n");
            temp_network = devlist[inc].network;
            break;
        }
    }
    print_bt_addr(addr);

    DBG("service=%s, conn_status=%s\r\n", convert_services((BTMGR_SERVICE_TYPE) service),  convert_conn_status(conn_status));

    /* Check if the connected service is PANU and BDADDR is the valid and if the service is really connected */
    DBG("bt_state = %d ", bt_state.state);
    if((bt_state.state == PLUGIN_CONNECTING) || (bt_state.state == PLUGIN_DISCONNECTED)||(bt_state.state== PLUGIN_INITIALIZED)||(bt_state.state== PLUGIN_CONNECT_ERROR))
    {
        if((service == PAN_NAP_PROFILE_UUID))
        {
            if(conn_status == CONNECTED || conn_status == CONNECT_ERROR)
            {
                memset(interface_name,0,sizeof(interface_name));
                          bdaddrtostring(addr,interface_name);
                strcpy(interface_name,"conti_pan");
                DBG("Interface name is = %s",interface_name);
                        DBG(" This reply might be for the connect request sent... checking \n");
                if(bt_network_backup)
                {
                    DBG("Backup network is not NULL !");
                    connect_method_response(bt_network_backup,interface_name,conn_status );
                }
                else
                {
                    DBG("Backup network is NULL, connection request from BTCM !");
                    connect_method_response(temp_network,interface_name,conn_status );
                }
                /* Clear the backed up network pointer, for next use */
                bt_network_backup = bt_network_backup; /* Keep a Backup */
            }
            else if(conn_status == DISCONNECTED)
            {
                DBG(" This reply might be for the disconnected request sent... checking ????? \n");
            }
        }
    }
    else if((bt_state.state == PLUGIN_DISCONNECTING)|| (bt_state.state == PLUGIN_CONNECTED))
    {
        if((service == PAN_NAP_PROFILE_UUID))
        {
            if((conn_status == DISCONNECTED) || (conn_status == CONNECT_ERROR) || (conn_status == CONNECTION_LOST))
            {
                memset(interface_name,0,sizeof(interface_name));
                bdaddrtostring(addr,interface_name);
                strcpy(interface_name,"conti_pan");
                DBG("Interface name is = %s",interface_name);
                DBG(" This reply might be for the connect request sent... checking \n");
                /*Need to pass the backed up network structure to the connect method response */
                if(bt_network_backup)
                {
                    DBG("Backup network is not NULL !");
                    disconnect_method_response(bt_network_backup,interface_name );
                }
                else
                {
                    DBG("Backup network is NULL, Disconnection request from BTCM or link loss !");
                    disconnect_method_response(temp_network,interface_name );
                }

                bt_state.state=PLUGIN_DISCONNECTED;
                /* Clear the backed up network pointer, for next use */
                bt_network_backup = NULL;
            }
            else if(conn_status == CONNECTED)
            {
                DBG(" This reply might be for the connected request sent... checking ????? \n");
            }
       }
    }
}
void BTAllDisconnectedHandler (BluetoothManager *object, guint arg_payload)
{
    char interface_name[18];

    DBG("BTAllDisconnectedHandler : All Disconnected signal recevied: ");
    /* Go back to the idle state */
    if((bt_state.state == PLUGIN_DISCONNECTING) || ((bt_state.state == CONNECTING))|| ((bt_state.state == PLUGIN_CONNECTED)))
    {
        bt_state.state=PLUGIN_DISCONNECTED;
        strcpy(interface_name,"conti_pan");
        DBG("Interface name is = %s",interface_name);
        DBG(" This reply might be for the connect request sent... checking \n");
        /*Need to pass the backed up network structure to the connect method response */
        if(bt_network_backup != NULL)
        {
            disconnect_method_response(bt_network_backup,interface_name );
        }
        else
        {
            DBG("the network path is a null");
        }
    }
}
void BTActivationStatusHandler(BluetoothManager *proxy, GVariant *payload)
{
    guint status, service;
    gboolean activated;
    DBG("Receive ACTIVATION_STATUS signal:::: ");
    decode_gValueArray_uub(payload, &status, &service, &activated);
    DBG("status=%s.\r\n", convert_status((BTMGR_RESP_STATUS) (status)));
    if ((BTMGR_RESP_STATUS)status == RESP_SUCCESS && (BTMGR_SERVICE_TYPE)service == PAN_NAP_PROFILE_UUID)
    {
        if (activated == TRUE && bt_chip_enabled == TRUE)
        {
        /* since the BT is swtched ON now, add the default properties into the connman network structure */
        DBG("Plugin Status is = %d",bt_state.state);
        /* Check if the plugin was UNinitialized, if not then can continue */
        if(bt_state.state == PLUGIN_UNINITIALIZED || bt_state.state == PLUGIN_POWEROFF)
        {
                unsigned char name, address;
                address = get_adapter_address(proxy);
                name = get_adapter_name(proxy);
                if(name && address)
                {
                    add_adapter();
                    DBG("add_adapter call completed");
                }
                else
                {
                    DBG("Add adapter failed since name and address is not resolved");
                }
        }
        else
        {
        DBG("Adpter already added");
        }
        }
        else if (activated == FALSE)
        {
        /* BT is switched OFF */
        adapter_off();
        DBG("adapter property changed call completed");
        }
    }
}
void BTSvcstatusHandler(BluetoothManager *proxy, guint payload)
{
    DBG("Receive BTSVC_STATUS signal:::: ");
    DBG("status=%s.\r\n", convert_status((BTMGR_RESP_STATUS) (payload)));
    switch ((BTMGR_RESP_STATUS) (payload))
    {
        case RESP_READY:
    {
            bt_chip_enabled = TRUE;
        /* since the BT is swtched ON now, add the default properties into the connman network structure */
        DBG("Plugin Status is = %d",bt_state.state);
        /* Check if the plugin was UNinitialized, if not then can continue */
        if(bt_state.state == PLUGIN_UNINITIALIZED || bt_state.state == PLUGIN_POWEROFF)
        {
                unsigned char name, address;
                address = get_adapter_address(proxy);
                name = get_adapter_name(proxy);
                if(name && address)
                {
                    add_adapter();
                    DBG("add_adapter call completed");
                }
                else
                {
                    DBG("Add adapter failed since name and address is not resolved");
                }
        }
        else
        {
        DBG(" Duplicate Signal RESP_READY");
        }
        break;
        }
        case RESP_SHUTDOWN:
        {
            bt_chip_enabled = FALSE;
            /* Stack is switched OFF, BT service is not running, wait for a RESP_READY to add the adapter again */
            adapter_removed();
            DBG("remove_adapter call completed");
            break;
        }
        case RESP_OFF:
        {
            bt_chip_enabled = FALSE;
            /* BT is switched OFF */
            adapter_off();
            DBG("adapter property changed call completed");
            break;
        }

        default:
        DBG("SOme other status\r\n = 0x%2x",(BTMGR_RESP_STATUS) (payload));
    }
}
static void decode_gValueArray_uay(GVariant* payload, guint* u, guint8* ay, size_t size)
{
    int i = 0;
    GVariantIter *iter;
    GVariant *tmp = g_variant_get_child_value(payload, 0);
    g_variant_get(tmp, "u", u);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 1);
    g_variant_get (tmp, "ay", &iter);
    while (g_variant_iter_loop (iter, "y", &ay[i]))
    {
        i++;
        if (i == size)
        break;
    }
    g_variant_iter_free (iter);
    g_variant_unref(tmp);
}
static void decode_gValueArray_uayayau(GVariant* payload, guint* u1, guint8* ay1, size_t size1, guint8* ay2, size_t size2, guint* au, size_t size3)
{
    int i = 0;
    GVariantIter *iter;
    GVariant *tmp = g_variant_get_child_value(payload, 0);
    g_variant_get(tmp, "u", u1);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 1);
    g_variant_get (tmp, "ay", &iter);
    while (g_variant_iter_loop (iter, "y", &ay1[i]))
    {
        i++;
        if (i == size1)
        break;
    }
    g_variant_iter_free (iter);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 2);
    g_variant_get (tmp, "ay", &iter);
    i = 0;
    while (g_variant_iter_loop (iter, "y", &ay2[i]))
    {
        i++;
        if (i == size2)
        break;
    }
    g_variant_iter_free (iter);
    g_variant_unref(tmp);

    tmp = g_variant_get_child_value(payload, 3);
    g_variant_get (tmp, "au", &iter);
    i = 0;
    while (g_variant_iter_loop (iter, "u", &au[i]))
    {
        i++;
        if (i == size3)
        break;
    }
    g_variant_iter_free (iter);
    g_variant_unref(tmp);
}
void BTPairingCompletedHandler(BluetoothManager *proxy, GVariant *payload)
{
    guint status;
    guint8 addr[BTMGR_BT_ADDR_LEN];
    GError *error = NULL;
    GVariant *device_list;
    DBG("Receive PairingCompleted signal");

    decode_gValueArray_uay(payload, &status, addr, BTMGR_BT_ADDR_LEN);


    DBG("BTPairingCompletedHandler : status=%s\r\n", convert_status((BTMGR_RESP_STATUS) status));

    memcpy(new_paired_bt_addr,addr,BTMGR_BT_ADDR_LEN);
    print_bt_addr(new_paired_bt_addr);

    new_paired = TRUE;
    /* New device is paired, need to check and add to network. */
    /* get the device list */
    /* store the address of the newly added device and check */
    DBG("BTPairingCompletedHandler : Calling the device list get function to get the device properties\n");
    if(!bluetooth_manager_call_get_device_list_sync(proxy, &device_list, NULL, &error))
    {
         /* There was an error processing the name */
         bt_process_dbus_error(error);
    }
    else
    {
        TrustedDeviceListHandler(proxy, device_list);
    }
}
void BTRemovedHandler(BluetoothManager *proxy,	GVariant *payload)
{
    /* Step 1 : Need to check the BDADDR and verify if the device is within our list of PANdevices */
    /* Step 2 : if the device is in the list, inform connman core of the network removal */
    /*              if Not in PAN-NAP devices list, this device is not a PAN device */
    guint status;
    guint8 addr[BTMGR_BT_ADDR_LEN];
    GError *error;
    GVariant *device_list;

    decode_gValueArray_uay(payload, &status, addr, BTMGR_BT_ADDR_LEN);
    DBG("Device List changed signal");
    print_bt_addr(addr);
    if(status == RESP_SUCCESS)
    {
        DBG("Device has either been moved or removed");
    DBG("Set the flag for device removed and backup the address");
    check_device_removed = TRUE;
    memset(removed_bdaddr ,0, BTMGR_BT_ADDR_LEN);
    memcpy(removed_bdaddr ,addr,BTMGR_BT_ADDR_LEN);
    /* Invoke the device list and check whether the device exists anymore */
    /* Copy the BDADDR, Set a flag for check */
    DBG("Get the device list");
    if(!bluetooth_manager_call_get_device_list_sync(proxy, &device_list, NULL, &error))
    {
         /* There was an error processing the name */
         bt_process_dbus_error(error);
    }
    else
    {
        TrustedDeviceListHandler(proxy, device_list);
    }

    }
    else
    {
    DBG("Failure in removing or moving device, Nothing to do");
    }

}
void BTServicesDiscoveredHandler(BluetoothManager *proxy, GVariant *payload)
{
    guint status;
    guint8 addr[BTMGR_BT_ADDR_LEN];
    guint8 dev_class[BTMGR_COD_LEN];
    guint   services[BTMGR_SERVICE_LIST_SIZE];

    DBG("");
    DBG("Receive ServicesDiscovered signal");
    decode_gValueArray_uayayau(payload, &status, addr, BTMGR_BT_ADDR_LEN, dev_class, BTMGR_COD_LEN, services, BTMGR_SERVICE_LIST_SIZE);
    DBG("status=%s", convert_status((BTMGR_RESP_STATUS) status));
    print_bt_addr(addr);
    if((BTMGR_RESP_STATUS) status == RESP_SUCCESS)
    {
          /* check if the device supports PAN/NAP service */
    unsigned char i;
    for(i = 0; i < BTMGR_SERVICE_LIST_SIZE; i++)
    {
        if(services[i]==GENERIC_SERVICE)
        {
               DBG(" End of service list");
               break;
        }
        else
        {
            GVariant *OUT_dev_list;
            GError *error = NULL;
               /* check if the PAN-NAP service is supported. */
               if(services[i]== PAN_NAP_PROFILE_UUID)
                  {
                    DBG("The device supports NAP, check if it is trusted and add it in the device list");
                     memcpy(services_discovered_bt_addr,addr,BTMGR_BT_ADDR_LEN);
                     services_discovered = TRUE;
                DBG("-------------------TrustedDeviceListHandler called-------------------\n");
                    if (!bluetooth_manager_call_get_device_list_sync(proxy, &OUT_dev_list, NULL, &error))
                    {
                        bt_process_dbus_error(error);
                    }
                    else
                    {
                        TrustedDeviceListHandler(proxy, OUT_dev_list);
                    }
                    break;
                  }
        }
    }
    }
}
/**************************************************************************
 bluetooth_connect_signals

 Description: the function to add and connect signal handlers for bluetooth manager signals
 **************************************************************************/
void dbus_bt_connect_signals(BluetoothManager* proxy)
{
    g_signal_connect (proxy,
                    "connection-status",
                    G_CALLBACK (BTConnectionStatusHandler),
                    NULL);
    g_signal_connect (proxy,
                    "all-disconnected",
                    G_CALLBACK (BTAllDisconnectedHandler),
                    NULL);
    g_signal_connect (proxy,
                    "authentication-status",
                    G_CALLBACK (BTPairingCompletedHandler),
                    NULL);
    g_signal_connect (proxy,
                    "services-discovered",
                    G_CALLBACK (BTServicesDiscoveredHandler),
                    NULL);
    g_signal_connect (proxy,
                    "device-list-change",
                    G_CALLBACK (BTRemovedHandler),
                    NULL);
    g_signal_connect (proxy,
                    "bt-svc-status",
                    G_CALLBACK (BTSvcstatusHandler),
                    NULL);
    g_signal_connect (proxy,
                    "service-activation-status",
                    G_CALLBACK (BTActivationStatusHandler),
                    NULL);
}


void OnDbusNameAppeared(GDBusConnection* connection, const gchar* name, const gchar *nameOwner, gpointer userData) {

	DBG("btsvc service appeared");
}

void OnDbusNameVanished(GDBusConnection* connection, const gchar* name, gpointer userData) {

	DBG("btsvc service vanished");

	if ((bt_state.state == PLUGIN_DISCONNECTING) || ((bt_state.state == CONNECTING))|| ((bt_state.state == PLUGIN_CONNECTED)))
	{
		bt_state.state = PLUGIN_DISCONNECTED;
	}
}

static int bluetooth_init(void)
{
    int err;
    GError *error = NULL;
    unsigned char host_address_result=0, host_name_result=0;
    gboolean btsvc_status;
    BTSVCWatchId = 0;

    DBG("===================[CONNMAN-->BT-PLUGIN]===============");
    g_type_init ();

    btmgr_proxy_g = bluetooth_manager_proxy_new_for_bus_sync (
                G_BUS_TYPE_SYSTEM,
                G_DBUS_PROXY_FLAGS_NONE,
                BTSVC_BUS_NAME,
                BT_OBJECT_PATH,
                NULL,                          /* GCancellable* */
                &error);
    if (btmgr_proxy_g)
    {
        int inc=0;
        DBG("Proxy creation successful inside bluetooth init");
        /* clear the BT devices in the list
            Initialize the devices and networks hash tables */

        memset(devlist,0,sizeof(devlist));
        memset(sysDevList,0,sizeof(sysDevList));
        memset(services_discovered_bt_addr,0,sizeof(services_discovered_bt_addr));

        bluetooth_devices = g_hash_table_new_full(g_str_hash, g_str_equal,
                            g_free, unregister_device);

        bluetooth_networks = g_hash_table_new_full(g_str_hash, g_str_equal,
                            g_free, remove_network);

        pending_networks = g_hash_table_new_full(g_str_hash, g_str_equal,
                        g_free, remove_pending_networks);
        services_discovered = FALSE;
        /* Initialize parameters inside Bluetooth
               Connect to all signals required for bluetooth */
        dbus_bt_connect_signals(btmgr_proxy_g);
        /* Get the host address
            */
        host_address_result = get_adapter_address(btmgr_proxy_g);
        host_name_result = get_adapter_name(btmgr_proxy_g);
    }
    else
    {
        g_printerr ("Error getting bluetooth manager client proxy: %s", error->message);
        g_error_free (error);
        return -1;
    }


    if(host_address_result && host_name_result)
    {
        /* Code to be put to the retrieve the adapter powered status, since there is no such method, we need to send the signal again from btsvc, i.e if btsvc was already running*/
    bt_state.state = PLUGIN_POWEROFF;
    DBG("Plugin status is initialized but not powered ::Registering device/network/technology driver.");
    }
    else
    {
    bt_state.state = PLUGIN_UNINITIALIZED;
    DBG("Plugin status is Uninitialized :Registering device/network/technology driver");
    }

    err = connman_network_driver_register(&pan_driver);
    if (err < 0)
    {
    DBG("Error while registering network driver: removing");
    goto remove;
    }

    err = connman_device_driver_register(&bluetooth_driver);
    if (err < 0) {
    DBG("Error while registering device driver: unregistering n/w driver");
    connman_network_driver_unregister(&pan_driver);
    goto remove;
    }

    err = connman_technology_driver_register(&tech_driver);
    if (err < 0) {
    DBG("Error while registering technology driver: unregister device and network driver");
    connman_device_driver_unregister(&bluetooth_driver);
    connman_network_driver_unregister(&pan_driver);
    goto remove;
    }
    DBG("Successfully registered device, network and technology drivers");

    if (bluetooth_manager_call_get_btsvc_status_sync(btmgr_proxy_g, &btsvc_status, NULL, &error))
    {
        if (btsvc_status != FALSE)
        {
            BTSvcstatusHandler(btmgr_proxy_g, RESP_READY);
        }
        else
        {
            /* do nothing */
        }
    }

    /* start to monitor the BT Service	*/
    BTSVCWatchId = g_bus_watch_name(G_BUS_TYPE_SYSTEM,
			BTSVC_BUS_NAME,
			G_BUS_NAME_WATCHER_FLAGS_NONE,
			&OnDbusNameAppeared,
			&OnDbusNameVanished,
			NULL,
			NULL);

    return 0;
    remove:
    return err;
}

static void bluetooth_exit(void)
{
    DBG("Bluetooth Exit called");
    g_hash_table_destroy(bluetooth_networks);
    bluetooth_networks = NULL;
    g_hash_table_destroy(bluetooth_devices);
    bluetooth_devices = NULL;
    g_hash_table_destroy(pending_networks);
    pending_networks = NULL;
    connman_technology_driver_unregister(&tech_driver);
    connman_device_driver_unregister(&bluetooth_driver);
    connman_network_driver_unregister(&pan_driver);
    g_bus_unwatch_name(BTSVCWatchId);
}


CONNMAN_PLUGIN_DEFINE(bluetooth, "Bluetooth technology plugin", VERSION,
        CONNMAN_PLUGIN_PRIORITY_DEFAULT, bluetooth_init, bluetooth_exit)
