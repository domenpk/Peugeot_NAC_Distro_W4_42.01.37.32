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
 * SECTION:nhm-nsm
 * @title: NodeHealthMonitor (NHM) to NodeStateManager (NSM)
 * @short_description: Realize communication between NHM and NSM
 *
 * This section is to connect the NHM to the NSM. In the file,
 * the client registration and calls to the NSM are realized.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                                                    */
#include "../inc/NodeHealthMonitor.h"    /* NHM dbus defines                 */
#include "nhm-nsm.h"                     /* Own header                       */
#include "nhm-helper.h"                  /* NHM helper functions             */
#include "nhm-main.h"                    /* nhm_main_exit_mainloop           */

/* System header files                                                       */
#include <stddef.h>                      /* NULL                             */
#include <gio/gio.h>                     /* Use gdbus                        */
#include <glib.h>                        /* gtypes                           */
#include <dlt.h>                         /* DLT traces                       */
#include <NodeStateTypes.h>              /* NSM types for dbus comm.         */
#include <stdlib.h>                      /* Use EXIT_FAILURE                 */

/* Generated header files                                                    */
#include "../gen/nsm-dbus-lc-consumer.h" /* LC consumer interface of NSM     */
#include "../gen/nsm-dbus-lc-control.h"  /* LC control  interface of NSM     */
#include "../gen/nsm-dbus-consumer.h"    /* consumer    interface of NSM     */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

/* Definitions to register LC consumer interface */
#define NHM_LC_CLIENT_OBJ     "/org/genivi/NodeHealthMonitor/LifecycleClient"
#define NHM_LC_CLIENT_TIMEOUT 3000U
#define NHM_LC_CLIENT_MODE    (NSM_SHUTDOWNTYPE_NORMAL | NSM_SHUTDOWNTYPE_FAST)

/* Definitions to communicate with NSM                                   */
#define NSM_DBUS_REQUEST_TIMEOUT 10000U /* Timeout for NSM requests [ms] */


/**
 * NhmNsmRequestRestartCall:
 * @cb:        Callback to invoke when there is a result for restart request.
 * @user_data: User data to pass to callback.
 *
 * The structure is used to store pending request restart calls.
 */
typedef struct
{
  NhmNsmRequestRestartCb cb;
  gpointer               user_data;
} NhmNsmPendingRestartRequest;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Internal callback to handle NSM LifecycleRequest */
static gboolean nhm_nsm_on_lc_request     (NsmDbusLcConsumer     *object,
                                           GDBusMethodInvocation *invocation,
                                           const guint            shutdown_type,
                                           const guint            request_id,
                                           gpointer               user_data);

