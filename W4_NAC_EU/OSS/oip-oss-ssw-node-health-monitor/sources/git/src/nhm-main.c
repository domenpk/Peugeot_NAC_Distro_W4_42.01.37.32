/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the
 * Mozilla Public License, v. 2.0. If a copy of the MPL
 * was not distributed with this file, You can obtain
 * one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION:nhm-main
 * @title: NodeHealthMonitor (NHM)
 * @short_description: Supervises the node's health
 *
 * The Node Health Monitor will usually be started by systemd and will interact
 * with application plug-ins to inform it that a component has failed in the
 * system. He will be responsible for:
 *
 *   - providing an interface with which plug-ins can register failures
 *     - name of the failing service, used to identify and track failures
 *   - tracking failure statistics over multiple LCs for system and components
 *      - name of failing service used to identify/track component failures
 *      - NHM will maintain a count of the number of failures in the current
 *        life cycle as well as statistics on number of failures in last X life
 *        cycles (i.e. 3 failures in last 32 life cycles)
 *  - observe the life cycle accordingly to catch unexpected system restarts
 *  - provide an interface for plug-ins to read system/component error counts
 *  - provide an interface for plug-ins to request a node restart
 *
 * Additionally the Node Health Monitor will test a number of product defined
 * criteria with the aim to ensure that userland is stable and functional.
 * It will be able to validate that:
 *
 *   - defined file is present
 *   - defined processes are still running
 *   - a user defined process can be executed with an expected result
 *   - communication on defined dbus (bus address) is possible
 *
 * If the NHM believes that there is an issue with user land
 * then it will initiate a system restart.
 */

/******************************************************************************
*
* Header includes
*
******************************************************************************/

/* Own header files */
#include "../inc/NodeHealthMonitor.h" /* Enumeration for dbus interface   */
#include "nhm-systemd.h"              /* Systemd observation              */
#include "nhm-helper.h"               /* Helper func., trace context      */
#include "nhm-data.h"                 /* Access persistent data           */
#include "nhm-nsm.h"                  /* Talk to NSM                      */
#include "nhm-config.h"               /* Load config                      */
#include "nhm-userland.h"             /* Observe userland                 */
#include "nhm-main.h"                 /* nhm_main_exit_mainloop           */

/* System header files                                                    */
#include <stddef.h>                   /* NULL                             */
#include <signal.h>                   /* Define SIGTERM                   */
#include <glib-unix.h>                /* Catch SIGTERM                    */
#include <gio/gio.h>                  /* GIO for dbus                     */
#include <glib.h>                     /* GLIB for lists, arrays, etc.     */
#include <dlt.h>                      /* DLT Log'n'Trace                  */
#include <systemd/sd-daemon.h>        /* systemd WDOG                     */
#include <NodeStateTypes.h>           /* NSM types for dbus comm.         */

/* Generated D-Bus interface header files                                 */
#include "../gen/nhm-dbus-info.h"     /* Own dbus info interface          */


/******************************************************************************
*
* Constants, types and defines
*
******************************************************************************/


/**
 * NhmCurrentFailedApp:
 * @name: Name of the failed app.
 *
 * Info for currently failed app, used to create list of currently failed apps
 */
typedef struct
{
  gchar *name;
} NhmCurrentFailedApp;


/******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
******************************************************************************/

/* Functions to free occupied memory */
static void                  nhm_main_free_current_failed_app  (gpointer                failed_app);
static void                  nhm_main_free_nhm_objects         (void);

/* Functions to find apps. */
static NhmFailedApp         *nhm_main_find_failed_app          (NhmLcInfo              *lcinfo,
                                                                const gchar            *appname);
static NhmCurrentFailedApp  *nhm_main_find_current_failed_app  (const gchar            *appname);

/* Helper functions for dbus callbacks */
static void                  nhm_main_check_failed_app_restart (void);
static void                  nhm_main_register_app_status      (const gchar            *name,
                                                                NhmAppStatus_e          status);

/* Callbacks for D-Bus interfaces */
static gboolean              nhm_main_read_statistics_cb       (NhmDbusInfo            *object,
                                                                GDBusMethodInvocation  *invocation,
                                                                const gchar            *app_name,
                                                                gpointer                user_data);
static gboolean              nhm_main_register_app_status_cb   (NhmDbusInfo            *object,
                                                                GDBusMethodInvocation *invocation,
                                                                const gchar           *app_name,
                                                                gint                   app_status,
                                                                gpointer               user_data);
static gboolean              nhm_main_read_app_statistics_cb   (NhmDbusInfo           *object,
                                                                GDBusMethodInvocation *invocation,
                                                                const gchar           *app_name,
                                                                gint                   max_lcs,
                                                                gpointer               user_data);
