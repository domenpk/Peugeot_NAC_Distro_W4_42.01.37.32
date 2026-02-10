/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION:nhm-systemd
 * @title: NodeHealthMonitor (NHM) systemd observation
 * @short_description: Use systemd to check for failed units
 *
 * This section is for the observation of systemd. The code will monitor the
 * "ActiveState" of unit objects on their dbus interface. Based on the
 * transitions of the "ActiveState", failing units can be identified.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                        */
#include "nhm-systemd.h" /* Own header           */
#include "nhm-helper.h"  /* NHM helper functions */

/* System header files                           */
#include <stddef.h>  /* NULL                     */
#include <gio/gio.h> /* Use gdbus                */
#include <glib.h>    /* gtypes                   */
#include <dlt.h>     /* DLT traces               */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

/* Defines to communicate with systemd */
#define NHM_SYSTEMD_BUS_NAME     "org.freedesktop.systemd1"
#define NHM_SYSTEMD_MNGR_IF      "org.freedesktop.systemd1.Manager"
#define NHM_SYSTEMD_UNIT_IF      "org.freedesktop.systemd1.Unit"
#define NHM_SYSTEMD_PROP_IF      "org.freedesktop.DBus.Properties"
#define NHM_SYSTEMD_OBJ_PATH     "/org/freedesktop/systemd1"

/* Timeout in [ms] for synchronous dbus calls to systemd */
#define NHM_SYSTEMD_DBUS_TIMEOUT 10000


/**
 * NhmActiveState:
 * @NHM_ACTIVE_STATE_UNKNOWN:      Init. val. and to handle systemd updates
 * @NHM_ACTIVE_STATE_ACTIVE:       Unit state is active
 * @NHM_ACTIVE_STATE_RELOADING:    Unit state is reloading
 * @NHM_ACTIVE_STATE_INACTIVE:     Unit is inactive
 * @NHM_ACTIVE_STATE_FAILED:       Unit is in a failed state
 * @NHM_ACTIVE_STATE_ACTIVATING:   Unit is currently being activated
 * @NHM_ACTIVE_STATE_DEACTIVATING: Unit is currently being deactivated
 * @NHM_ACTIVE_STATE_LAST:         Last value of enumeration
 *
 * The enumeration is used to convert string values, which systemd delivers for
 * the ActiveState, to numeric values.
 */
typedef enum
{
  NHM_ACTIVE_STATE_UNKNOWN,
  NHM_ACTIVE_STATE_ACTIVE,
  NHM_ACTIVE_STATE_RELOADING,
  NHM_ACTIVE_STATE_INACTIVE,
  NHM_ACTIVE_STATE_FAILED,
  NHM_ACTIVE_STATE_ACTIVATING,
  NHM_ACTIVE_STATE_DEACTIVATING,
  NHM_ACTIVE_STATE_LAST
} NhmActiveState;


/**
 * NhmSystemdUnit:
 * @name:         Name of the unit
 * @path:         Path to find unit on dbus
 * @active_state: Active state of the unit
 *
 * The structure is used to create a list of observed units.
 */
typedef struct
{
  gchar          *name;
  gchar          *path;
  NhmActiveState  active_state;
} NhmSystemdUnit;


/**
 * NhmSystemdAppStatusChange:
 * @do_callback: Defines if 'app_status' should be send
 * @next_status: Status to which app changed.
 *
 * The structure is used in 'nhm_systemd_active_state_map' to define the new
 * app_status after a transition and whether a callback should be made.
 */
typedef struct
{
  gboolean       do_callback;
  NhmAppStatus_e next_status;
} NhmSystemdAppStatusChange;


