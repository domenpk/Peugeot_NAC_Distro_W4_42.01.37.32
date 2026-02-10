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

/* System header files                                      */
#include <dlt.h>     /* Use DLt traces                      */
#include <gio/gio.h> /* GObjects                            */
#include <glib.h>    /* GTypes                              */

/* Own header files                                         */
#include "nsm-lc-client.h"             /* Own header        */
#include "nsm-lc-client-dbus-common.h" /* common dbus stuff */
#include "nsm-lc-client-dbus.h"        /* new dbus clients  */
#include "nsm-lc-client-old-dbus.h"    /* old dbus clients  */
#include "nsm-lc-group.h"              /* Call groups       */
#include "NodeStateTypes.h"            /* NSM error values  */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Callback when a client times out */
static gboolean nsm_lc_client_confirm_timeout        (gpointer user_data);

/* Helper functions */
static void     nsm_lc_client_free                   (gpointer data);
static void     nsm_lc_client_start_call_for_state   (gpointer data,
                                                      gpointer user_data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Template for the signal to shut down a specific client */
#define NSM_LC_CLIENT_ID_TEMPLATE "/%s/%p/"

/* Hash table with id/client key value pairs. We just get a client_id string
 * from dbus that we often have to map to a client.
 */
static GHashTable *nsm_lc_clients_table = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nsm_lc_client_confirm_timeout:
 * @user_data: Pointer to the client whose LifecycleRequest was not confirmed.
 *
 * The function will be called when a clients LifecycleRequest timed out.
 */
static gboolean
nsm_lc_client_confirm_timeout(gpointer user_data)
{
  NsmLcClient *client = (NsmLcClient*) user_data;

  client->tm_source = 0;
  nsm_lc_client_complete(client->id, NsmErrorStatus_Error);

  /* Return FALSE to destroy the timeout */
  return FALSE;
}


/**
 * nsm_lc_client_free:
 * @data: Pointer to a NsmLcCLient object.
 *
 * The function frees the memory allocated by a NsmLcClient. It is called
 * as the "destroy function" when a client is removed from the hash table
 * nsm_lc_clients_table.
 */
static void
nsm_lc_client_free(gpointer data)
{
  NsmLcClient *client = (NsmLcClient*) data;

  /* Remove the client from the group */
  if(client->group != NULL)
  {
    nsm_lc_group_remove_client(client);
  }

  /* Stop timeouts if they are pending */
  if(client->tm_source != 0)
  {
    g_source_remove(client->tm_source);
    client->tm_source = 0;
  }

  g_free(client->id);
  g_free(client->app);
  g_free(client);
}


/**
 * nsm_lc_client_start_call_for_state:
 * @client: Pointer to the client whose state should change.
 * @user_data: Points to the mode that is requested for this client.
 *
 * The function changes the mode of the Lifecycle client and starts a timer.
 * It is used as callback to start all clients for a group shutdown (see
 * nsm_lc_client_broadcast() and for single clients from nsm_lc_client_send().
 */
static void
nsm_lc_client_start_call_for_state(gpointer data,
                                   gpointer user_data)
{
  NsmLcClient *client      = (NsmLcClient*) data;
  guint       *mode        = (guint*) user_data;

  /* Set the requested mode */
  client->mode_requested = (*mode);
  client->mode_confirmed &= ~(*mode);

  /* Install a timeout source (to the default context) */
  client->tm_source = g_timeout_add(client->timeout,
                                    &nsm_lc_client_confirm_timeout,
                                    client);

  (void) nsm_lc_client_dbus_send_signal(client->id, *mode);

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: LC: CLIENT: Lifecycle timeout started.");
          DLT_STRING("App:"); DLT_STRING(client->app));
}


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/

/**
 * nsm_lc_client_init:
 *
 * The function will initialize the internal variables used to handle
 * Lifecycle clients.
 *
 * Return value: Currently always %NsmErrorStatus_e.
 */
