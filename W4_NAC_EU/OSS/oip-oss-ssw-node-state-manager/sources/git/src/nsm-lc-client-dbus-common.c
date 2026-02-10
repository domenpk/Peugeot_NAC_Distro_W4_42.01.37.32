/*******************************************************************************
*
* Copyright (C) 2016 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
*******************************************************************************/


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                               */
#include <gio/gio.h> /* GDBus objects                */
#include <glib.h>    /* GTypes                       */
#include <dlt.h>     /* DLT traces                   */

/* Own header files                                  */
#include "nsm-lc-client-dbus-common.h" /* Own header */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)


/* Defines to call GetConnectionUnixProcessID on dBus */
#define NSM_LC_DBUS_CLIENT_GET_APP_BUS_NAME   "org.freedesktop.DBus"
#define NSM_LC_DBUS_CLIENT_GET_APP_OBJ        "/org/freedesktop/DBus"
#define NSM_LC_DBUS_CLIENT_GET_APP_IF         "org.freedesktop.DBus"
#define NSM_LC_DBUS_CLIENT_GET_APP_METHOD     "GetConnectionUnixProcessID"
#define NSM_LC_DBUS_CLIENT_GET_APP_TIMEOUT_MS 500

/* Defines to get the process from the PID */
#define NSM_LC_CLIENT_DBUS_PROC_LINK     "/proc/%d/exe"
#define NSM_LC_CLIENT_DBUS_MAX_PROC_LINK sizeof("/proc/4294967295/exe")


/**
 *
 */
typedef struct
{
  NsmLcClientDBusCommonBusVanishedCb cb;
  gpointer                           user_data;
} NsmLcDbusClientCommonBusClient;

/**
 * NsmLcDbusClientCommonBus:
 * @watch_id: ID of the watch installed for the dbus name.
 * @clients:  List of clients that registered for this dbus name.
 *
 * The structure combines dbus bus names and clients that registers on the
 * bus name.
 */
typedef struct
{
  guint  watch_id;
  gchar *name;
  GList *client_list;
}NsmLcDbusClientCommonBus;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Hash table that maps bus names NsmLcDbusClientBus objects */
static GHashTable *nsm_lc_client_dbus_common_watched_names = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nsm_lc_client_dbus_common_free_bus:
 * @data: Points to a NsmLcDbusClientBus object.
 *
 * Free function for a hash table entry in
 * nsm_lc_client_dbus_common_watched_names.
 */
static void
nsm_lc_client_dbus_common_free_bus(gpointer data)
{
  NsmLcDbusClientCommonBus *bus = (NsmLcDbusClientCommonBus*) data;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Destroying watched bus.");
          DLT_STRING("Bus:"); DLT_STRING(bus->name);
          DLT_STRING("Watch:"); DLT_UINT(bus->watch_id));

  if(bus->watch_id != 0)
  {
    g_bus_unwatch_name(bus->watch_id);
  }

  g_free(bus->name);
  g_list_free_full(bus->client_list, &g_free);
  g_free(bus);
}


/**
 * nsm_lc_client_dbus_common_name_vanished:
 * @connection: Connection on which name vanished.
 * @name:       Bus name that vanished.
 * @user_data:  Optional user data. The bus object for the name.
 *
 * This callback function is called when a bus name vanished. It will unregister
 * all clients that were registered by calls from the vanished bus name.
 */