static gboolean              nhm_main_request_node_restart_cb  (NhmDbusInfo           *object,
                                                                GDBusMethodInvocation *invocation,
                                                                const gchar           *app_name,
                                                                gpointer               user_data);
static NhmErrorStatus_e      nhm_main_lc_request_cb            (const guint            shutdown_type,
                                                                const guint            request_id);
/* Watchdog and other callbacks */
static void                  nhm_main_start_wdog               (void);
static gboolean              nhm_main_timer_wdog_cb            (gpointer               user_data);
static gboolean              nhm_main_on_sigterm               (gpointer               user_data);

/* Bus connection functions and callbacks */
static void                  nhm_main_bus_acquired_cb          (GDBusConnection       *connection,
                                                                const gchar           *bus_name,
                                                                gpointer               user_data);
static void                  nhm_main_name_acquired_cb         (GDBusConnection       *connection,
                                                                const gchar           *bus_name,
                                                                gpointer               user_data);
static void                  nhm_main_name_lost_cb             (GDBusConnection       *connection,
                                                                const gchar           *bus_name,
                                                                gpointer               user_data);
static void                  nhm_main_userland_failed_cb       (void);
static void                  nhm_main_app_request_restart_cb   (NsmErrorStatus_e       result,
                                                                gpointer               user_data);
/* Common functions */
static void                  nhm_main_init                     (void);


/******************************************************************************
*
* Local variables and constants
*
******************************************************************************/

/* Skeleton and proxy objects and connection for D-Bus */
static NhmDbusInfo       *dbus_nhm_info_obj    = NULL;

/* Variables to control the main loop */
static gint               mainreturn           = 0;
static GMainLoop         *mainloop             = NULL;

/* Run time data. Array for life cycles and list for the current LC */
static GPtrArray         *nodeinfo             = NULL;
static GSList            *current_failed_apps  = NULL;

/* Variables to read the configuration */
static NhmConfigCommon   *nhm_main_config      = NULL;

/* Variable to read the state from NSM */
static NhmNodeState       state = NHM_NODESTATE_NOTSET;

/******************************************************************************
*
* Local (static) functions
*
******************************************************************************/

/**
 * nhm_main_free_current_failed_app:
 * @failed_app: Pointer to 'NhmCurrentFailedApp' object.
 *
 * Frees the memory occupied by a 'NhmCurrentFailedApp' object.
 * Can be used in 'g_slist_free_full' to free list of current failed apps.
 *
 */
static void
nhm_main_free_current_failed_app(gpointer failed_app)
{
  g_free(((NhmCurrentFailedApp*) failed_app)->name);
  g_free(failed_app);
}


/**
 * nhm_main_find_failed_app:
 * @lcinfo:  Pointer to the life cycle in which the app. should be searched.
 * @appname: Name of the app. that is searched for.
 *
 * The function searches in the failed app. list
 * of the passed LC for an app. with the passed name.
 *
 * Return value: Ptr. to the app. info of searched app.
 *               %NULL if the app. is not found.
 */
static NhmFailedApp*
nhm_main_find_failed_app(NhmLcInfo   *lcinfo,
                         const gchar *appname)
{
  GSList       *list = NULL;
  NhmFailedApp *app  = NULL;

  /* Loop through the list of failed apps. until app is found or list ends */
  for(list = lcinfo->failed_apps;
      (list != NULL) && (app == NULL);
      list = g_slist_next(list))
  {
    /* App. found, if the app. name of the stored object equals passed name */
    app =   (g_strcmp0(((NhmFailedApp*) list->data)->name, appname) == 0)
          ? (NhmFailedApp*) list->data : NULL;
  }

  return app;
}


/**
 * nhm_main_find_current_failed_app:
 * @appname: Name of the app. that is searched for.
 *
 * Searches in the currently failed app. list for an app. with the passed name.
 *
 * Return value: Pointer to the current failed app. info.
 * of the searched app. or %NULL if app. is not found.
 */
static NhmCurrentFailedApp*
nhm_main_find_current_failed_app(const gchar *appname)
{
  GSList              *list = NULL;
  NhmCurrentFailedApp *app  = NULL;

  /* Loop through currently failed apps. until app is found or list ends */
  for(list = current_failed_apps;
      (list != NULL) && (app == NULL);
      list = g_slist_next(list))
  {
    app =   (g_strcmp0(((NhmCurrentFailedApp*) list->data)->name, appname) == 0)
          ? (NhmCurrentFailedApp*) list->data : NULL;
  }

  return app;
}