/* Array defines new 'app_status' after a transition of the 'active_state' */
static const
NhmSystemdAppStatusChange
nhm_systemd_active_state_map[NHM_ACTIVE_STATE_LAST][NHM_ACTIVE_STATE_LAST] =
{
  /* NHM_ACTIVE_STATE_UNKNOWN -> New state                                 */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { TRUE,  NhmAppStatus_Ok         },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_ACTIVE -> New state                                  */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_RELOADING -> New state                               */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { TRUE,  NhmAppStatus_Ok         },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_INACTIVE -> New state                                */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { TRUE,  NhmAppStatus_Ok         },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_FAILED -> New state                                  */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { TRUE,  NhmAppStatus_Ok         },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { TRUE,  NhmAppStatus_Restarting },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_ACTIVATING -> New state                              */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { TRUE,  NhmAppStatus_Ok         },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }},

  /* NHM_ACTIVE_STATE_DEACTIVATING -> New state                            */
  /* NHM_ACTIVE_STATE_UNKNOWN         */ {{ FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVE          */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_RELOADING       */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_INACTIVE        */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_FAILED          */  { TRUE,  NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_ACTIVATING      */  { FALSE, NhmAppStatus_Failed     },
  /* NHM_ACTIVE_STATE_DEACTIVATING    */  { FALSE, NhmAppStatus_Failed     }}
};


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Helper functions */
static NhmActiveState  nhm_systemd_active_state_string_to_enum  (const gchar          *string);
static void            nhm_systemd_unit_active_state_changed    (NhmSystemdUnit       *unit,
                                                                 NhmActiveState        new_state);
static gint            nhm_systemd_find_unit_by_name            (gconstpointer         u1,
                                                                 gconstpointer         u2);
static void            nhm_systemd_free_unit                    (gpointer              unit);
static NhmSystemdUnit* nhm_systemd_find_unit_by_path            (const gchar          *path);

/* Signal handler functions */
static void           nhm_systemd_unit_properties_changed      (GDBusConnection      *connection,
                                                                const gchar          *sender_name,
                                                                const gchar          *object_path,
                                                                const gchar          *interface_name,
                                                                const gchar          *signal_name,
                                                                GVariant             *parameters,
                                                                gpointer              user_data);
static void           nhm_systemd_unit_added                   (GDBusConnection      *connection,
                                                                const gchar          *sender_name,
                                                                const gchar          *object_path,
                                                                const gchar          *interface_name,
                                                                const gchar          *signal_name,
                                                                GVariant             *parameters,
                                                                gpointer              user_data);
static void           nhm_systemd_unit_removed                 (GDBusConnection      *connection,
                                                                const gchar          *sender_name,
                                                                const gchar          *object_path,
                                                                const gchar          *interface_name,
                                                                const gchar          *signal_name,
                                                                GVariant             *parameters,
                                                                gpointer              user_data);
static void           nhm_systemd_unit_properties_changed      (GDBusConnection      *connection,
                                                                const gchar          *sender_name,
                                                                const gchar          *object_path,
                                                                const gchar          *interface_name,
                                                                const gchar          *signal_name,
                                                                GVariant             *parameters,
                                                                gpointer              user_data);
/* Asynchronous callbacks to connect and register */
static void           nhm_systemd_bus_get_cb                  (GObject               *source_object,
                                                               GAsyncResult          *res,
                                                               gpointer               user_data);
static void           nhm_systemd_subscribe_cb                (GObject               *source_object,
                                                               GAsyncResult          *res,
                                                               gpointer               user_data);
static void           nhm_systemd_process_initial_units       (GVariant *unit_list);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Bus connection and callback set on observation start */
static NhmSystemdAppStatusCb  nhm_systemd_app_status_cb   = NULL;
static GDBusConnection       *nhm_systemd_conn            = NULL;

/* List of units known by us (based on NhmSystemdUnit) */
static GSList                *nhm_systemd_observed_units  = NULL;

/* Signals registered at systemd */
static guint                  nhm_systemd_unit_add_sig_id   = 0;
static guint                  nhm_systemd_unit_rem_sig_id   = 0;
static guint                  nhm_systemd_unit_prop_sig_id  = 0;

static gboolean               nhm_systemd_events_subscribed = FALSE;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_systemd_active_state_string_to_enum:
 * @string: String representing 'active_state' of a systemd unit
 * @return: Enumerated equivalent for 'active_state' string.
 *
 * The function converts the passed 'active_state' string to the equivalent
 * enumerated value. If the string isn't a known ActiveState,
 * 'NHM_ACTIVE_STATE_UNKNOWN' is returned.
 */
static NhmActiveState
nhm_systemd_active_state_string_to_enum(const gchar *string)
{
  NhmActiveState state = NHM_ACTIVE_STATE_UNKNOWN;

  if(g_strcmp0(string, "active") == 0)
  {
    state = NHM_ACTIVE_STATE_ACTIVE;
  }
  else if(g_strcmp0(string, "inactive") == 0)
  {
    state = NHM_ACTIVE_STATE_INACTIVE;
  }
  else if(g_strcmp0(string, "activating") == 0)
  {
    state = NHM_ACTIVE_STATE_ACTIVATING;
  }
  else if(g_strcmp0(string, "deactivating") == 0)
  {
    state = NHM_ACTIVE_STATE_DEACTIVATING;
  }
  else if(g_strcmp0(string, "failed") == 0)
  {
    state = NHM_ACTIVE_STATE_FAILED;
  }
  else if(g_strcmp0(string, "reloading") == 0)
  {
    state = NHM_ACTIVE_STATE_RELOADING;
  }
  else
  {
    state = NHM_ACTIVE_STATE_UNKNOWN;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to convert 'ActiveState'.");
            DLT_STRING("Error: Unknown string.");
            DLT_STRING("String:"); DLT_STRING(string));
  }

  return state;
}