NsmErrorStatus_e
nsm_lc_client_init(void)
{
  /* Create the hash table to easily map client_id to client objects */
  nsm_lc_clients_table = g_hash_table_new_full(&g_str_hash,
                                               &g_str_equal,
                                               &g_free,
                                               &nsm_lc_client_free);

  /* Initialize the common dbus functionality. It is used by old and new clients */
  nsm_lc_client_dbus_common_init();

  /* Initialize the new dbus subsystem. It forwards the client calls to us. */
  nsm_lc_client_dbus_init();

  /* Initialize the old dbus subsystem. It forwards the client calls to us. */
  nsm_lc_client_dbus_old_init();

  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_new:
 *
 * @group_name: Name of the group that the client shall belong to.
 * @timeout:    Timeout for the client in [ms].
 * @mode:       Shutdown mode for which the client registers.
 * @app_name:   Application to which the client belongs to.
 * @client_id:  Out parameter. ID of the newly created client.
 *
 * The function creates a new Lifecycle client object and registers it for its
 * shutdown group.
 *
 * Return value: %NsmErrorStatus_Ok: Client was registered. Otherwise and error
 * based on %NsmErrorStatus_e.
 */
NsmErrorStatus_e
nsm_lc_client_register(const gchar  *group_name,
                       const guint   timeout,
                       const guint   mode,
                       const gchar  *app_name,
                       gchar       **client_id)
{
  NsmLcClient      *client = NULL;
  NsmErrorStatus_e  retval = NsmErrorStatus_Error;

  client = g_new(NsmLcClient, 1);
  client->group           = NULL;
  client->app             = g_strdup(app_name);
  client->tm_source       = 0;
  client->timeout         = timeout;
  client->mode_registered = mode;
  client->mode_requested  = NSM_SHUTDOWNTYPE_NOT;
  client->mode_confirmed  = NSM_SHUTDOWNTYPE_NOT;
  client->id              = g_strdup_printf(NSM_LC_CLIENT_ID_TEMPLATE,
                            group_name,
                            client);

  retval = nsm_lc_group_add_client(group_name, client);

  if(retval == NsmErrorStatus_Ok)
  {
    /* The group accepted the client */
    *client_id = g_strdup(client->id);
    g_hash_table_insert(nsm_lc_clients_table, g_strdup(client->id), client);

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                        DLT_STRING("NSM: Registered new lifecycle consumer.");
                        DLT_STRING("Group:");   DLT_STRING(group_name);
                        DLT_STRING("App:");     DLT_STRING(client->app);
                        DLT_STRING("Mode:");    DLT_UINT(client->mode_registered);
                        DLT_STRING("Timeout:"); DLT_UINT(client->timeout));
  }
  else
  {
    /* The group rejected the client */
    nsm_lc_client_free((gpointer) client);
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_ERROR,
                        DLT_STRING("NSM: Failed to register new lifecycle consumer.");
                        DLT_STRING("Error: Could not register for group.");
                        DLT_STRING("Group:");   DLT_STRING(group_name);
                        DLT_STRING("App:");     DLT_STRING(client->app);
                        DLT_STRING("Mode:");    DLT_UINT(client->mode_registered);
                        DLT_STRING("Timeout:"); DLT_UINT(client->timeout));
  }

  return retval;
}


/**
 * nsm_lc_client_broadcast:
 *
 * @group: Group for which the LifecycleRequest signal should be send.
 * @mode:  Shutdown mode
 *
 * The function sends a broadcast signal that is received by all clients
 * (see dbus argpath handling) in the group.
 *
 * Return value: Currently always %TRUE.
 */