/**
 * nhm_main_check_failed_app_restart:
 *
 * The function is called from nhm_main_register_app_status() whenever
 * an application failed. It determines the number of failed applications
 * in the current LC. If the number is higher than the configured value,
 * the function requests a node restart at the NSM.
 */
static void
nhm_main_check_failed_app_restart(void)
{
  guint failed_app_cnt = 0;

  /* If the failed app. observation is active */
  if(nhm_main_config->max_failed_apps != 0)
  {
    /* Get the amount of currently failed apps. and compare to the max. value */
    failed_app_cnt = g_slist_length(current_failed_apps);

    if(failed_app_cnt >= nhm_main_config->max_failed_apps)
    {
      /* The amount of failed applications is too high. Request a node restart. */
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Amount of failed apps too high.");
              DLT_STRING("FailCount:"); DLT_UINT(failed_app_cnt);
              DLT_STRING("Limit:"    ); DLT_UINT(nhm_main_config->max_failed_apps));

      nhm_nsm_request_restart(NsmRestartReason_ApplicationFailure,
                              NSM_SHUTDOWNTYPE_NORMAL,
                              NULL,
                              NULL);
    }
  }
}


/**
 * nhm_main_read_statistics_cb:
 * @object:     Pointer to NhmDbusInfo object
 * @invocation: Pointer to D-Bus invocation of this call
 * @app_name:   This will be the name of the application for which the calling
 *              application wants to know the failure count for. If this value
 *              is an empty string the NHM will return the failure statistics
 *              for the whole node.
 * @user_data:  Pointer to optional user data
 *
 * This function is called from dbus to read the failure count of either a
 * particular app. or of the node itself. Returns the following values on dbus:
 *
 * CurrentFailCount: If there is an app. name:
 *                   How many times the app has failed in the current lifecycle
 *                   If app. name is empty:
 *                   How many apps currently 'failed' in the current lifecycle
 *
 * TotalFailures:    If there is an app. name:
 *                   Number of times that app has failed in the last X LCs.
 *                   If app. name is empty:
 *                   Number of times node failed to shutdown in the last X LCs.
 *
 * TotalLifecycles:  Number of lifecycles used to collect data.
 *
 * Return value: Always %TRUE. Method has been processed.
 */
static gboolean
nhm_main_read_statistics_cb(NhmDbusInfo           *object,
                            GDBusMethodInvocation *invocation,
                            const gchar           *app_name,
                            gpointer               user_data)
{
  guint         lc_idx           = 0;
  NhmLcInfo    *lc_info          = NULL;
  NhmFailedApp *app_info         = NULL;
  guint         current_fail_cnt = 0;
  guint         total_failures   = 0;

  /* Check if the node statistics should be retrieved (empty AppName) */
  if(app_name[0] == '\0')
  {
    /* Node statistics requested. Store number of currently failed apps. */
    current_fail_cnt = g_slist_length(current_failed_apps);

    /* Loop through all life cycles and sum up failed shut downs */
    for(lc_idx = 0; (lc_idx < nodeinfo->len) && (lc_idx <= nhm_main_config->max_lc_count); lc_idx++)
    {
      lc_info         = (NhmLcInfo*) g_ptr_array_index(nodeinfo, lc_idx);
      total_failures += (lc_info->start_state != NHM_NODESTATE_SHUTDOWN) ? 1 : 0;
    }
  }
  else
  {
    /* App. statistics requested. Get fail count for app. in current LC */
    lc_info  = (NhmLcInfo*) g_ptr_array_index(nodeinfo, 0);
    app_info = nhm_main_find_failed_app(lc_info, app_name);
    current_fail_cnt = (app_info != NULL) ? app_info->failcount : 0;

    /* Init. total fail cnt with current fail cnt. Add fail cnt of previous LCs */
    total_failures = current_fail_cnt;
    for(lc_idx = 1; (lc_idx < nodeinfo->len) && (lc_idx <= nhm_main_config->max_lc_count); lc_idx++)
    {
      lc_info  = (NhmLcInfo*) g_ptr_array_index(nodeinfo, lc_idx);
      app_info = nhm_main_find_failed_app(lc_info, app_name);
      total_failures += (app_info != NULL) ? app_info->failcount : 0;
    }
  }

  /* Complete D-Bus call. Send return to D-Bus caller. */
  nhm_dbus_info_complete_read_statistics(object,
                                         invocation,
                                         current_fail_cnt,
                                         total_failures,
                                         lc_idx,
                                         (gint) NhmErrorStatus_Ok);

  return TRUE;
}