/**
 * nhm_systemd_find_unit_by_name:
 * @u1:     Pointer to unit item from list.
 * @u2:     Pointer to searched unit item.
 * @return: 0, if unit names equal.
 *
 * The function is used by 'custom finds' to find a unit based on its name.
 */
static gint
nhm_systemd_find_unit_by_name(gconstpointer u1, gconstpointer u2)
{
  return g_strcmp0(((NhmSystemdUnit*) u1)->name,
                   ((NhmSystemdUnit*) u2)->name);
}


/**
 * nhm_systemd_find_unit_by_path:
 * @path:   Object path of the unit.
 * @return: Pointer to the unit or %NULL.
 *
 * The function is used to find a unit based on its path.
 */
static NhmSystemdUnit*
nhm_systemd_find_unit_by_path(const gchar *path)
{
  GSList         *list = NULL;
  NhmSystemdUnit *srv  = NULL;

  for(list = nhm_systemd_observed_units;
      (list != NULL) && (srv == NULL);
      list = g_slist_next(list))
  {
    if(g_strcmp0(((NhmSystemdUnit*) list->data)->path, path) == 0)
    {
      srv = (NhmSystemdUnit*) list->data;
    }
  }

  return srv;
}


/**
 * nhm_systemd_free_unit:
 * @unit: Pointer to unit item.
 *
 * The function frees the memory occupied by a unit object and its members.
 * It also unregisters for the PropertiesChnaged signal of the unit.
 */
static void
nhm_systemd_free_unit(gpointer unit)
{
  NhmSystemdUnit *u = (NhmSystemdUnit*) unit;

  g_free(u->name);
  g_free(u->path);

  g_free(u);
}


/**
 * nhm_systemd_unit_active_state_changed:
 * @unit:      Pointer to unit item, whose 'ActiveState' changed.
 * @new_state: New 'ActiveState' of the unit.
 *
 * The function is called when the 'ActiveState' property of a unit changed.
 */
static void
nhm_systemd_unit_active_state_changed(NhmSystemdUnit *unit,
                                      NhmActiveState  new_state)
{
  const NhmSystemdAppStatusChange *change_ctrl = NULL;

  if(unit->active_state != new_state)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_DEBUG,
            DLT_STRING("NHM: Service state changed.");
            DLT_STRING("Name:"); DLT_STRING(unit->name);
            DLT_STRING("From:"); DLT_INT(unit->active_state);
            DLT_STRING("To:");   DLT_INT(new_state));

    change_ctrl = &nhm_systemd_active_state_map[unit->active_state][new_state];

    if(change_ctrl->do_callback == TRUE)
    {
      nhm_systemd_app_status_cb(unit->name, change_ctrl->next_status);
    }

    unit->active_state = new_state;
  }
}


