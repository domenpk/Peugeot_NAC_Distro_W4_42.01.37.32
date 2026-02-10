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
#include "nsm-lc-client-old-dbus.h"    /* Own header   */
#include "nsm-lc-client.h"             /* Call client  */
#include "nsm-lc-client-dbus-common.h" /* Common dbus  */
#include "NodeStateTypes.h"            /* Error values */

/* Generated header files                              */
#include "NodeStateConsumer.h"


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)


/**
 * NsmLcClientDbusOld:
 * @id: String ID that was set when registering the client.
 * @bus_name: Bus name at which the LifecycleConsumer interface is implemented.
 * @obj_path: Object at which the LifecycleConsumer interface is implemented.
 * @timeout:  Store a copy of the timeout value, because old clients have a
 * special, own timeout handling.
 * @mode: Store a copy of the mode, because old clients can register for
 * multiple modes.
 * @pending_source:  Timeout source for pending timer.
 * @watch_id: ID that was given when registering for bus name watching.
 * @cancellable: Cancellable to destroy pending calls when client unregisters.
 *
 * The structure is needed to use an old Lifecycle client with the new
 * interface implementation.
 */
typedef struct
{
  gchar        *id;
  gchar        *bus_name;
  gchar        *obj_path;
  guint         pending_timeout;
  guint         pending_source;
  gpointer      watch_id;
  guint			req_id;
  GCancellable *cancellable;
} NsmLcClientDbusOld;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Common helper functions */
static void     nsm_lc_client_old_dbus_free_client  (     gpointer              data);
static gboolean nsm_lc_client_old_dbus_name_vanished(     gpointer              user_data);
static gboolean nsm_lc_client_dbus_old_pending_timeout(   gpointer              user_data);

/* DBus callback and helper functions for client registration */
static gboolean nsm_lc_client_old_on_register(            NodeStateConsumer     *obj,
                                                          GDBusMethodInvocation *inv,
                                                          const gchar           *bus_name,
                                                          const gchar           *obj_path,
                                                          const guint            modes,
                                                          const guint            timeout,
                                                          gpointer               user_data);

/* DBus callback and helper functions for client completion */
static void nsm_lc_client_dbus_lc_request_finish(        GObject               *source_object,
                                                         GAsyncResult          *res,
                                                         gpointer               user_data);
static gboolean nsm_lc_dbus_client_on_complete(          NodeStateConsumer     *obj,
                                                         GDBusMethodInvocation *inv,
                                                         const guint            req_id,
                                                         const gint             status,
                                                         gpointer               user_data);

/* DBus callback and helper functions for client unregister */
static gboolean nsm_lc_dbus_client_on_un_register(       NodeStateConsumer     *obj,
                                                         GDBusMethodInvocation *inv,
                                                         const gchar           *bus_name,
                                                         const gchar           *obj_path,
                                                         const guint            modes,
                                                         gpointer               user_data);

/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Hash table that maps bus names NsmLcDbusClientBus objects */
static GDBusConnection *nsm_lc_client_old_dbus_conn    = NULL;
static GHashTable      *nsm_lc_client_old_dbus_clients = NULL;
static guint            req_id_cnt                     = 1;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nsm_lc_client_old_dbus_free_client:
 * @data: Points to a NsmLcClientDbusOld client.
 *
 * Free function for a hash table value (NsmLcClientDbusOld) in
 * nsm_lc_client_old_dbus_clients.
 */