/**
 * nhm_main_read_app_statistics_cb:
 *@AppName:       Name of the application for which the failure count should be
 *                retrieved.
 *@MaxLifecylces: Maximum amount of previous Lifecycles for which the failure
 *                count should be retrieved. If this is zero, only the fail
 *                count within the current Lifecycle is returned. If the value
 *                is positive, the fail counts for all requested Lifecycles (or
 *                at least the stored ones) will be returned.
 *@FailCounts:    An array of unsigned integers. The first item represents the
 *                fail count of the application in the current Lifecycle and the
 *                following items the fail counts in the subsequent, previous
 *                Lifecycles.
 *
 * The method is used to retrieve the failure count for an application for
 * each historic Lifecycle.
 *
 * Return value: Always %TRUE. Method has been processed.
 */
static gboolean
nhm_main_read_app_statistics_cb(NhmDbusInfo           *object,
                                GDBusMethodInvocation *invocation,
                                const gchar           *app_name,
                                gint                   max_lcs,
                                gpointer               user_data)
{
  guint         lc_idx         = 0;
  NhmLcInfo     *lc            = NULL;
  NhmFailedApp  *app           = NULL;
  GVariant     **failures      = NULL;
  GVariant      *retval        = NULL;
  guint          requested_lcs = 0;

  /* Determine amount of LCs for which app fail counts should be returned */
  requested_lcs = (max_lcs < 0) ? nodeinfo->len
                                : MIN((guint) max_lcs + 1, nodeinfo->len);

  /* Allocate memory to store app fail counts and collect them */
  failures = g_new(GVariant*, requested_lcs);

  for(lc_idx = 0; lc_idx < requested_lcs; lc_idx++)
  {
    lc  = (NhmLcInfo*) g_ptr_array_index(nodeinfo, lc_idx);
    app = nhm_main_find_failed_app(lc, app_name);
    failures[lc_idx] = g_variant_new_uint32((app != NULL) ? app->failcount : 0);
  }

  /* Build array to return. Child items are consumed and freed with the array */
  retval = g_variant_new_array(G_VARIANT_TYPE_UINT32, failures, requested_lcs);

  /* Complete D-Bus call. Send return to D-Bus caller. */
  nhm_dbus_info_complete_read_app_statistics(object, invocation, retval);

  /* Free the GVariant* storage */
  g_free(failures);

  return TRUE;
}


/**
 * nhm_main_register_app_status:
 * @name:    This is the unit name of the application that has failed
 * @status:  This can be used to specify the status of the application that has failed.
 *           It will be based upon the enum NHM_ApplicationStatus_e.
 *
 * The function is called via the dbus interface or from the systemd
 * observation when either a NHM client wants to register a failed app.
 * or the state of a systemd unit changed. The NHM will maintain an internal
 * list of the applications that are currently in a failed state.
 * Additionally it will maintain a count of the currently failed applications
 * that can be used to trigger a system restart if the value gets too high.
 * The NHM will also call the NSM method SetAppHealthStatus which will allow
 * the NSM to disable any sessions that might have been enabled by the failed
 * application and send out the signal 'AppHealthStatus'.
 */
static void
nhm_main_register_app_status(const gchar    *name,
                             NhmAppStatus_e  status)
{
  NhmLcInfo           *lc_info     = NULL;
  NhmFailedApp        *app_info    = NULL;
  NhmCurrentFailedApp *app_on_list = NULL;

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Processing 'RegisterAppStatus' call");
          DLT_STRING("AppName:"); DLT_STRING(name),
          DLT_STRING("Status:");  DLT_INT(status));

  /* Forward the call to the NSM who will process it for its own purposes. */
  nhm_nsm_register_app_status(name, (status == NhmAppStatus_Ok));

  /* Transparently emit 'AppStatus' signal */
  nhm_dbus_info_emit_app_health_status(dbus_nhm_info_obj, name, status);

  /* Start internal processing. Check if app. is on current failed list. */
  app_on_list = nhm_main_find_current_failed_app(name);

  if((app_on_list == NULL) && (status == NhmAppStatus_Failed))
  {
    /* App. not on list and the new status is failed. Add it to the list! */
    app_on_list         = g_new(NhmCurrentFailedApp, 1);
    app_on_list->name   = g_strdup(name);
    current_failed_apps = g_slist_append(current_failed_apps, app_on_list);

    /* Try to get the app. in the list of failed apps. of the current LC */
    lc_info  = (NhmLcInfo*) g_ptr_array_index(nodeinfo, 0);
    app_info = nhm_main_find_failed_app(lc_info, name);

    if(app_info == NULL)
    {
      /* Failed app has not been on list. Init. error count with 1 and add it */
      app_info             = g_new(NhmFailedApp, 1);
      app_info->name       = g_strdup(name);
      app_info->failcount  = 0;
      lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);
    }

    app_info->failcount++; /* increase fail count (either of old or new app.) */

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Updated error count for application.");
            DLT_STRING("AppName:");    DLT_STRING(app_info->name);
            DLT_STRING("Fail count:"); DLT_UINT(app_info->failcount));

    /* Don't try to write to persistency during the shutdown */
    if(state != NHM_NODESTATE_SHUTDOWN)
    {
      if(nhm_data_write_node(nodeinfo, nhm_main_config->max_lc_count) != TRUE)
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to persist new app status."));
      }
    }
	else
	{
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Shutdown:Skip to persist new app status"));
	}
    
    nhm_main_check_failed_app_restart();
  }
  else
  {
    /* The app is on the list, but not failed anymore. Remove it! */
    if((app_on_list != NULL) && (status != NhmAppStatus_Failed))
    {
      nhm_main_free_current_failed_app(app_on_list);
      current_failed_apps = g_slist_remove(current_failed_apps, app_on_list);
    }
  }
}