/**
 * nhm_systemd_unit_added:
 * @connection:     Connection on which signal occurred.
 * @sender_name:    (Unique) Sender name of signal.
 * @object_path:    Object that send the signal.
 * @interface_name: Interface from where signal comes from.
 * @signal_name:    Name of the signal.
 * @parameters:     Parameters of dbus signal.
 * @user_data:      Optional user data (not used)
 *
 * Called when the "UnitAdded" signal from org.freedesktop.systemd1
 * arrives. The new unit will be added to the internal unit list and
 * its initial state will be retrieved.
 */
static void
nhm_systemd_unit_added(GDBusConnection *connection,
                       const gchar     *sender_name,
                       const gchar     *object_path,
                       const gchar     *interface_name,
                       const gchar     *signal_name,
                       GVariant        *parameters,
                       gpointer         user_data)
{
  NhmSystemdUnit *unit       = NULL;
  const gchar    *param_type = NULL;
  NhmSystemdUnit  search_unit;
  GSList         *list_item  = NULL;

  param_type = g_variant_get_type_string(parameters);

  if(g_strcmp0(param_type, "(so)") == 0)
  {
    g_variant_get_child(parameters, 0, "&s", &search_unit.name);

    if(g_str_has_suffix(search_unit.name, ".service") == TRUE)
    {
      list_item = g_slist_find_custom(nhm_systemd_observed_units,
                                      &search_unit,
                                      &nhm_systemd_find_unit_by_name);
      if(list_item == NULL)
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Systemd service added.");
                DLT_STRING("Name:"); DLT_STRING(search_unit.name));

        unit = g_new(NhmSystemdUnit, 1);
        unit->name = g_strdup(search_unit.name);

        g_variant_get_child(parameters, 1, "o", &unit->path);

        unit->active_state = NHM_ACTIVE_STATE_INACTIVE;
        nhm_systemd_observed_units = g_slist_prepend(nhm_systemd_observed_units,
                                                     unit);
      }
    }
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to process 'UnitAdded' signal.");
            DLT_STRING("Error: Invalid parameter type.");
            DLT_STRING("Type:"); DLT_STRING(param_type));
  }
}


/**
 * nhm_systemd_unit_removed:
 * @connection:     Connection on which signal occurred.
 * @sender_name:    (Unique) Sender name of signal.
 * @object_path:    Object that send the signal.
 * @interface_name: Interface from where signal comes from.
 * @signal_name:    Name of the signal.
 * @parameters:     Parameters of dbus signal.
 * @user_data:      Optional user data (not used)
 *
 * Called when the "UnitRemoved" signal from org.freedesktop.systemd1
 * arrives. The unit will be removed from the internal unit list.
 */
static void
nhm_systemd_unit_removed(GDBusConnection *connection,
                         const gchar     *sender_name,
                         const gchar     *object_path,
                         const gchar     *interface_name,
                         const gchar     *signal_name,
                         GVariant        *parameters,
                         gpointer         user_data)
{
  GSList         *list_item  = NULL;
  const gchar    *param_type = NULL;
  NhmSystemdUnit  search_unit;

  param_type = g_variant_get_type_string(parameters);

  if(g_strcmp0(param_type, "(so)") == 0)
  {
    g_variant_get_child(parameters, 0, "&s", &search_unit.name);

    if(g_str_has_suffix(search_unit.name, ".service") == TRUE)
    {
      list_item = g_slist_find_custom(nhm_systemd_observed_units,
                                      &search_unit,
                                      &nhm_systemd_find_unit_by_name);
      if(list_item != NULL)
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Systemd service removed.");
                DLT_STRING("Name:");   DLT_STRING(search_unit.name));

        nhm_systemd_free_unit(list_item->data);
        nhm_systemd_observed_units = g_slist_remove(nhm_systemd_observed_units,
                                                    list_item->data);
      }
    }
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to process 'UnitRemoved' signal.");
            DLT_STRING("Error: Invalid parameter type.");
            DLT_STRING("Type:"); DLT_STRING(param_type));
  }
}


