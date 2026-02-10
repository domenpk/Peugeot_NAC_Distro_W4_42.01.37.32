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

/* System header files                                 */
#include <gio/gio.h> /* GDBus objects                  */
#include <glib.h>    /* GTypes                         */
#include <dlt.h>     /* DLT traces                     */

/* Own header files                                    */
#include "nsm-lc-client-dbus.h"        /* Own header   */
#include "nsm-lc-client.h"             /* Call client  */
#include "nsm-lc-client-dbus-common.h" /* common dbus  */
#include "NodeStateTypes.h"            /* Error values */

/* Generated header files                              */
#include "NsmShutdown.h"


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)

/**
 * NsmLcCLientDbus:
 * @id: String ID of the client when it was registered.
 * @watch_id: ID for watching the bus name on which client registered.
 */
typedef struct
{
  gchar    *id;
  gpointer  watch_id;
} NsmLcCLientDbus;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Helper functions to process dbus calls */
static gboolean nsm_lc_client_dbus_name_vanished(   gpointer               user_data);
static void     nsm_lc_client_dbus_free         (   gpointer               data);

/* DBus callback functions */
static gboolean nsm_lc_dbus_client_register(        NsmShutdown           *obj,
                                                    GDBusMethodInvocation *inv,
                                                    const gchar           *group_name,
                                                    const guint            mode,
                                                    const guint            timeout,
                                                    gpointer               user_data);
static gboolean nsm_lc_dbus_client_request_complete(NsmShutdown           *obj,
                                                    GDBusMethodInvocation *inv,
                                                    const gchar           *client_id,
                                                    const gint             error_code,
                                                    gpointer               user_data);
static gboolean nsm_lc_dbus_client_un_register(     NsmShutdown           *obj,
                                                    GDBusMethodInvocation *inv,
                                                    const gchar           *client_id,
                                                    const guint            modes,
                                                    gpointer               user_data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* static dbus values */
static NsmShutdown     *nsm_lc_client_dbus_skeleton = NULL;
static GDBusConnection *nsm_lc_client_dbus_conn = NULL;

/* Map client_id/watch_id */
static GHashTable *nsm_lc_client_dbus_watch_map = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nsm_lc_client_dbus_remove:
 * @data: Points to a dbus client.
 *
 * Free function for a hash table value (NsmLcCLientDbus) in
 * nsm_lc_client_dbus_watch_map.
 */
static void
nsm_lc_client_dbus_free(gpointer data)
{
  NsmLcCLientDbus* client    = NULL;
  guint            new_modes = 0;

  client = (NsmLcCLientDbus*) data;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Freeing dbus client.");
          DLT_STRING("Watch:"); DLT_UINT((uintptr_t)client->watch_id));

  if(client->id != NULL)
  {
    nsm_lc_client_unregister(client->id, NSM_SHUTDOWN_TYPE_ALL, &new_modes);
  }

  if(client->watch_id != 0)
  {
    nsm_lc_client_dbus_common_remove_bus_watch(client->watch_id);
  }

  g_free(client->id);
  g_free(client);
}


/**
 * nsm_lc_client_dbus_common_name_vanished:
 * @user_data:  Optional user data. The client_id for the name.
 *
 * This callback function is called when a bus name vanished. It will unregister
 * all clients that were registered by calls from the vanished bus name.
 */
static gboolean
nsm_lc_client_dbus_name_vanished(gpointer user_data)
{
  NsmLcCLientDbus *client   = NULL;
  gchar           *hash_key = NULL;

  client = (NsmLcCLientDbus*) user_data;

  client->watch_id = 0;

  (void) nsm_lc_client_unregister(client->id, NSM_SHUTDOWN_TYPE_ALL, NULL);
  hash_key = client->id;
  client->id = NULL;

  g_hash_table_remove(nsm_lc_client_dbus_watch_map, hash_key);
  g_free(hash_key);

  return FALSE;
}


/**
 * nsm_lc_dbus_client_register:
 *
 * @obj:        DBus object which invoked the method.
 * @inv:        Information about method invocation.
 * @group_name: Name of the shutdown group the client wants to register for.
 * @timeout:    Clients timeout.
 * @mode:       Shutdown type that the client wants to register for.
 * @user_data:  Optional user data (not used).
 *
 * Return value: Always %TRUE to signal glib that call was handled.
 *
 * The dbus callback when an application calls RegisterShutdownClient. In the
 * callback, a new client for the application will be created. The dbus name
 * of the calling application will be watched. In case it disappears, all
 * registered clients for it will be automatically unregistered.
 */