/**
 * nhm_main_register_app_status_cb:
 * @object:      Pointer to NhmDbusInfo object
 * @invocation:  Pointer to D-Bus invocation of this call
 * @app_name:    This is the unit name of the application that has failed.
 * @app_status:  This can be used to specify the status of the application
 *               that has failed.
 *               It will be based upon the enum NHM_ApplicationStatus_e.
 * @user_data:   Pointer to optional user data
 *
 * This function is called from dbus when a NHM client wants to register
 * that an application has failed or recovered from a previous failure.
 *
 * Return value: Always %TRUE. Method has been processed.
 */
static gboolean
nhm_main_register_app_status_cb(NhmDbusInfo           *object,
                                GDBusMethodInvocation *invocation,
                                const gchar           *app_name,
                                gint                   app_status,
                                gpointer               user_data)
{

  nhm_main_register_app_status(app_name, (NhmAppStatus_e) app_status);
  nhm_dbus_info_complete_register_app_status(object, invocation);

  return TRUE;
}


/**
 * nhm_main_app_request_restart_cb:
 * @result:    Result of the RestartRequest
 * @user_data: Optional user data (invocation object)
 *
 * The callback was passed when a restart was requested from an application in
 * nhm_main_request_node_restart_cb(). The function translates the NSM return
 * to an NHM return and finishes the original dbus call to the NHM.
 */
static void
nhm_main_app_request_restart_cb(NsmErrorStatus_e result,
                                gpointer         user_data)
{
  /* Complete D-Bus call. Send return to D-Bus caller. */
  nhm_dbus_info_complete_request_node_restart(dbus_nhm_info_obj,
                                              (GDBusMethodInvocation*) user_data,
                                                (result == NsmErrorStatus_Ok)
                                              ? (gint) NhmErrorStatus_Ok
                                              : (gint) NhmErrorStatus_Error);
}


/**
 * nhm_main_request_node_restart_cb:
 * @object:     Pointer to NhmDbusInfo object
 * @invocation: Pointer to D-Bus invocation of this call
 * @app_name:   This is the unit name of the application that has failed.
 * @user_data:  Pointer to optional user data
 *
 * This function is called from dbus when a NHM client wants to request a
 * node restart if a critical application can not be recovered. The NHM
 * will have the possibility to internally evaluate whether the failed
 * application is important enough to warrant the restarting of the node.
 * The NHM will then forward the request to the NSM who will evaluate
 * whether a restart is allowed at the current time.
 *
 * Return value: Always %TRUE. Method has been processed.
 */
static gboolean
nhm_main_request_node_restart_cb(NhmDbusInfo           *object,
                                 GDBusMethodInvocation *invocation,
                                 const gchar           *app_name,
                                 gpointer               user_data)
{
  /* Check if the app. is on the black list "no_restart_apps" */
  if(nhm_helper_str_in_strv(app_name, nhm_main_config->no_restart_apps) == FALSE)
  {
    /* The app is not on the black list. Forward the request to the NSM. */
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Restart request from app. accepted.");
            DLT_STRING("AppName:"); DLT_STRING(app_name));

    nhm_nsm_request_restart(NsmRestartReason_ApplicationFailure,
                            NSM_SHUTDOWNTYPE_NORMAL,
                            &nhm_main_app_request_restart_cb,
                            (gpointer) invocation);
  }
  else
  {
    /* Complete D-Bus call. Send return to D-Bus caller. */
    nhm_dbus_info_complete_request_node_restart(object,
                                                invocation,
                                                (gint) NhmErrorStatus_RestartNotPossible);

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Restart request from app. rejected.");
            DLT_STRING("AppName:"); DLT_STRING(app_name));
  }

  return TRUE;
}