NsmErrorStatus_e
nsm_lc_client_broadcast(const NsmLcGroup* group,
                        const guint       mode)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Shutting down group.");
          DLT_STRING("Group:"); DLT_STRING(group->name));

  /* Set all clients to (fast) shutting down or run up and start timer */
  g_list_foreach(group->clients,
                 &nsm_lc_client_start_call_for_state,
                 (gpointer) &mode);

  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_send:
 *
 * @client:  Pointer to the client for which a signal should be send.
 * @mode:    Shutdown mode for the LifecycleRequest signal.
 *
 * The function sends a client specific dbus signal on whose first parameter
 * the client should have added a dbus match (see dbus argpath handling).
 * In addition, the function install a timeout callback that is started in
 * case the client doesn't not confirm the signal reception within the given
 * time.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_send(NsmLcClient *client,
                   const guint  mode)
{
  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                      DLT_STRING("NSM: Calling Lifecycle client.");
                      DLT_STRING("Group:");   DLT_STRING(client->group->name);
                      DLT_STRING("App:");     DLT_STRING(client->app);
                      DLT_STRING("Mode:");    DLT_UINT(client->mode_registered);
                      DLT_STRING("Timeout:"); DLT_UINT(client->timeout));

  if(g_strcmp0(client->group->name, "default") == 0)
  {
    client->mode_requested = mode;
    client->mode_confirmed &= ~mode;

    /* Send dbus signal that should wake up the client */
    nsm_lc_client_old_dbus_call(client->id, client->timeout, mode);
  }
  else
  {
    /* Send signal to (fast) shutting down or run up and start timer */
    nsm_lc_client_start_call_for_state(client, (gpointer) &mode);
  }

  return NsmErrorStatus_Ok;
}

/**
 * nsm_lc_client_set_mode:
 * client_id: ID of the client whose mode should be set.
 * mode: New shutdown mode of the client
 *
 * The function is only implemented for backward compatibility with the old NSM
 * interface.
 */
NsmErrorStatus_e
nsm_lc_client_set_mode(const gchar *client_id,
                       const guint  mode)
{
  NsmLcClient *client = NULL;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: LC: CLIENT: nsm_lc_client_set_mode called."));

  client = (NsmLcClient*) g_hash_table_lookup(nsm_lc_clients_table, client_id);
  client->mode_registered = mode;

  return NsmErrorStatus_Ok;
}


/**
 * nsm_lc_client_set_mode_and_timeout:
 * @client_id: ID of the client whose mode and timeout should be set.
 * @add_modes: Additional modes to be set.
 * @timeout: New timeout value.
 * @new_modes: Out parameter. New mode value, after setting additional modes.
 *
 * The function is only implemented for backward compatibility with the old NSM
 * interface.
 */
NsmErrorStatus_e
nsm_lc_client_set_mode_and_timeout(const gchar *client_id,
                                   const guint  add_modes,
                                   const guint  timeout,
                                   guint       *new_modes)
{
  NsmLcClient *client = NULL;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  client = (NsmLcClient*) g_hash_table_lookup(nsm_lc_clients_table, client_id);
  client->timeout = timeout;
  client->mode_registered |= add_modes;
  *new_modes = client->mode_registered;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return NsmErrorStatus_Ok;
}




/**
 * nsm_lc_client_complete:
 *
 * @client_id: Id of the client that confirmed.
 * @status:    Status of processing the LifecycleRequest signal.
 *
 * The function is called by clients that received a LifecycleRequest signal to
 * confirm its reception and processing.
 *
 * Return value: Currently always %NsmErrorStatus_Ok.
 */