static void
nsm_lc_client_old_dbus_free_client(gpointer data)
{
  NsmLcClientDbusOld *client    = (NsmLcClientDbusOld*) data;
  guint               new_modes = 0;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_DEBUG,
          DLT_STRING("NSM: Freeing old dbus client.");
          DLT_STRING("Id:");          DLT_STRING(client->id);
          DLT_STRING("Bus name:");    DLT_STRING(client->bus_name);
          DLT_STRING("Obj path:");    DLT_STRING(client->obj_path);
          DLT_STRING("Pending:");     DLT_UINT(client->pending_source);
          DLT_STRING("Cancellable:"); DLT_UINT((uintptr_t)client->cancellable);
          DLT_STRING("Watch:");       DLT_UINT((uintptr_t)client->watch_id));

  if(client->id != NULL)
  {
    nsm_lc_client_unregister(client->id, NSM_SHUTDOWN_TYPE_ALL, &new_modes);
    g_free(client->id);
  }

  g_free(client->bus_name);
  g_free(client->obj_path);

  /* Remove a pending timer */
  if(client->pending_source != 0)
  {
    g_source_remove(client->pending_source);
  }

  if(client->cancellable != NULL)
  {
    g_cancellable_cancel(client->cancellable);
  }

  if(client->watch_id != 0)
  {
    nsm_lc_client_dbus_common_remove_bus_watch(client->watch_id);
  }

  g_free(client);
}


/**
 * nsm_lc_client_old_dbus_name_vanished:
 * @user_data:  Optional user data. Client whose dbus name vanished.
 *
 * This callback function is called when a bus name vanished. It will unregister
 * the client.
 */
static gboolean
nsm_lc_client_old_dbus_name_vanished(gpointer user_data)
{
  NsmLcClientDbusOld *client   = (NsmLcClientDbusOld*) user_data;
  gchar              *hash_key = NULL;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Bus for client vanished.");
          DLT_STRING("Id:");          DLT_STRING(client->id);
          DLT_STRING("Bus name:");    DLT_STRING(client->bus_name);
          DLT_STRING("Obj path:");    DLT_STRING(client->obj_path);
          DLT_STRING("Pending:");     DLT_UINT(client->pending_source);
          DLT_STRING("Cancellable:"); DLT_UINT((uintptr_t)client->cancellable);
          DLT_STRING("Watch:");       DLT_UINT((uintptr_t)client->watch_id));

  /* To avoid races unregister before freeing the client! */
  nsm_lc_client_unregister(client->id, NSM_SHUTDOWN_TYPE_ALL, NULL);

  client->watch_id = 0;

  hash_key   = client->id;
  client->id = NULL;
  g_hash_table_remove(nsm_lc_client_old_dbus_clients, hash_key);
  g_free(hash_key);

  return FALSE; /* The bus callback should not be kept */
}


/**
 * nsm_lc_client_dbus_old_pending_timeout:
 * @user_data: Pointer to the client whose pending was not confirmed.
 *
 * The function will be called when the pending state for an old Lifecycle
 * client timed out.
 */
static gboolean
nsm_lc_client_dbus_old_pending_timeout(gpointer user_data)
{
  NsmLcClientDbusOld *client = (NsmLcClientDbusOld*) user_data;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Pending client timed out.");
          DLT_STRING("Id:");          DLT_STRING(client->id);
          DLT_STRING("Bus name:");    DLT_STRING(client->bus_name);
          DLT_STRING("Obj path:");    DLT_STRING(client->obj_path);
          DLT_STRING("Pending:");     DLT_UINT(client->pending_source);
          DLT_STRING("Cancellable:"); DLT_UINT((uintptr_t)client->cancellable);
          DLT_STRING("Watch:");       DLT_UINT((uintptr_t)client->watch_id));

  client->pending_source = 0;
  nsm_lc_client_complete(client->id, NsmErrorStatus_Error);

  return FALSE;
}


/**
 * nsm_lc_client_dbus_old_get_client:
 * @bus_anme: Bus name of the client that is searched.
 * @obj_path: Obj path of the client that is searched.
 *
 * The function checks if the client is already in the has table.
 *
 * Return value: Pointer to the client or %NULL if client not found.
 */
static NsmLcClientDbusOld*
nsm_lc_client_dbus_old_get_client(const gchar *bus_name,
                                  const gchar *obj_path)
{
  GHashTableIter     iter;
  NsmLcClientDbusOld *find_client = NULL;
  NsmLcClientDbusOld *hash_client = NULL;

  /* for all bus names */
  g_hash_table_iter_init(&iter, nsm_lc_client_old_dbus_clients);
  while(   (find_client == NULL)
        && (g_hash_table_iter_next(&iter, NULL, (gpointer) &hash_client) == TRUE))
  {
    if(   (g_strcmp0(hash_client->bus_name, bus_name) == 0)
       && (g_strcmp0(hash_client->obj_path, obj_path) == 0))
    {
      find_client = hash_client;
    }
  }

  return find_client;
}