static void
nsm_lc_client_dbus_common_name_vanished(G_GNUC_UNUSED GDBusConnection *connection,
                                        const gchar                   *name,
                                        gpointer                       user_data)
{
  NsmLcDbusClientCommonBus       *bus    = (NsmLcDbusClientCommonBus*) user_data;
  GList                          *list   = NULL;
  GList                          *next   = NULL;
  NsmLcDbusClientCommonBusClient *client = NULL;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Watched bus name vanished.");
          DLT_STRING("Bus name:"); DLT_STRING(name);
          DLT_STRING("Clients:");  DLT_UINT(g_list_length(bus->client_list)));

  list = bus->client_list;

  while(list)
  {
    next = list->next;
    client = (NsmLcDbusClientCommonBusClient*) list->data;

    if(client->cb(client->user_data) == FALSE)
    {
      bus->client_list = g_list_remove(bus->client_list, client);
      g_free(client);
    }

    list = next;
  }

  /* If there are no clients for this bus anymore, stop watching the bus */
  if(g_list_length(bus->client_list) == 0)
  {
    g_hash_table_remove(nsm_lc_client_dbus_common_watched_names, bus->name);
  }
}


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/


/**
 * nsm_lc_client_dbus_common_init:
 *
 * The function will initialize the variables used by the common dbus functions.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_common_init(void)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Initializing common dbus functions"));

  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                  &g_str_equal,
                                                                  &g_free,
                                                                  &nsm_lc_client_dbus_common_free_bus);
  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_dbus_common_get_app:
 *
 * @client_bus: Pointer to the bus. With the bus name whose application should
 * be retrieved.
 *
 * The method gets the application that registered a bus name.
 *
 * Return value: Application that registered the bus name. set to "Unknown" in
 * case the application could not be determined. Has to be free using g_free().
 */
gchar*
nsm_lc_client_dbus_common_get_app(GDBusConnection *conn,
                                  const gchar     *bus_name)
{
  GVariant *app_var   = NULL;
  GError   *error     = NULL;
  guint32   pid       = 0;
  gchar    *retval    = NULL;
  gchar     proc_link[NSM_LC_CLIENT_DBUS_MAX_PROC_LINK];

  app_var = g_dbus_connection_call_sync(conn,
                                        NSM_LC_DBUS_CLIENT_GET_APP_BUS_NAME,
                                        NSM_LC_DBUS_CLIENT_GET_APP_OBJ,
                                        NSM_LC_DBUS_CLIENT_GET_APP_IF,
                                        NSM_LC_DBUS_CLIENT_GET_APP_METHOD,
                                        g_variant_new("(s)", bus_name),
                                        (GVariantType*) "(u)",
                                        G_DBUS_CALL_FLAGS_NONE,
                                        NSM_LC_DBUS_CLIENT_GET_APP_TIMEOUT_MS,
                                        NULL,
                                        &error);
  if(error == NULL)
  {
    g_variant_get(app_var, "(u)", &pid);
    g_snprintf(proc_link, NSM_LC_CLIENT_DBUS_MAX_PROC_LINK, NSM_LC_CLIENT_DBUS_PROC_LINK, pid);
    retval = g_file_read_link(proc_link, &error);
    g_variant_unref(app_var);

    if(error != NULL)
    {
      retval = g_strdup("Unknown");
      DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to get app name.");
            DLT_STRING("Error:");     DLT_STRING("Failed to read app file link.");
            DLT_STRING("Reason:");    DLT_STRING(error->message);
            DLT_STRING("Proc link:"); DLT_STRING(proc_link);
            DLT_STRING("PID:");       DLT_UINT(pid););
      g_error_free(error);
    }
  }
  else
  {
    retval = g_strdup("Unknown");
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to get app name.");
            DLT_STRING("Error:");   DLT_STRING("Failed to get app pid.");
            DLT_STRING("Error:");  DLT_STRING(error->message));
    g_error_free(error);
  }

  return retval;
}


/**
 * nsm_lc_dbus_client_common_add_bus_watch:
 *
 * @bus_name:  Bus name that should be observed.
 * @client_id: ID of client that belongs to this bus name.
 *
 * The function adds the client to list of clients hosted by the bus name.
 * In case the bus name is new a new bus entry is created in the hash map
 * nsm_lc_client_dbus_watched_names.
 */