/* Internal callback to handle responses from RequestNodeRestart */
static void     nhm_nsm_on_request_restart(GObject               *source_object,
                                           GAsyncResult          *res,
                                           gpointer               user_data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Connection to NSM bus                              */
static GDBusConnection   *nhm_nsm_bus               = NULL;

/* Generated dbus proxy objects                       */
static NsmDbusConsumer   *nhm_nsm_consumer          = NULL;
static NsmDbusLcControl  *nhm_nsm_lc_control        = NULL;

/* Skeleton object for LC consumer interface and flag */
static NsmDbusLcConsumer *nhm_nsm_lc_consumer       = NULL;

/* Callback to forward Lifecycle requests             */
static NhmNsmLcRequestCb  nhm_nsm_lc_request_cb     = NULL;

/* List to store pending RequestRestart calls         */
static GSList *nhm_nsm_pending_restart_requests     = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_nsm_on_lc_request:
 * @object:        NHM dbus object.
 * @invocation:    Dbus invocation object.
 * @shutdown_type: Type of the ongoing shutdown.
 * @request_id:    Request ID for this shutdown client.
 * @user_data:     User data. The NHM callback is stored here.
 *
 * Internal callback to handle NSM LifecycleRequest. Forward call to the
 * NHM main file using the callback with which it registered.
 *
 * Return value: TRUE to signal that dbus call was handled.
 */
static gboolean
nhm_nsm_on_lc_request(NsmDbusLcConsumer     *object,
                      GDBusMethodInvocation *invocation,
                      const guint            shutdown_type,
                      const guint            request_id,
                      gpointer               user_data)
{
  NhmErrorStatus_e retval = NhmErrorStatus_Error;

  /* Call NHM main (via the callback it passed on registration) */
  retval = nhm_nsm_lc_request_cb(shutdown_type, request_id);

  /* Complete the dbus call with the value returned by NHM main */
  nsm_dbus_lc_consumer_complete_lifecycle_request(object,
                                                  invocation,
                                                  (gint) retval);
  return TRUE;
}


/**
 * nhm_nsm_request_restart_cb:
 * @source_object: Source of callback (in this case the bus)
 * @res:           Result of dbus call
 * @user_data:     User data. Pointer to callback and user_data, NHM is
 *                 waiting for.
 *
 * The callback is invoked when RequestNodeRestart delivered a result.
 * The function forwards the obtained result to the original caller via
 * the callback he passed when calling nhm_nsm_request_restart().
 */
static void
nhm_nsm_on_request_restart(GObject      *source_object,
                           GAsyncResult *res,
                           gpointer      user_data)
{
  NhmNsmPendingRestartRequest *call       = NULL;
  GError                      *error      = NULL;
  NsmErrorStatus_e             nsm_retval = NsmErrorStatus_NotSet;

  /* First evaluate and print the result */
  nsm_dbus_lc_control_call_request_node_restart_finish(nhm_nsm_lc_control,
                                                       (gint*) &nsm_retval,
                                                       res,
                                                       &error);

  if(error == NULL)
  {
    if(nsm_retval == NsmErrorStatus_Ok)
    {
      /* The NSM accepted the RestartRequest */
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: NSM accepted a restart request."));
    }
    else
    {
      /* The NSM rejected the RestartRequest */
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: NSM rejected a restart request.");
              DLT_STRING("Return value:"); DLT_INT(nsm_retval));
    }
  }
  else
  {
    /* Error: D-Bus communication failed. */
    nsm_retval = NsmErrorStatus_NotSet;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Sending a restart request to NSM failed.");
            DLT_STRING("Error: D-Bus communication to NSM failed.");
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
    nhm_main_exit_mainloop(EXIT_FAILURE);
  }

  /* Call a possible callback with the result */
  if(user_data != NULL)
  {
    call = (NhmNsmPendingRestartRequest*) user_data;

    /* The callback is still on the pending list. Process it. */
    call->cb(nsm_retval, call->user_data);

    /* Remove the processed pending call */
    nhm_nsm_pending_restart_requests =
        g_slist_remove(nhm_nsm_pending_restart_requests, call);
    g_free(call);
  }
}


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/


/**
 * nhm_nsm_connect:
 *
 * The function "connects" the NHM, to the NSM.
 * Therefore, the following things are done:
 *
 *   1. Bus connection to the NSM's bus is obtained
 *   2. "LifecycleControl"   proxy is created
 *   3. "NodeStateConsumer"  proxy is created
 *   4. "LifecycleConsumer"  skeleton is created and exported.
 *   5. The NHM registers as Lifecycle client at the NSM.
 *
 * Return value:  %TRUE:  All points above succeeded. NHM is connected to NSM.
 *                %FALSE: The NHM could not connect to the NSM.
 */