/**
 * nsm_lc_client_old_on_register:
 * obj: Consumer object.
 * inv: Method invocation object.
 * bus_name: Bus name where LifecycleConsuemr interface is implemented.
 * obj_path: Path where LifecycleConsuemr interface is implemented.
 * mode: Shutdown mode for which the client registered.
 * timeout: Timeout value for LifecycleRequests.
 *
 * The dbus callback when an application calls RegisterShutdownClient.
 *
 * Return value: Always %TRUE to signal glib that call was handled.
 */
static gboolean
nsm_lc_client_old_on_register(NodeStateConsumer     *obj,
                              GDBusMethodInvocation *inv,
                              const gchar           *bus_name,
                              const gchar           *obj_path,
                              const guint            modes,
                              const guint            timeout,
                              G_GNUC_UNUSED gpointer user_data)
{
  NsmErrorStatus_e    retval           = NsmErrorStatus_NotSet;
  gchar              *app_name         = NULL;
  guint               new_modes        = NSM_SHUTDOWNTYPE_NOT;
  NsmLcClientDbusOld *client           = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  if(   (g_dbus_is_name(bus_name)           == TRUE)
     && (g_variant_is_object_path(obj_path) == TRUE))
  {
    client = nsm_lc_client_dbus_old_get_client(bus_name,
                                               obj_path);
    if(client == NULL)
    {
      app_name = nsm_lc_client_dbus_common_get_app(nsm_lc_client_old_dbus_conn,
                                                   bus_name);
      /* Register client for (new) mode */
      client = g_new(NsmLcClientDbusOld, 1);
      client->bus_name = g_strdup(bus_name);
      client->obj_path = g_strdup(obj_path);
      client->pending_timeout = timeout;
      client->pending_source = 0;
      client->watch_id = 0;
      client->req_id = req_id_cnt++;		/* Generate unique id */
      client->cancellable = NULL;

      /* Client will be automatically unregistered if its bus name vanishes. */
      nsm_lc_dbus_client_common_add_bus_watch(nsm_lc_client_old_dbus_conn,
                                              bus_name,
                                              &nsm_lc_client_old_dbus_name_vanished,
                                              (gpointer) client,
                                              &client->watch_id);

      /* For the default group nothing should go wrong. */
      (void) nsm_lc_client_register("default", timeout, modes, app_name, &client->id);
      g_hash_table_insert(nsm_lc_client_old_dbus_clients, g_strdup(client->id), client);

      /* A new client registered */
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING("NSM: Registered new lifecycle consumer.");
                                        DLT_STRING("Bus name:"); DLT_STRING(bus_name);
                                        DLT_STRING("Obj name:"); DLT_STRING(obj_path);
                                        DLT_STRING("Timeout:" ); DLT_UINT(timeout);
                                        DLT_STRING("Mode(s):");  DLT_UINT(modes);
                                        DLT_STRING("App:");      DLT_STRING(app_name));
      g_free(app_name);
    }
    else
    {
      /* This string came always in the old implementation. So it does here. */
      client->pending_timeout = timeout;

      nsm_lc_client_set_mode_and_timeout(client->id,
                                         modes,
                                         timeout,
                                         &new_modes);

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Changed lifecycle consumer registration.");
              DLT_STRING("Bus name:"); DLT_STRING(bus_name);
              DLT_STRING("Obj name:"); DLT_STRING(obj_path);
              DLT_STRING("Timeout:" ); DLT_UINT(timeout);
              DLT_STRING("Registered Mode(s):");  DLT_UINT(new_modes);
              DLT_STRING("App:");      DLT_STRING(app_name));
    }

    retval = NsmErrorStatus_Ok;
  }
  else
  {
    /* In libdbus 1.6.4 it has been observed that the dbus-daemon disconnects
     * us from the bus when we try to perform a call with an invalid object
     * path. Therefore ignore the registration and return an error.
     */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to register Lifecycle client.");
            DLT_STRING("Error: Invalid bus name or object path.");
            DLT_STRING("Bus name:");      DLT_STRING(bus_name);
            DLT_STRING("Obj path:");      DLT_STRING(obj_path);
            DLT_STRING("Shutdown type:"); DLT_UINT(modes);
            DLT_STRING("Timeout:");       DLT_UINT(timeout));
  }

  node_state_consumer_complete_register_shutdown_client(obj,inv, (gint) retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/**
 * nsm_lc_client_dbus_lc_request_finish:
 *
 * @source_object: Object on which call was finished.
 * @res: Result
 * @user_data: Optional user data. The client that was called. Only valid in
 * case the asynchronous call was not cancelled.
 *
 * The callback function for the asynchronous invocation of the consumers
 * LifecycleRequest method.
 *
 * Return value: Always %TRUE to signal glib that call was handled.
 */
static
void nsm_lc_client_dbus_lc_request_finish(G_GNUC_UNUSED GObject *source_object,
                                          GAsyncResult          *res,
                                          gpointer               user_data)
{
  GVariant           *var_retval       = NULL;
  GError             *error            = NULL;
  NsmErrorStatus_e    lc_client_retval = NsmErrorStatus_NotSet;
  NsmLcClientDbusOld *client           = (NsmLcClientDbusOld*) user_data;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  var_retval = g_dbus_connection_call_finish(nsm_lc_client_old_dbus_conn,
                                             res,
                                             &error);
  if(error == NULL)
  {
    g_variant_get(var_retval, "(i)", (gint*) &lc_client_retval);

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                        DLT_STRING("NSM: Called lifecycle client.");
                        DLT_STRING("Return Value:"), DLT_INT((gint) lc_client_retval);
                        DLT_STRING("Bus name:");     DLT_STRING(client->bus_name);
                        DLT_STRING("Obj path:");     DLT_STRING(client->obj_path));

    if(lc_client_retval != NsmErrorStatus_ResponsePending)
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: LC client completed."));
      nsm_lc_client_complete(client->id, lc_client_retval);
    }
    else
    {
      /* Client returned pending. Start timer to wait for final result. */
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Pending received from LC client.");
              DLT_STRING("Bus name:");      DLT_STRING(client->bus_name);
              DLT_STRING("Obj path:");      DLT_STRING(client->obj_path);
              DLT_STRING("Timeout:");       DLT_UINT(client->pending_timeout));

      client->pending_source = g_timeout_add(client->pending_timeout,
                                             &nsm_lc_client_dbus_old_pending_timeout,
                                             client);
    }
  }
  else
  {
    /* If the call was canccelled, the object was destroyed!
     * Don't dereference the client pointer that came with user_data
     */
    if(g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED) == FALSE)
    {
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_ERROR,
                          DLT_STRING("Failed to call lifecycle client.");
                          DLT_STRING("Bus name:"); DLT_STRING(client->bus_name);
                          DLT_STRING("Obj path:"); DLT_STRING(client->obj_path);
                          DLT_STRING("Error:");    DLT_STRING(error->message));
      nsm_lc_client_complete(client->id, NsmErrorStatus_Error);
    }

    g_error_free(error);
  }

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));
}