/**
 * nhm_main_start_wdog:
 *
 * The function reads the watchdog timeout value from the environment and starts
 * a cyclic timer if a timeout is configured.
 */
static void
nhm_main_start_wdog(void)
{
  const gchar *wdog_str_us = NULL;
  gchar       *endptr      = NULL;
  guint64      wdog_us     = 0;
  guint        wdog_ms     = 0;

  wdog_str_us = g_getenv("WATCHDOG_USEC");

  if(wdog_str_us != NULL)
  {
    wdog_us = g_ascii_strtoull(wdog_str_us, &endptr, 10);

    if(    (*endptr == '\0'       )  /* Parsed to end of string */
        && (endptr  != wdog_str_us)) /* String was not empty    */
    {
      wdog_us /= 2000; /* convert us to ms and get half timeout */
      wdog_ms = (wdog_us > G_MAXUINT) ? G_MAXUINT : (guint) wdog_us;

      (void) g_timeout_add(wdog_ms, &nhm_main_timer_wdog_cb, NULL);

      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Started watchdog timer.");
              DLT_STRING("Cycle:"); DLT_UINT(wdog_ms); DLT_STRING("ms"));
    }
    else
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Watchdog initialization failed.");
              DLT_STRING("Error: Failed to parse WATCHDOG_USEC.");
              DLT_STRING("Value:"); DLT_STRING(wdog_str_us));
    }
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NHM: Watchdog timeout not configured."));
  }
}


/**
 * nhm_main_timer_wdog_cb:
 * @user_data: Optional user data
 *
 * The function is a timer callback, used to trigger the watchdog periodically.
 *
 * Return value: Always %TRUE to keep timer for callback alive.
 */
static gboolean
nhm_main_timer_wdog_cb(gpointer user_data)
{
  (void) sd_notify(0, "WATCHDOG=1");
  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Triggered systemd WDOG."));

  return TRUE;
}


/**
 * nhm_main_lc_request_cb:
 * @shutdown_type: Type of the shut down (NSM_SHUTDOWN_TYPE_*)
 * @request_id:    ID of shut down request. Used for async. completion call
 *
 * The function is callback registered in nhm-nsm.c that is called when the 
 * NSM wants us to shut down (or run up).
 *
 * Return value: NHM's return on LC request.
 */
static NhmErrorStatus_e
nhm_main_lc_request_cb(const guint shutdown_type,
                       const guint request_id)
{
  NsmErrorStatus_e error = NsmErrorStatus_NotSet;

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Received Lifecycle request."));

  if(shutdown_type == NSM_SHUTDOWNTYPE_RUNUP)
  {
    state = NHM_NODESTATE_STARTED;
    nhm_userland_start(&nhm_main_config->userland,
                       &nhm_main_userland_failed_cb);
  }
  else
  {
    nhm_userland_stop();
    state = NHM_NODESTATE_SHUTDOWN;
  }

  /* Persist shutdown flag */
  if(nhm_data_write_shutdown_flag(state) == TRUE)
  {
    error = NsmErrorStatus_Ok;
  }
  else
  {
    error = NsmErrorStatus_Error;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to update shutdown flag"));
  }

  if(error == NsmErrorStatus_Ok)
  {
    if (nhm_data_lock_persistence(state == NHM_NODESTATE_SHUTDOWN) == FALSE)
    {
      error = NsmErrorStatus_Error;
    }
  }

  return error;
}


/**
 * nhm_main_bus_acquired_cb:
 * @connection: Connection, which was acquired
 * @bus_name:   Bus name
 * @user_data:  Optionally user data
 *
 * The function is called when a connection to the D-Bus could be established.
 */