gboolean
nhm_nsm_connect(NhmNsmLcRequestCb on_lc_request)
{
  GError           *error      = NULL;
  const gchar      *bus_name   = NULL;
  NsmErrorStatus_e  nsm_retval = NsmErrorStatus_NotSet;
  gboolean          retval     = TRUE;

  /* Step 1: Connect to dbus of the NSM */
  nhm_nsm_bus = g_bus_get_sync((GBusType) NSM_BUS_TYPE, NULL, &error);

  if(error == NULL)
  {
    /* "Protect" NHM from exit when conn. fails. Important to monitor dbus */
    g_dbus_connection_set_exit_on_close(nhm_nsm_bus, FALSE);
  }
  else
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to connect to NSM.");
            DLT_STRING("Error: Get connection failed.");
            DLT_STRING("Bus type:"); DLT_INT(NSM_BUS_TYPE);
            DLT_STRING("Reason:");   DLT_STRING(error->message));
    g_error_free(error);
  }

  /* Step 2: Create life cycle control proxy to call 'RequestNodeRestart'. */
  if(retval == TRUE)
  {
    nhm_nsm_lc_control =
        nsm_dbus_lc_control_proxy_new_sync(nhm_nsm_bus,
                                           G_DBUS_PROXY_FLAGS_NONE,
                                           NSM_BUS_NAME,
                                           NSM_LIFECYCLE_OBJECT,
                                           NULL,
                                           &error);
    if(error == NULL)
    {
      /* Set a timeout for NSM dbus calls */
      g_dbus_proxy_set_default_timeout(G_DBUS_PROXY(nhm_nsm_lc_control),
                                       (gint) NSM_DBUS_REQUEST_TIMEOUT);
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to connect to NSM.");
              DLT_STRING("Error: Could not create LC control proxy.");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }
  }

  /* Step 3: Create node state consumer proxy to register as LC client. */
  if(retval == TRUE)
  {
    nhm_nsm_consumer =
        nsm_dbus_consumer_proxy_new_sync(nhm_nsm_bus,
                                         G_DBUS_PROXY_FLAGS_NONE,
                                         NSM_BUS_NAME,
                                         NSM_CONSUMER_OBJECT,
                                         NULL,
                                         &error);
    if(error == NULL)
    {
      /* Set a timeout for NSM dbus calls */
      g_dbus_proxy_set_default_timeout(G_DBUS_PROXY(nhm_nsm_consumer),
                                       (gint) NSM_DBUS_REQUEST_TIMEOUT);
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to connect to NSM.");
              DLT_STRING("Error: Could not create consumer proxy.");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }
  }

  /* Step 4: Create and export life cycle client interface. */
  if(retval == TRUE)
  {
    nhm_nsm_lc_consumer = nsm_dbus_lc_consumer_skeleton_new();

    (void) g_signal_connect(nhm_nsm_lc_consumer,
                            "handle-lifecycle-request",
                            G_CALLBACK(nhm_nsm_on_lc_request),
                            NULL);

    if(g_dbus_interface_skeleton_export(
                                G_DBUS_INTERFACE_SKELETON(nhm_nsm_lc_consumer),
                                nhm_nsm_bus,
                                NHM_LC_CLIENT_OBJ,
                                &error) != TRUE)
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to connect to NSM.");
              DLT_STRING("Error: Could not export LC consumer object.");
              DLT_STRING("Reason:");  DLT_STRING(error->message));
      g_error_free(error);
    }
  }

  /* Step 5: Register as life cycle client. */
  if(retval == TRUE)
  {
    bus_name = g_dbus_connection_get_unique_name(nhm_nsm_bus);

    if(nsm_dbus_consumer_call_register_shutdown_client_sync(nhm_nsm_consumer,
                                                            bus_name,
                                                            NHM_LC_CLIENT_OBJ,
                                                            (guint) NHM_LC_CLIENT_MODE,
                                                            (guint) NHM_LC_CLIENT_TIMEOUT,
                                                            (gint*) &nsm_retval,
                                                            NULL,
                                                            &error) == TRUE)
    {
      if(nsm_retval == NsmErrorStatus_Ok)
      {
        nhm_nsm_lc_request_cb = on_lc_request;

        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Successfully connected to NSM"));
      }
      else
      {
        retval = FALSE;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to connect to NSM.");
                DLT_STRING("Error: Unexpected return from NSM.");
                DLT_STRING("Return:");  DLT_INT(nsm_retval));
      }
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to connect to NSM.");
              DLT_STRING("Error: Could not call NSM client registration.");
              DLT_STRING("Reason:");  DLT_STRING(error->message));
      g_error_free(error);
    }
  }

  /* If an error occured, destroy what has been created */
  if(retval != TRUE)
  {
    nhm_nsm_disconnect();
  }

  return retval;
}


/**
 * nhm_nsm_register_app_status:
 * @name:   Name of the application that failed
 * @status: State of the application.
 *          %TRUE:  It recovered from failed state.
 *          %FALSE: It failed.
 *
 * The function is used to send the application health status to the NSM.
 * It is currently a fire and forget and may be removed. Please make sure
 * to call this function only after nhm_nsm_connect() has been called
 * successfully.
 */