NsmErrorStatus_e
nsm_lc_dbus_client_common_add_bus_watch(GDBusConnection                          *conn,
                                        const gchar                              *bus_name,
                                        const NsmLcClientDBusCommonBusVanishedCb  cb,
                                        gpointer                                  user_data,
                                        gpointer                                 *watch_id)
{
  NsmLcDbusClientCommonBusClient *client       = NULL;
  NsmLcDbusClientCommonBus       *bus          = NULL;

  /* Get bus name. Check if it's known already */
  bus = (NsmLcDbusClientCommonBus*) g_hash_table_lookup(nsm_lc_client_dbus_common_watched_names,
                                                        bus_name);

  if(bus == NULL)
  {
    /* Bus is not known. Create a new one. */
    bus = g_new0(NsmLcDbusClientCommonBus, 1);
    bus->name = g_strdup(bus_name);
    bus->watch_id = g_bus_watch_name_on_connection(conn,
                                                   bus_name,
                                                   G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                   NULL,
                                                   &nsm_lc_client_dbus_common_name_vanished,
                                                   bus,
                                                   NULL);
    g_hash_table_insert(nsm_lc_client_dbus_common_watched_names,
                        g_strdup(bus->name),
                        bus);
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Watching bus name.");
            DLT_STRING("Bus:"); DLT_STRING(bus_name));
  }

  client = g_new0(NsmLcDbusClientCommonBusClient, 1);
  client->cb = cb;
  client->user_data = user_data;
  bus->client_list = g_list_prepend(bus->client_list, client);

  *watch_id = client;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Added client for watched bus name.");
          DLT_STRING("Watch ID:"); DLT_UINT((uintptr_t)*watch_id));

  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_dbus_client_common_remove_bus_watch:
 * @client_id: ID of the client that isn't on this bus anymore.
 *
 * Removes a client from the list of registered clients for the bus.
 * If there is no registered client any longer also destroys the client_bus.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_common_remove_bus_watch(const gpointer watch_id)
{
  GHashTableIter iter;
  gchar                          *bus_name  = NULL;
  NsmLcDbusClientCommonBus       *bus       = NULL;
  NsmLcDbusClientCommonBusClient *client    = NULL;
  GList                          *list_item = NULL;
  NsmErrorStatus_e                retval    = NsmErrorStatus_NotSet;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Removing client from watched bus name.");
          DLT_STRING("Watch ID:"); DLT_UINT((uintptr_t)watch_id));

  /* for all bus names */
  g_hash_table_iter_init(&iter, nsm_lc_client_dbus_common_watched_names);
  while(   (client == NULL)
        && (g_hash_table_iter_next(&iter, (gpointer) &bus_name, (gpointer) &bus) == TRUE))
  {
    /* for clients on this bus name  */
    for(list_item = g_list_first(bus->client_list);
        (client == NULL) && (list_item != NULL);
        list_item = g_list_next(list_item))
    {
      if(list_item->data == watch_id)
      {
        client = list_item->data;
      }
    }
  }

  /* if the client was found on the bus */
  if(client != NULL)
  {
    bus->client_list = g_list_remove(bus->client_list, client);
    g_free(client);

    /* If there are no clients for this bus anymore, stop watching the bus */
    if(g_list_length(bus->client_list) == 0)
    {
      g_hash_table_remove(nsm_lc_client_dbus_common_watched_names, bus_name);
    }

    retval = NsmErrorStatus_Ok;
  }
  else
  {
    retval = NsmErrorStatus_Error;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to removed client from watched bus name.");
            DLT_STRING("Error:");    DLT_STRING("Client unknown.");
            DLT_STRING("Watch ID:"); DLT_UINT((uintptr_t)watch_id));
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_deinit:
 *
 * The function destroys the dbus interface object and resets all internal
 * variables.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_common_deinit(void)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Denitializing common dbus functions"));

  /* Destroy the hash table */
  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }

  return NsmErrorStatus_Ok;
}