/**
 * nhm_systemd_unit_properties_changed:
 * @connection:     Connection on which signal occurred.
 * @sender_name:    (Unique) Sender name of signal.
 * @object_path:    Object that send the signal.
 * @interface_name: Interface from where signal comes from.
 * @signal_name:    Name of the signal.
 * @parameters:     Parameters of dbus signal.
 * @user_data:      User data. Pointer to unit for which properties changed
 *                  signal had been registered.
 *
 * Called when the "PropertiesChanged" signal from the "Properties" interface
 * of a systemd unit arrives. Depending on the changed property, the change
 * will be processed further in the related sub functions.
 */
static void
nhm_systemd_unit_properties_changed(GDBusConnection *connection,
                                    const gchar     *sender_name,
                                    const gchar     *object_path,
                                    const gchar     *interface_name,
                                    const gchar     *signal_name,
                                    GVariant        *parameters,
                                    gpointer         user_data)
{
  const gchar     *param_type = NULL;
  GVariant        *prop_dict  = NULL;
  const gchar     *state_str  = NULL;
  NhmSystemdUnit  *srv        = NULL;
  NhmActiveState   new_state  = NHM_ACTIVE_STATE_UNKNOWN;

  param_type = g_variant_get_type_string(parameters);

  if(g_strcmp0(param_type, "(sa{sv}as)") == 0)
  {
    /* The parameter has the correct format. Access it */
    prop_dict = g_variant_get_child_value(parameters, 1);

    if(g_variant_lookup(prop_dict, "ActiveState", "&s", &state_str) == TRUE)
    {
      /* The ActiveState is in the changed properties dictionary */
      srv = nhm_systemd_find_unit_by_path(object_path);

      if(srv != NULL)
      {
        /* The service is on the list */
        new_state = nhm_systemd_active_state_string_to_enum(state_str);
        nhm_systemd_unit_active_state_changed(srv, new_state);
      }
    }

    g_variant_unref(prop_dict);
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to process 'PropertiesChanged' signal.");
            DLT_STRING("Error: Invalid parameter type.");
            DLT_STRING("Type:"); DLT_STRING(param_type));
  }
}


/**
 * nhm_systemd_process_initial_units:
 * @unit_list: A variant containing the return value of the ListUnits method.
 *
 * The function processes the return value of the org.freedesktop.systemd1.
 * Manager.ListUnits dbus method. For each service, the name, object path 
 * and current active state are stored in a list.
 */
static void
nhm_systemd_process_initial_units(GVariant *unit_list)
{
  GVariantIter    iter;
  GVariant       *unit_array     = NULL;
  GVariant       *unit           = NULL;
  NhmSystemdUnit *new_unit       = NULL;
  const gchar    *unit_name      = NULL;
  const gchar    *active_state   = NULL;

  unit_array = g_variant_get_child_value(unit_list, 0);
  g_variant_iter_init (&iter, unit_array);

  while((unit = g_variant_iter_next_value(&iter)))
  {
    /* Return for a unit is of type '(ssssssouso)' with member #:
     * 0: Unit name. 3: Active state. 6: Object path */
    g_variant_get_child(unit, 0, "&s", &unit_name);

    if(g_str_has_suffix(unit_name, ".service") == TRUE)
    {
      new_unit = g_new(NhmSystemdUnit, (gsize) 1U);
      new_unit->name = g_strdup(unit_name);

      g_variant_get_child(unit, (gsize) 3U, "&s", &active_state);

      new_unit->active_state =
          nhm_systemd_active_state_string_to_enum(active_state);

      g_variant_get_child(unit, (gsize) 6U, "o", &new_unit->path);

      nhm_systemd_observed_units =
          g_slist_append(nhm_systemd_observed_units, new_unit);

      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Initial unit.");
              DLT_STRING("Service:"); DLT_STRING(new_unit->name);
              DLT_STRING("Path:"); DLT_STRING(new_unit->path));
    }
  }

  g_variant_unref(unit_array);
}


/**
 * nhm_systemd_subscribe_cb:
 * @source_object: Source of the dbus call.
 * @res:           Result of call to Subscribe().
 * @user_data:     Optional user data (not used).
 *
 * The callback is invoked when there is a result for the call to
 * systemd Subscribe(). If there was no error, the systemd connection
 * will proceed with loading the currently known units.
 */