void
nhm_nsm_register_app_status(const gchar *name,
                            gboolean     status)
{
  nsm_dbus_lc_control_call_set_app_health_status(nhm_nsm_lc_control,
                                                 name,
                                                 status,
                                                 NULL,
                                                 NULL,
                                                 NULL);
}


/**
 * nhm_nsm_request_restart:
 * @reason:    Restart reason.
 * @type:      Restart type.
 * @cb:        Callback to receive result for RestartRequest. May be %NULL.
 * @user_data: Optional user data. May be %NULL.
 *
 * The function will send a restart request to the NSM. It will not block
 * waiting for the NSM response. If @cb was given, it will be callse from
 * the main loop, when there is a result for ht e dbus call.  Please make
 * sure to call this function only after nhm_nsm_connect() has been called
 * successfully.
 */
void
nhm_nsm_request_restart(NsmRestartReason_e     reason,
                        guint                  type,
                        NhmNsmRequestRestartCb cb,
                        gpointer               user_data)
{
  NhmNsmPendingRestartRequest *call = NULL;

  /* Store the callback and user data if it has been provided */
  if(cb != NULL)
  {
    call = g_new(NhmNsmPendingRestartRequest, (gsize) 1U);
    call->cb = cb;
    call->user_data = user_data;
    nhm_nsm_pending_restart_requests =
        g_slist_prepend(nhm_nsm_pending_restart_requests, call);
  }

  /* Request the restart */
  nsm_dbus_lc_control_call_request_node_restart(nhm_nsm_lc_control,
                                                (gint) reason,
                                                type,
                                                NULL,
                                                &nhm_nsm_on_request_restart,
                                                (gpointer) call);
}


/**
 * nhm_nsm_disconnect:
 *
 * Unregisters the NHM from NSM  and destroys all objects that could
 * have been created in nhm_nsm_connect() and all pending requests.
 */
void
nhm_nsm_disconnect(void)
{
  NsmErrorStatus_e  nsm_retval = NsmErrorStatus_NotSet;
  GError           *error      = NULL;
  const gchar      *bus_name   = NULL;

  /* Release the LC control object */
  if(nhm_nsm_lc_control != NULL)
  {
    g_object_unref(nhm_nsm_lc_control);
    nhm_nsm_lc_control = NULL;
  }

  /* Release the consumer object */
  if(nhm_nsm_consumer != NULL)
  {
    bus_name = g_dbus_connection_get_unique_name(nhm_nsm_bus);

    /* Unregister the Lifecycle client */
    if(nsm_dbus_consumer_call_un_register_shutdown_client_sync(nhm_nsm_consumer,
                                                               bus_name,
                                                               NHM_LC_CLIENT_OBJ,
                                                               (guint) NHM_LC_CLIENT_MODE,
                                                               (gint*) &nsm_retval,
                                                               NULL,
                                                               &error) == TRUE)
    {
      if(nsm_retval == NsmErrorStatus_Ok)
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Unregistered LC client from NSM."));
      }
      else
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_WARN,
                DLT_STRING("NHM: Failed to unregister LC client from NSM.");
                DLT_STRING("Error: Unexpected return from NSM.");
                DLT_STRING("Return:"); DLT_INT(nsm_retval));
      }
    }
    else
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: Failed to unregister LC client from NSM.");
              DLT_STRING("Error: Call to NSM failed.");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }

    /* Free LC consumer object */
    g_object_unref(nhm_nsm_lc_consumer);
    nhm_nsm_lc_consumer = NULL;

    /* Free consumer */
    g_object_unref(nhm_nsm_consumer);
    nhm_nsm_consumer = NULL;
  }

  /* Delete pending calls */
  if(nhm_nsm_pending_restart_requests != NULL)
  {
    g_slist_free_full(nhm_nsm_pending_restart_requests, &g_free);
    nhm_nsm_pending_restart_requests = NULL;
  }

  /* Free the bus connection */
  if(nhm_nsm_bus != NULL)
  {
    g_object_unref(nhm_nsm_bus);
    nhm_nsm_bus = NULL;
  }
}