/**
 * nsm_lc_client_dbus_old_clients_equal:
 *
 * @key: Key value from hash table to compare.
 * @value: value pointer from hash table to compare.
 * @user_data: Optional user data. Client that is searched for.
 *
 * The function is used as a helper to find a client in
 * nsm_lc_dbus_client_on_complete().
 */
static gboolean
nsm_lc_client_dbus_old_clients_equal(G_GNUC_UNUSED gpointer key,
                                     gpointer               value,
                                     gpointer               user_data)
{
  return (((NsmLcClientDbusOld*)value)->req_id == *(guint*)user_data);
}


/**
 * nsm_lc_dbus_client_on_complete:
 * @obj: Consumer object on which LifecycleRequestComplete was called.
 * @inv: DBus method invocation.
 * @req_id: Address of the client that completes the request.
 * @status: Status of the client.
 * @user_data: Optional user data (not used).
 *
 * The dbus callback when a Lifecycle client calls LifecycleRequestComplete.
 */
static gboolean
nsm_lc_dbus_client_on_complete(NodeStateConsumer     *obj,
                               GDBusMethodInvocation *inv,
                               const guint            req_id,
                               const gint             status,
                               G_GNUC_UNUSED gpointer user_data)
{
  NsmErrorStatus_e    retval    = NsmErrorStatus_NotSet;
  NsmLcClientDbusOld *client    = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  client = (NsmLcClientDbusOld*) g_hash_table_find(nsm_lc_client_old_dbus_clients,
                                                   nsm_lc_client_dbus_old_clients_equal,
                                                   (const gpointer)&req_id);

  if(client != NULL)
  {
    if(client->pending_source != 0)
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: LifecycleRequestComplete called by expected client."));

      retval = NsmErrorStatus_Ok;

      g_source_remove(client->pending_source);
      client->pending_source = 0;
      nsm_lc_client_complete(client->id, status);
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Pending called for not pending client.");
              DLT_STRING("Bus:"); DLT_STRING(client->bus_name));
    }
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: LifecycleRequestComplete called by unexpected client or without pending."));
    retval = NsmErrorStatus_Error;
  }

  node_state_consumer_complete_lifecycle_request_complete(obj, inv, (gint) retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/**
 * nsm_lc_dbus_client_on_un_register:
 * @obj: Consumer object on which UnregisterLifecycleClient was called.
 * @inv: DBus method invocation.
 * @bus_name: Bus name of the client that wants to unregister.
 * @obj_path: Obj path of the client that wants to unregister.
 * @modes: Modes for which the client wants to unregister.
 * @user_data: Optional user data (not used).
 *
 * DBus callback when UnregisterLifecycleClient is called.
 */
static gboolean
nsm_lc_dbus_client_on_un_register(NodeStateConsumer     *obj,
                                  GDBusMethodInvocation *inv,
                                  const gchar           *bus_name,
                                  const gchar           *obj_path,
                                  const guint            modes,
                                  G_GNUC_UNUSED gpointer user_data)
{
  NsmLcClientDbusOld *client        = NULL;
  NsmErrorStatus_e    retval        = NsmErrorStatus_NotSet;
  guint               new_modes     = 0;
  gchar              *hash_key      = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  client = nsm_lc_client_dbus_old_get_client(bus_name, obj_path);

  if(client != NULL)
  {
    /* The client found in the list. Change the registered shutdown mode */
    retval = nsm_lc_client_unregister(client->id, modes, &new_modes);

    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Unregistered lifecycle consumer for mode(s).");
            DLT_STRING("Bus name:"); DLT_STRING(bus_name);
            DLT_STRING("Obj name:"); DLT_STRING(obj_path);
            DLT_STRING("New mode:"); DLT_UINT(new_modes));

    if(retval == NsmErrorStatus_Ok)
    {
      if(new_modes == NSM_SHUTDOWNTYPE_NOT)
      {
        /* We are already removed as a LC client. Forget the client ID. Set it
         * to %NULL to not call unregister another time during destruction.
         */
        hash_key = client->id;
        client->id = NULL;
        g_hash_table_remove(nsm_lc_client_old_dbus_clients, hash_key);
        g_free(hash_key);
      }
    }
  }
  else
  {
    /* Warning: The client could not be found in the list of clients. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to unregister Lifecycle consumer.");
            DLT_STRING("Bus name:");  DLT_STRING(bus_name);
            DLT_STRING("Obj path:");  DLT_STRING(obj_path);
            DLT_STRING("Mode(s):");   DLT_INT(modes));
  }

  node_state_consumer_complete_un_register_shutdown_client(obj, inv, (gint) retval);

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return TRUE;
}


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/**
 * nsm_lc_client_old_dbus_init:
 *
 * Initialize the handling for version one dbus clients.
 */
NsmErrorStatus_e
nsm_lc_client_dbus_old_init(void)
{
  nsm_lc_client_old_dbus_conn = NULL;
  nsm_lc_client_old_dbus_clients = g_hash_table_new_full(&g_str_hash,
                                                         &g_str_equal,
                                                         &g_free,
                                                         &nsm_lc_client_old_dbus_free_client);
  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_old_dbus_setup_callbacks:
 * @consumer_obj: Consumer object to which the callback are attached.
 *
 * The function attaches the callbacks required for Lifecycle client handling
 * to the consumer object. The callbacks will be attached to the default
 * context.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_old_dbus_setup_callbacks(GDBusConnection   *conn,
                                       NodeStateConsumer *consumer_obj)
{
  nsm_lc_client_old_dbus_conn = conn;
  g_object_ref(nsm_lc_client_old_dbus_conn);

  (void) g_signal_connect(consumer_obj,
                          "handle-register-shutdown-client",
                          G_CALLBACK(nsm_lc_client_old_on_register),
                          NULL);
  (void) g_signal_connect(consumer_obj,
                          "handle-lifecycle-request-complete",
                          G_CALLBACK(nsm_lc_dbus_client_on_complete),
                          NULL);
  (void) g_signal_connect(consumer_obj,
                          "handle-un-register-shutdown-client",
                          G_CALLBACK(nsm_lc_dbus_client_on_un_register),
                          NULL);

  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_old_dbus_call:
 * @client_id: Client that should be called.
 * @mode: Mode (shutdown or runup).
 *
 * Call a client.
 */
NsmErrorStatus_e
nsm_lc_client_old_dbus_call(const gchar *client_id,
                            const guint  timeout,
                            const guint  mode)
{
  NsmLcClientDbusOld *client = NULL;
  NsmErrorStatus_e    retval = NsmErrorStatus_NotSet;

  client = g_hash_table_lookup(nsm_lc_client_old_dbus_clients, client_id);

  if(client != NULL)
  {
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
            DLT_STRING("NSM: Calling lifecycle client.");
            DLT_STRING("Bus name:");     DLT_STRING(client->bus_name);
            DLT_STRING("Obj path:");     DLT_STRING(client->obj_path);
            DLT_STRING("Client:");       DLT_UINT((uintptr_t)client);
            DLT_STRING("ShutdownType:"); DLT_UINT(mode);
            DLT_STRING("Timeout:");      DLT_UINT(timeout));

    retval = NsmErrorStatus_Ok;
    client->cancellable = g_cancellable_new();

    g_dbus_connection_call(nsm_lc_client_old_dbus_conn,
                           client->bus_name,
                           client->obj_path,
                           "org.genivi.NodeStateManager.LifeCycleConsumer",
                           "LifecycleRequest",
                           g_variant_new("(uu)",
                                         mode,
                                         client->req_id),
                           (GVariantType*) "(i)",
                           G_DBUS_CALL_FLAGS_NO_AUTO_START,
                           timeout,
                           client->cancellable,
                           &nsm_lc_client_dbus_lc_request_finish,
                           client);
  }
  else
  {
    retval = NsmErrorStatus_Error;

    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("Unknown client.");
            DLT_STRING("Id:"); DLT_STRING(client_id));
  }

  return retval;
}


/**
 * nsm_lc_client_old_dbus_deinit:
 *
 * Deinitialize the handling for version one dbus clients.
 */
NsmErrorStatus_e
nsm_lc_client_old_dbus_deinit(void)
{
  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
          DLT_STRING("NSM: Deinitializing old dbus client interface."));

  if(nsm_lc_client_old_dbus_clients != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_old_dbus_clients);
    nsm_lc_client_old_dbus_clients = NULL;
  }

  if(nsm_lc_client_old_dbus_conn != NULL)
  {
    g_object_unref(nsm_lc_client_old_dbus_conn);
  }

  return NsmErrorStatus_Ok;
}