static gboolean
nsm_lc_dbus_client_register(NsmShutdown           *obj,
                            GDBusMethodInvocation *inv,
                            const gchar           *group_name,
                            const guint            mode,
                            const guint            timeout,
                            G_GNUC_UNUSED gpointer user_data)
{
  NsmErrorStatus_e    retval    = NsmErrorStatus_NotSet;
  gchar              *client_id = NULL;
  const gchar        *bus_name  = NULL;
  gchar              *app_name  = NULL;
  NsmLcCLientDbus    *client    = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  /*reject registration of new interface clients to the "default" group*/
  if(strcmp(group_name, "default") == 0)
  {
    client_id = "";
    retval = NsmErrorStatus_Parameter;
    DLT_LOG_STRING(nsm_main_dlt_ctx,
                   DLT_LOG_ERROR,
                   "NSM: Failed to register client: New IF clients are not allowed to register to the default group");
  }
  else
  {
    /* Parameters ok. Create the client */
    bus_name = g_dbus_method_invocation_get_sender(inv);
    app_name = nsm_lc_client_dbus_common_get_app(nsm_lc_client_dbus_conn, bus_name);

    client = g_new(NsmLcCLientDbus, 1);
    client->id = NULL;
    client->watch_id = 0;

    retval = nsm_lc_client_register(group_name, timeout, mode, app_name, &(client->id));

    if(retval == NsmErrorStatus_Ok)
    {
      nsm_lc_dbus_client_common_add_bus_watch(nsm_lc_client_dbus_conn,
                                              bus_name,
                                              &nsm_lc_client_dbus_name_vanished,
                                              (gpointer) client,
                                              &(client->watch_id));
      g_hash_table_insert(nsm_lc_client_dbus_watch_map, g_strdup(client->id), client);

      client_id = client->id;
    }
    else
    {
      client_id = "";
      g_free(client);
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to register client.");
              DLT_STRING("Error: Group rejected client");
              DLT_STRING("Reason:");  DLT_INT(retval));
    }
    g_free(app_name);
  }

  nsm_shutdown_complete_register_shutdown_client(obj, inv, client_id, retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/**
 * nsm_lc_dbus_if_lifecycle_request_complete:
 * @obj:       DBus object which invoked the method.
 * @inv:       Information about method invocation.
 * @status:    The state with which the client finished a previous shutdown/
 *             run up request.
 * @user_data: Optional user data (not used).
 *
 * Return value: Always %TRUE to signal glib that call was handled.
 *
 * The method is called by Lifecycle clients after they received their
 * LifecycleRequest signal and processed the request.
 */
static gboolean
nsm_lc_dbus_client_request_complete(NsmShutdown           *obj,
                                    GDBusMethodInvocation *inv,
                                    const gchar           *client_id,
                                    const gint             status,
                                    G_GNUC_UNUSED gpointer user_data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  retval = nsm_lc_client_complete(client_id, (NsmErrorStatus_e) status);
  nsm_shutdown_complete_lifecycle_request_complete(obj, inv, retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/**
 * nsm_lc_dbus_if_un_register_lc_client:
 * @obj:       DBus object which invoked the method.
 * @inv:       Information about method invocation.
 * @client_id: Client ID that was returned by %RegisterShutdownClient.
 * @user_data: Optional user data (not used).
 *
 * Return value: Always %TRUE to signal glib that call was handled.
 *
 * A dbus callback function that is called when a client calls
 * UnRegisterShutdownClient.
 */
static gboolean
nsm_lc_dbus_client_un_register(NsmShutdown           *obj,
                               GDBusMethodInvocation *inv,
                               const gchar           *client_id,
                               const guint            modes,
                               G_GNUC_UNUSED gpointer user_data)
{
  NsmErrorStatus_e retval    = NsmErrorStatus_Error;
  guint            new_modes = 0;
  NsmLcCLientDbus *client    = NULL;
  gchar           *hash_key  = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  client = g_hash_table_lookup(nsm_lc_client_dbus_watch_map, client_id);

  if(client != NULL)
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Unregistered lifecycle consumer for modes:");
            DLT_UINT(modes));

    retval = nsm_lc_client_unregister(client_id, modes, &new_modes);

    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Unregistered lifecycle consumer for mode(s).");
            DLT_STRING("Client ID:"); DLT_STRING(client_id);
            DLT_STRING("New mode:"); DLT_UINT(new_modes));

    if(retval == NsmErrorStatus_Ok)
    {
      if(new_modes == NSM_SHUTDOWNTYPE_NOT)
      {
        hash_key = client->id;
        client->id = NULL;
        g_hash_table_remove(nsm_lc_client_dbus_watch_map, hash_key);
        g_free(hash_key);
      }
    }
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: LC: CLIENT: DBUS: UnregisterShutdownClient failed.");
            DLT_STRING("Error:");  DLT_STRING("Failed to unregister client.");
            DLT_STRING("Reason:"); DLT_INT(retval));
  }

  nsm_shutdown_complete_un_register_shutdown_client(obj, inv, retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/**
 * nsm_lc_client_dbus_init:
 *
 * The function will initialize the variables used by the dbus interface.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_init(void)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: LC: CLIENT: DBUS: Initializing dbus binding."));

  nsm_lc_client_dbus_skeleton  = NULL;
  nsm_lc_client_dbus_conn      = NULL;
  nsm_lc_client_dbus_watch_map = NULL;

  nsm_lc_client_dbus_watch_map = g_hash_table_new_full(&g_str_hash,
                                                       &g_str_equal,
                                                       &g_free,
                                                       &nsm_lc_client_dbus_free);

  return NsmErrorStatus_Ok;
}


/**
 * nsm_shutdown_dbus_export_if:
 *
 * The function will export the "Shutdown" dbus interface and connect the
 * callbacks. Please note that the callbacks are attached to the global
 * default context.
 *
 * Return value: %NsmErrorStatus_Ok: Interface exported.
 *               %NsmErrorStatus_DBus: Failed to export interface.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_export_if(GDBusConnection *conn)
{
  GError *error           = NULL;
  NsmErrorStatus_e retval = NsmErrorStatus_Error;

  nsm_lc_client_dbus_conn     = conn;
  g_object_ref(conn);

  nsm_lc_client_dbus_skeleton = nsm_shutdown_skeleton_new();

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: LC: CLient: DBUS: Exporting Shutdown interface."));

  (void) g_signal_connect(nsm_lc_client_dbus_skeleton,
                          "handle-register-shutdown-client",
                          G_CALLBACK(nsm_lc_dbus_client_register),
                          NULL);
  (void) g_signal_connect(nsm_lc_client_dbus_skeleton,
                          "handle-lifecycle-request-complete",
                          G_CALLBACK(nsm_lc_dbus_client_request_complete),
                          NULL);
  (void) g_signal_connect(nsm_lc_client_dbus_skeleton,
                          "handle-un-register-shutdown-client",
                          G_CALLBACK(nsm_lc_dbus_client_un_register),
                          NULL);

  /* Export the interfaces */
  retval = ((g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(
                                           nsm_lc_client_dbus_skeleton),
                                           nsm_lc_client_dbus_conn,
                                           NSM_SHUTDOWN_OBJECT,
                                           &error) == TRUE)
          ? NsmErrorStatus_Ok
          : NsmErrorStatus_Dbus);

  if(retval != NsmErrorStatus_Ok)
  {
    /* Critical error: The interface could not be exported. */
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_ERROR,
        DLT_STRING("NSM: nsm_lc_client_dbus_export_if failed");
        DLT_STRING("Error: Export of nsm_lc_client_dbus_skeleton failed.");
        DLT_STRING("Reason:"); DLT_STRING(((error != NULL)?error->message:"unknown")));
    if(error != NULL)
    {
      g_error_free(error);
    }
  }
  return retval;
}


