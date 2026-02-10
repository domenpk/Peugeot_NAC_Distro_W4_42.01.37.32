/*******************************************************************************
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the failed application handling
*
* The NodeStateManager (NSM) will maintain a list of application that are in
* failed state. The implementation is done in this file.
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

/* Own header files                                                */
#include "nsm-app-status.h"            /* Own header               */
#include "NodeStateManager.h"          /* NSM types                */
#include "nsm-session.h"               /* Sessions                 */

/* System header files                                             */
#include <glib.h>                      /* GLib lists               */
#include <gio/gio.h>                   /* GDBus                    */
#include <dlt.h>                       /* DLT traces               */
#include <string.h>                    /* strlen                   */

/* Generated header files                                          */
#include "NodeStateLifecycleControl.h" /* LifecycleControl  object */
#include "NodeStateConsumer.h"         /* NodeStateConsumer object */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/

DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)

/**
 * FailedApplication:
 * @name: Name of the application that failed.
 *
 * The type is used to store failed applications. A struct is used to allow
 * extensions in future.
 */
typedef struct
{
  gchar name[NSM_MAX_SESSION_OWNER_LENGTH];
} NsmAppStatusFailedApp;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Helper functions to compare objects in lists */
static gint             nsm_app_status_application_compare(gconstpointer list_item,
                                                           gconstpointer comp_item);

/* Helper fucntions for D-Bus callbacks */
static NsmErrorStatus_e nsm_app_status_set_app_state_valid (NsmAppStatusFailedApp *failed_app);
static NsmErrorStatus_e nsm_app_status_set_app_state_failed(NsmAppStatusFailedApp *failed_app);

/* D-Bus callbacks */
static gboolean         nsm_app_status_on_set_app_health_status(NodeStateLifecycleControl *obj,
                                                                GDBusMethodInvocation     *inv,
                                                                const gchar               *app_name,
                                                                const gboolean             app_state,
                                                                gpointer                   data);
static gboolean         nsm_app_status_on_get_app_health_count (NodeStateConsumer         *obj,
                                                                GDBusMethodInvocation     *inv,
                                                                gpointer                   data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* A singly linked list of NsmAppStatusFailedApp structures */
static GSList *nsm_app_status_failed_apps = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nsm_app_status_on_set_app_health_status:
 *
 * @param obj:       Caller of the D-Bus interface
 * @param inv:       Pointer to the interface invocation
 * @param app_name:  Application which changed its state.
 * @param app_state: Application has become invalid or valid again.
 * @param data:      Optionally user data (not used)
 * @return %TRUE:  Tell D-Bus that method succeeded.
 *         %FALSE: Let  D-Bus send an error.
 *
 * The function is called when an application has become invalid or valid again.
 */
static gboolean
nsm_app_status_on_set_app_health_status(NodeStateLifecycleControl *obj,
                                        GDBusMethodInvocation     *inv,
                                        const gchar               *app_name,
                                        const gboolean             app_state,
                                        G_GNUC_UNUSED gpointer     data)
{
  NsmErrorStatus_e      error_status = NsmErrorStatus_NotSet;
  NsmAppStatusFailedApp search_app   = {{0}}; /* Temp obj for search */

  /* Check if passed parameters are valid */
  if(strlen(app_name) < NSM_MAX_SESSION_OWNER_LENGTH)
  {
    /* The application name is valid. Copy it for further checks. */
    g_strlcpy((gchar*) search_app.name, app_name, sizeof(search_app.name));

    if(app_state == TRUE)
    {
      error_status = nsm_app_status_set_app_state_valid(&search_app);
    }
    else
    {
      error_status = nsm_app_status_set_app_state_failed(&search_app);
    }
  }
  else
  {
    /* Error: The passed application name is too long. */
    error_status = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to set application health status. The application name is too long.");
            DLT_STRING(" Owner: "); DLT_STRING(app_name);
            DLT_STRING(" State: "); DLT_INT(app_state));
  }

  node_state_lifecycle_control_complete_set_app_health_status(obj,
                                                              inv,
                                                              (gint) error_status);

  return TRUE;
}


/**
 * nsm_app_status_on_get_app_health_count:
 *
 * @param obj:  Pointer to a NodeStateConsumer object
 * @param inv:  Pointer to a method invocation object
 * @param data: Pointer to optional user data (not used)
 * @return      Always %TRUE to tell glib that call was handled.
 *
 * The function is called from the g_main_loop when the AppHealthCount (number
 * of failed applications) needs to be retrieved.
 */
static gboolean
nsm_app_status_on_get_app_health_count(NodeStateConsumer      *obj,
                                       GDBusMethodInvocation  *inv,
                                       G_GNUC_UNUSED gpointer  data)
{
  guint app_health_count = 0;

  app_health_count = g_slist_length(nsm_app_status_failed_apps);

  node_state_consumer_complete_get_app_health_count(obj,
                                                    inv,
                                                    app_health_count);
  return TRUE;
}


/**
 * nsm_app_status_set_app_state_valid:
 *
 * @param failed_app: Pointer to structure with info about failed application.
 * @return %NsmErrorStatus_Ok: The application has been removed from the list
 *         of failed apps.
 *         %NsmErrorStatus_WrongSession: The application has never been on the
 *         list of failed apps.
 *
 * The helper function is called by nsm_app_status_set_app_state_failed(), when
 * an application became valid again. It removes the application from the list
 * of invalid apps.
 */