static void
nhm_main_bus_acquired_cb(GDBusConnection *connection,
                         const gchar     *bus_name,
                         gpointer         user_data)
{
  GError    *error   = NULL;
  NhmLcInfo *lc_info = NULL;

  /* "Protect" NHM from exit when conn. fails. Important to monitor dbus */
  g_dbus_connection_set_exit_on_close(connection, FALSE);

  /* The first array element always has to be the current LC. Create it! */
  nodeinfo = g_ptr_array_new_with_free_func(&nhm_data_free_lc);
  lc_info = g_new(NhmLcInfo, 1);

  /* Load shutdown flag. Indicates if last LC was regular shut down */
  lc_info->start_state = nhm_data_read_shutdown_flag();
  lc_info->failed_apps = NULL;
  g_ptr_array_add(nodeinfo, (gpointer) lc_info);

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Previous shutdown was");
          DLT_STRING(  (lc_info->start_state == NHM_NODESTATE_SHUTDOWN)
                      ? "complete" : "incomplete"));

  /* Read data of prev. LCs. They are added to 'nodeinfo' after current LC */
  if(nhm_data_read_node(nodeinfo, nhm_main_config->max_lc_count) != TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to load historic data."));
  }

  /* Create skeleton object, register signals and export interfaces */
  dbus_nhm_info_obj = nhm_dbus_info_skeleton_new();

  (void) g_signal_connect(dbus_nhm_info_obj,
                          "handle-register-app-status",
                          G_CALLBACK(nhm_main_register_app_status_cb),
                          NULL);

  (void) g_signal_connect(dbus_nhm_info_obj,
                          "handle-read-statistics",
                          G_CALLBACK(nhm_main_read_statistics_cb),
                          NULL);

  (void) g_signal_connect(dbus_nhm_info_obj,
                          "handle-read-app-statistics",
                          G_CALLBACK(nhm_main_read_app_statistics_cb),
                          NULL);

  (void) g_signal_connect(dbus_nhm_info_obj,
                          "handle-request-node-restart",
                          G_CALLBACK(nhm_main_request_node_restart_cb),
                          NULL);

  (void) g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(dbus_nhm_info_obj),
                                          connection,
                                          NHM_INFO_OBJECT,
                                          &error);
  if(error != NULL)
  {
    /* Critical error: The interface could not be exported. Stop the NHM. */
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Bus acquired actions failed.");
            DLT_STRING("Error: Could not export D-Bus object.");
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);

    nhm_main_exit_mainloop(EXIT_FAILURE);
  }
}


/**
 * nhm_main_userland_failed_cb:
 *
 * The callback was registered hwne userland check hs been started
 * with nhm_userland_start(). It is called in case a userland check
 * fails. According to the architecture, in this case a target restart
 * is requested.
 */
static void
nhm_main_userland_failed_cb(void)
{
  /* Request a restart of the target */
  nhm_nsm_request_restart(NsmRestartReason_ApplicationFailure,
                          NSM_SHUTDOWNTYPE_NORMAL,
                          NULL,
                          NULL);
}


/**
 * nhm_main_name_acquired_cb:
 * @connection: Connection over which the bus name was acquired
 * @bus_name:   Acquired bus name
 * @user_data:  Optionally user data
 *
 * The function is called when the "bus name" could be acquired on the D-Bus.
 */
static void
nhm_main_name_acquired_cb(GDBusConnection *connection,
                          const gchar     *bus_name,
                          gpointer         user_data)
{
  /* The NHM is now completely functional. Reset the shutdown flag */
  if(nhm_data_write_shutdown_flag(NHM_NODESTATE_STARTED) != TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to update shutdown flag."));
  }

  /* Write initial state of current LC (no apps failed) and last prev. LCs*/
  if(nhm_data_write_node(nodeinfo, nhm_main_config->max_lc_count) != TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to write initial LC data."));    
  }

  /* Start userland check and connect to systemd  */
  nhm_userland_start(&nhm_main_config->userland, &nhm_main_userland_failed_cb);
  nhm_systemd_connect(&nhm_main_register_app_status);

  /* Inform systemd that we started up and start timer for systemd WDOG */
  nhm_main_start_wdog();

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Successfully obtained D-Bus name."));
}


/**
 * nhm_main_name_lost_cb:
 * @connection:      Connection. If it is NULL, no D-Bus connection could be
 *                   established. Otherwise the bus name was lost.
 * @param bus_name:  Bus name
 * @param user_data: Optionally user data
 *
 * The function is called if either no connection to D-Bus could be established
 * or the bus name could not be acquired.
 */
static void
nhm_main_name_lost_cb(GDBusConnection *connection,
                      const gchar     *bus_name,
                      gpointer         user_data)
{
  /* If the connection pointer is NULL connection has been lost */
  if(connection == NULL)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: nhm_main_name_lost_cb: D-Bus connection failed."));
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: nhm_main_name_lost_cb: D-Bus name not obtained or lost."));
  }

  /* Cancel loop in all cases */
  nhm_main_exit_mainloop(EXIT_FAILURE);

}


/**
 * nhm_main_free_nhm_objects:
 *
 * Destroy all objects that could have been created during mainloop run.
 */
static void
nhm_main_free_nhm_objects(void)
{
  /* Free the skeleton object (if there was one) */
  if(dbus_nhm_info_obj != NULL)
  {
    g_object_unref(dbus_nhm_info_obj);
    dbus_nhm_info_obj = NULL;
  }

  /* Free the list of currently failed apps */
  g_slist_free_full(current_failed_apps, &nhm_main_free_current_failed_app);
  current_failed_apps = NULL;

  /* Free the array of life cycle info */
  if(nodeinfo != NULL)
  {
    g_ptr_array_unref(nodeinfo);
    nodeinfo = NULL;
  }
}