/**
 * nsm_lc_client_dbus_send_signal:
 * @client_path: A string containing the client path. Must not be %NULL.
 * @mode:        Unsigned integer for the shutdown mode.
 *
 * The function sends out a dbus signal with the parameters (su), where 's'
 * is the client_path string that can be used by clients to add dbus mactches
 * and 'u' is the shutdown mode.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_send_signal(const gchar *client_path,
                               const guint  mode)
{
  nsm_shutdown_emit_lifecycle_request(nsm_lc_client_dbus_skeleton,
                                      client_path,
                                      mode);
  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_dbus_deinit:
 *
 * The function destroys the dbus interface object and resets all internal
 * variables.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_deinit(void)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: LC: CLIENT: DBUS: Deinitializing dbus binding."));

  /* Destroy skeleton if it was exported */
  if(nsm_lc_client_dbus_skeleton != NULL)
  {
    if(nsm_lc_client_dbus_conn != NULL)
    {
      /*This disconnects from all connections, so make sure that our connection is not null.
       *This is a safety,optional check */
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(nsm_lc_client_dbus_skeleton));
    }

    g_object_unref(nsm_lc_client_dbus_skeleton);
    nsm_lc_client_dbus_skeleton = NULL;
  }

  /* Release the dbus connection */
  if(nsm_lc_client_dbus_conn != NULL)
  {
    g_object_unref(nsm_lc_client_dbus_conn);
    nsm_lc_client_dbus_conn = NULL;
  }

  /* Destroy the hash table */
  if(nsm_lc_client_dbus_watch_map != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_watch_map);
    nsm_lc_client_dbus_watch_map = NULL;
  }

  return NsmErrorStatus_Ok;
}