static NsmErrorStatus_e
nsm_app_status_set_app_state_valid(NsmAppStatusFailedApp* failed_app)
{
  GSList                *app_list_entry = NULL;
  NsmErrorStatus_e       retval         = NsmErrorStatus_NotSet;
  NsmAppStatusFailedApp *existing_app   = NULL;

  /* An application has become valid again. Check if it was invalid before. */
  app_list_entry = g_slist_find_custom(nsm_app_status_failed_apps,
                                       failed_app,
                                       &nsm_app_status_application_compare);

  if(app_list_entry != NULL)
  {
    /* We found at least one entry for the application. Remove it from the list */
    retval = NsmErrorStatus_Ok;
    existing_app = (NsmAppStatusFailedApp*) app_list_entry->data;
    nsm_app_status_failed_apps = g_slist_remove(nsm_app_status_failed_apps,
                                                existing_app);
    g_free(existing_app);

    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
            DLT_STRING("NSM: An application has become valid again.");
            DLT_STRING(" Application: "); DLT_STRING(failed_app->name));
  }
  else
  {
    /* Error: There was no session registered for the application that failed. */
    retval = NsmErrorStatus_Error;
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_DEBUG,
            DLT_STRING("NSM: Failed to set application valid. Application was never invalid.");
            DLT_STRING(" Application: "); DLT_STRING(failed_app->name));
  }

  return retval;
}


/**
 * nsm_app_status_set_app_state_failed:
 *
 * @param failed_app: Pointer to structure with info about the failed app.
 * @return always "NsmErrorStatus_Ok"
 *
 * The helper function is called by nsm_app_status_on_set_app_health_status(),
 * when an application failed.
 */
static NsmErrorStatus_e
nsm_app_status_set_app_state_failed(NsmAppStatusFailedApp *failed_app)
{
  GSList                *app_list_entry  = NULL;
  NsmErrorStatus_e       retval          = NsmErrorStatus_NotSet;
  NsmAppStatusFailedApp *new_failed_app  = NULL;

  /* An application failed. Check if the application is known as 'failed'. */
  app_list_entry = g_slist_find_custom(nsm_app_status_failed_apps,
                                       failed_app,
                                       &nsm_app_status_application_compare);

  if(app_list_entry == NULL)
  {
    /* The application is not on the list yet. Create it. */
    retval = NsmErrorStatus_Ok;

    new_failed_app  = g_new(NsmAppStatusFailedApp, 1);
    g_strlcpy(new_failed_app->name,
              failed_app->name,
              sizeof(new_failed_app->name));

    nsm_app_status_failed_apps = g_slist_append(nsm_app_status_failed_apps,
                                                new_failed_app);

    /* Disable all session that have been registered by the application */
    nsm_session_disable_for_app(new_failed_app->name);
  }
  else
  {
    /* Warning: The application is already in the list of failed session. */
    retval = NsmErrorStatus_Ok;
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_WARN,
            DLT_STRING("NSM: The application has already been marked as 'failed'."),
            DLT_STRING(" Application: "), DLT_STRING(failed_app->name));
  }

  return retval;
}


/**
 * nsm_app_status_application_compare:
 *
 * @param list_item: Application object from list
 * @param comp_item: Application object to compare
 * @return -1: list_item < comp_item
 *          0: list_item = comp_item
 *          1: list_item > comp_item (unused, because not used for sorting)
 *
 * The function is used to "custom compare" and identify an application name.
 * Because the function is not used for sorting, the return value 1 is not used.
 */
static gint
nsm_app_status_application_compare(gconstpointer list_item,
                                   gconstpointer comp_item)
{
  /* Function local variables. Cast the passed objects */
  NsmAppStatusFailedApp *list_app = NULL;
  NsmAppStatusFailedApp *comp_app = NULL;
  gint                   retval   = 1;

  list_app = (NsmAppStatusFailedApp*) list_item;
  comp_app = (NsmAppStatusFailedApp*) comp_item;

  /* Compare names of the applications */
  if(g_strcmp0(list_app->name, comp_app->name) == 0)
  {
    retval = 0;  /* Names are equal. Return 0.      */
  }
  else
  {
    retval = -1; /* Names are different. Return -1. */
  }

  return retval; /* Return result of comparison     */
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * nsm_app_status_connect_signals:
 *
 * @control:  LifecycleControl skeleton object.
 * @consumer: NodeSatteConsumer skeleton object.
 *
 * The function connects the app handler callbacks to the skeleton objects.
 */
void
nsm_app_status_connect_signals(NodeStateLifecycleControl *control,
                               NodeStateConsumer         *consumer)
{
  (void) g_signal_connect(control,
                          "handle-set-app-health-status",
                          G_CALLBACK(nsm_app_status_on_set_app_health_status),
                          NULL);
  (void) g_signal_connect(consumer,
                          "handle-get-app-health-count",
                          G_CALLBACK(nsm_app_status_on_get_app_health_count),
                          NULL);
}


/**
 * nsm_app_status_deinit:
 *
 * The function free all registered failed application objects.
 */
void
nsm_app_status_deinit(void)
{
  g_slist_free_full(nsm_app_status_failed_apps,
                    &g_free);
}