static void
nhm_systemd_subscribe_cb(GObject      *source_object,
                         GAsyncResult *res,
                         gpointer      user_data)
{
  GError   *error      = NULL;
  GVariant *var_retval = NULL;
  GVariant *unit_list  = NULL;

  var_retval = g_dbus_connection_call_finish(nhm_systemd_conn,
                                             res,
                                             &error);

  if(error == NULL)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Retrieving initial service states."));

    g_variant_unref(var_retval);

    /* Remember that we subscribed for events */
    nhm_systemd_events_subscribed = TRUE;

    /* Register for systemd signals */
    nhm_systemd_unit_add_sig_id =
        g_dbus_connection_signal_subscribe(nhm_systemd_conn,
                                           NHM_SYSTEMD_BUS_NAME,
                                           NHM_SYSTEMD_MNGR_IF,
                                           "UnitNew",
                                           NHM_SYSTEMD_OBJ_PATH,
                                           NULL,
                                           G_DBUS_SIGNAL_FLAGS_NONE,
                                           &nhm_systemd_unit_added,
                                           NULL,
                                           NULL);

    nhm_systemd_unit_rem_sig_id =
        g_dbus_connection_signal_subscribe(nhm_systemd_conn,
                                           NHM_SYSTEMD_BUS_NAME,
                                           NHM_SYSTEMD_MNGR_IF,
                                           "UnitRemoved",
                                           NHM_SYSTEMD_OBJ_PATH,
                                           NULL,
                                           G_DBUS_SIGNAL_FLAGS_NONE,
                                           &nhm_systemd_unit_removed,
                                           NULL,
                                           NULL);

    nhm_systemd_unit_prop_sig_id =
        g_dbus_connection_signal_subscribe(nhm_systemd_conn,
                                           NHM_SYSTEMD_BUS_NAME,
                                           "org.freedesktop.DBus.Properties",
                                           "PropertiesChanged",
                                           NULL,
                                           "org.freedesktop.systemd1.Unit",
                                           G_DBUS_SIGNAL_FLAGS_NONE,
                                           &nhm_systemd_unit_properties_changed,
                                           NULL,
                                           NULL);

    /* Retrieve currently known units */
    unit_list = g_dbus_connection_call_sync(nhm_systemd_conn,
                                            NHM_SYSTEMD_BUS_NAME,
                                            NHM_SYSTEMD_OBJ_PATH,
                                            NHM_SYSTEMD_MNGR_IF,
                                            "ListUnits",
                                            NULL,
                                            (const GVariantType*) "(a(ssssssouso))",
                                            G_DBUS_CALL_FLAGS_NONE,
                                            (gint) NHM_SYSTEMD_DBUS_TIMEOUT,
                                            NULL,
                                            &error);

    if(error == NULL)
    {
      nhm_systemd_process_initial_units(unit_list);
      g_variant_unref(unit_list);
    }
    else
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to retrieve initial units.");
              DLT_STRING("Error: D-Bus communication failed.");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to subscribe to systemd.");
            DLT_STRING("Error: D-Bus communication failed.");
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }
}


/**
 * nhm_systemd_bus_get_cb:
 * @source_object: Source of the dbus call.
 * @res:           Result of g_bus_get().
 * @user_data:     Optional user data (not used).
 *
 * The callback is invoked when there is a result for g_bus_get().
 * If a dbus connection could be obtained, the function will proceed
 * to register for systemd events.
 */
static void
nhm_systemd_bus_get_cb(GObject      *source_object,
                       GAsyncResult *res,
                       gpointer      user_data)
{
  GError *error = NULL;

  nhm_systemd_conn = g_bus_get_finish(res, &error);

  if(error == NULL)
  {
    /* "Protect" NHM from exit when conn. fails */
    g_dbus_connection_set_exit_on_close(nhm_systemd_conn, FALSE);

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Connected to dbus. Subscribing to systemd."));

    /* Call Subscribe to activate systemd's signal sending */
    g_dbus_connection_call(nhm_systemd_conn,
                           NHM_SYSTEMD_BUS_NAME,
                           NHM_SYSTEMD_OBJ_PATH,
                           NHM_SYSTEMD_MNGR_IF,
                           "Subscribe",
                           NULL,
                           NULL,
                           G_DBUS_CALL_FLAGS_NONE,
                           -1,
                           NULL,
                           &nhm_systemd_subscribe_cb,
                           NULL);
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to connect to systemd dbus.");
            DLT_STRING("Error: D-Bus connection failed.");
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }
}


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/