/**
 * nhm_main_init:
 *
 * Initializes the file local variables used by the NHM.
 */
static void
nhm_main_init(void)
{
  /* main control */
  mainreturn = EXIT_FAILURE;
  mainloop   = NULL;

  /* dbus connection */
  dbus_nhm_info_obj = NULL;

  /* run time data */
  nodeinfo             = NULL;
  current_failed_apps  = NULL;

  /* config stuff */
  nhm_main_config = NULL;
}


/**
 * nhm_main_on_sigterm:
 * @user_data: Optional userdata, configured when signal was registered.
 *
 * Callback when the SIGTERM signal arrives.
 */
static gboolean
nhm_main_on_sigterm(gpointer user_data)
{

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Received SIGTERM. Going to shut down"));

  nhm_main_exit_mainloop(EXIT_SUCCESS);

  return TRUE;
}


/******************************************************************************
*
* Interfaces. Exported functions.
*
******************************************************************************/

/**
 *
 * Main function of the executable. Starts the NHM, connects to D-Bus,
 * publishes the interface and waits for calls.
 *
 * @return EXIT_SUCCESS: The executable ended without errors.
 *         EXIT_FAILURE: There was an error.
 */
int
main(void)
{
  /* Register NHM for DLT */
  DLT_REGISTER_APP("NHM", "Node Health Monitor");
  DLT_REGISTER_CONTEXT(nhm_helper_trace_ctx, "016", "Context for the NHM");

  /* Print first msg. to show that NHM is going to start */
  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: NodeHealthMonitor started."),
          DLT_STRING("Version:"), DLT_STRING(VERSION ));

#if !GLIB_CHECK_VERSION(2,36,0)
    /* Initialize glib for using "g" types. Only necessary until version 2.36 */
    g_type_init();
#endif

  /* Initialize components variables */
  nhm_main_init();

  /* Initialize the PCL */
  if(nhm_data_init() != TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NHM: Failed to init data access."));
  }

  /* Load config and prepare checks. Default config used in case of errors */
  nhm_main_config = nhm_config_load();

  /* Connect to NSM, before offering services. Don't start if it doesn't work */
  if(nhm_nsm_connect(&nhm_main_lc_request_cb) == TRUE)
  {
    mainloop = g_main_loop_new(NULL, FALSE);

    (void) g_bus_own_name((GBusType) NHM_BUS_TYPE,
                          NHM_BUS_NAME,
                          G_BUS_NAME_OWNER_FLAGS_NONE,
                          &nhm_main_bus_acquired_cb,
                          &nhm_main_name_acquired_cb,
                          &nhm_main_name_lost_cb,
                          NULL,
                          NULL);

    /* Add source to catch SIGTERM signal */
    g_unix_signal_add(SIGTERM, &nhm_main_on_sigterm, NULL);

    /* Blocking function, returns in case of an error or if app. shuts down */
    g_main_loop_run(mainloop);

    /* Disconnect from systemd observation */
    nhm_systemd_disconnect();

    /* Free objects created during main loop run */
    nhm_main_free_nhm_objects();

    /* Free resources of the main loop */
    g_main_loop_unref(mainloop);
  }
  else
  {
    mainreturn = EXIT_FAILURE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to start NodeHealthMonitor.");
            DLT_STRING("Error:"); DLT_STRING("Could not connect to NSM"));
  }

  /* Free objects created by NSM connection */
  nhm_nsm_disconnect();

  /* Free objects used by checks */
  nhm_userland_stop();

  /* Free objects created by config. load */
  nhm_config_free(nhm_main_config);

  if(nhm_data_deinit() != TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NHM: Failed to deinit data access."));
  }

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: NodeHealthMonitor stopped."));

  /* Unregister NSM from DLT */
  DLT_UNREGISTER_CONTEXT(nhm_helper_trace_ctx);
  DLT_UNREGISTER_APP();

  return mainreturn;
}

/**
 * nhm_main_exit_mainloop:
 *
 * @main_ret_val  Used at the end of main function of NHM as exit code.
 *
 * The function will quit the main loop and set the main exit value with
 * the value provided in main_ret_val.
 */
void
nhm_main_exit_mainloop(gint main_ret_val)
{
  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: nhm_main_exit_mainloop called."));

  mainreturn = main_ret_val;
  g_main_loop_quit(mainloop);
}