NsmErrorStatus_e
nsm_lc_client_complete(const gchar            *client_id,
                       const NsmErrorStatus_e  status)
{
  NsmLcClient      *client = NULL;
  NsmErrorStatus_e  retval = NsmErrorStatus_Error;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  client = (NsmLcClient*) g_hash_table_lookup(nsm_lc_clients_table, client_id);

  if(client != NULL)
  {
    if(client->mode_requested != NSM_SHUTDOWNTYPE_NOT)
    {
      client->mode_confirmed |= client->mode_requested;
      client->mode_requested  = NSM_SHUTDOWNTYPE_NOT;

      if(status == NsmErrorStatus_Ok)
      {
        DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                            DLT_STRING("NSM: Successfully called lifecycle client.");
                            DLT_STRING("App:"); DLT_STRING(client->app);
                            DLT_STRING("ID:"); DLT_STRING(client->id));
      }
      else
      {
        DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_WARN,
                            DLT_STRING("NSM: Failed to call lifecycle client.");
                            DLT_STRING("Return Value:"), DLT_INT((gint) status);
                            DLT_STRING("App:"); DLT_STRING(client->app);
                            DLT_STRING("ID:"); DLT_STRING(client->id));
      }

      if(client->tm_source != 0)
      {
        g_source_remove(client->tm_source);
        client->tm_source = 0;
      }

      retval = nsm_lc_group_complete_client(client);

      if(retval != NsmErrorStatus_Ok)
      {
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NSM: LC: CLIENT: nsm_lc_client_complete failed.");
                DLT_STRING("Error:");  DLT_STRING("Notify client group failed.");
                DLT_STRING("Reason:"); DLT_INT(retval));
      }
    }
    else
    {
      retval = NsmErrorStatus_Parameter;
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                          DLT_STRING("NSM: Unexpected client completion.");
                          DLT_STRING("App:"); DLT_STRING(client->app);
                          DLT_STRING("ID:"); DLT_STRING(client->id));
    }
  }
  else
  {
    /* There is no client for the passed client_id */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: LC: CLIENT: nsm_lc_client_complete failed.");
            DLT_STRING("Error:"); DLT_STRING("Unknown client.");
            DLT_STRING("Client ID:"); DLT_STRING(client_id));
  }

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG, DLT_STRING(G_STRLOC));

  return retval;
}


/**
 * nsm_lc_client_unregister:
 *
 * @client_id: Id of the client wants to unregister.
 *
 * The function is called when a cleint wants to unregister.
 *
 * Return value: Currently always %TRUE.
 */
NsmErrorStatus_e
nsm_lc_client_unregister(const gchar *client_id,
                         const guint  modes,
                         guint       *new_modes)
{
  NsmLcClient      *client = NULL;
  NsmErrorStatus_e  retval = NsmErrorStatus_Error;

  client = (NsmLcClient*) g_hash_table_lookup(nsm_lc_clients_table, client_id);

  if(client != NULL)
  {
    retval = NsmErrorStatus_Ok;

    client->mode_registered &= ~(modes);

    if(new_modes != NULL)
    {
      *new_modes = client->mode_registered;
    }

    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Unregistered lifecycle consumer for mode(s).");
            DLT_STRING("App:");      DLT_STRING(client->app);
            DLT_STRING("Group:");    DLT_STRING(client->group->name);
            DLT_STRING("New mode:"); DLT_UINT(client->mode_registered));

    if(client->mode_registered == NSM_SHUTDOWNTYPE_NOT)
    {
      /* Remove the client from the group */
      nsm_lc_group_remove_client(client);
      client->group = NULL;
      g_hash_table_remove(nsm_lc_clients_table, client_id);
    }
  }
  else
  {
    /* There is no client for the passed client_id */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: LC: CLIENT: nsm_lc_client_unregister failed.");
            DLT_STRING("Error:"); DLT_STRING("Unknown client.");
            DLT_STRING("Client ID:"); DLT_STRING(client_id));
  }

  return retval;
}


/**
 * nsm_lc_client_deinit:
 *
 * The function destroys all allocated Lifecycle clients and resets internally
 * used variables.
 */
NsmErrorStatus_e
nsm_lc_client_deinit()
{
  /* Deinitialize the old dbus subsystem. It forwards the client calls to us. */
  nsm_lc_client_old_dbus_deinit();

  /* Deinitialize the new dbus subsystem. It forwards the client calls to us. */
  nsm_lc_client_dbus_deinit();

  /* Deinitialize the common dbus functionality. It is used by old and new clients */
  nsm_lc_client_dbus_common_deinit();

  g_hash_table_destroy(nsm_lc_clients_table);
  nsm_lc_clients_table = NULL;

  return NsmErrorStatus_Ok;
}