/**
 * nhm_systemd_connect:
 * @app_status_cb: Callback that should be called, if the "ActiveState" of
 *                 a systemd Service changes between valid and invalid states.
 *
 * The function starts the systemd observation asynchronously. The callback
 * @app_status_cb will be called as soon as the connection was established.
 */
void
nhm_systemd_connect(NhmSystemdAppStatusCb app_status_cb)
{
  /* Remember the callback */
  nhm_systemd_app_status_cb = app_status_cb;

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Starting systemd observation."));

  /* Start observation by connecting to the bus. */
  g_bus_get(G_BUS_TYPE_SYSTEM, NULL, &nhm_systemd_bus_get_cb, NULL);
}


/**
 * nhm_systemd_disconnect:
 *
 * The NHM main process should call this function, when systemd observation is
 * no longer needed.
 */
void
nhm_systemd_disconnect(void)
{
  GVariant *manager_return = NULL;
  GError   *error          = NULL;

  /* Reset callback */
  nhm_systemd_app_status_cb = NULL;

  /* Destroy list of units (incl. unregister prop. changed) */
  g_slist_free_full(nhm_systemd_observed_units, &nhm_systemd_free_unit);
  nhm_systemd_observed_units = NULL;

  /* Destroy the bus connection */
  if(nhm_systemd_conn != NULL)
  {
    /* Unregister unit add and remove signals */
    if(nhm_systemd_unit_add_sig_id != 0)
    {
      g_dbus_connection_signal_unsubscribe(nhm_systemd_conn,
                                           nhm_systemd_unit_add_sig_id);
      nhm_systemd_unit_add_sig_id = 0;
    }

    if(nhm_systemd_unit_rem_sig_id != 0)
    {
      g_dbus_connection_signal_unsubscribe(nhm_systemd_conn,
                                           nhm_systemd_unit_rem_sig_id);
      nhm_systemd_unit_rem_sig_id = 0;
    }

    if(nhm_systemd_unit_prop_sig_id != 0)
    {
      g_dbus_connection_signal_unsubscribe(nhm_systemd_conn,
                                           nhm_systemd_unit_prop_sig_id);
      nhm_systemd_unit_prop_sig_id = 0;

    }

    /* Unsubscribe from systemd signals */
    if(nhm_systemd_events_subscribed == TRUE)
    {
      manager_return = g_dbus_connection_call_sync(nhm_systemd_conn,
                                                   NHM_SYSTEMD_BUS_NAME,
                                                   NHM_SYSTEMD_OBJ_PATH,
                                                   NHM_SYSTEMD_MNGR_IF,
                                                   "Unsubscribe",
                                                   NULL,
                                                   NULL,
                                                   G_DBUS_CALL_FLAGS_NONE,
                                                   (gint) NHM_SYSTEMD_DBUS_TIMEOUT,
                                                   NULL,
                                                   &error);
     if(error == NULL)
     {
       nhm_systemd_events_subscribed = FALSE;
       g_object_unref(nhm_systemd_conn);
       nhm_systemd_conn = NULL;
       g_variant_unref(manager_return);
     }
     else
     {
       DLT_LOG(nhm_helper_trace_ctx,
               DLT_LOG_ERROR,
               DLT_STRING("NHM: Failed to unsubscribe from systemd.");
               DLT_STRING("Error: D-Bus connection failed.");
               DLT_STRING("Reason:"); DLT_STRING(error->message));
       g_error_free(error);
     }
    }
    else
    {
      /* Connection ok. Not subscribed. => Connection not needed anymore. */
      g_object_unref(nhm_systemd_conn);
      nhm_systemd_conn = NULL;
    }
  }
}
