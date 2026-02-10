/* NRM - NodeResourceManager
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Corneliu Manea <corneliu.manea@continental-corporation.com>
 */

/**
 * SECTION:nrm-main
 * @title: NodeResourceManager (NRM): main class
 * @short_description: nrm main loop
 *
 * This module links dbus methods and signals with cgroups monitoring
 */

/*********************************************************************************************************************
 *
 * H E A D E R D S
 *
**********************************************************************************************************************/
#include <gio/gio.h> /* GLib and D-Bus handling */
#include <stdio.h>
#include <stdlib.h>
#include <systemd/sd-daemon.h>
#include <glib.h> /* gtypes        */
#include "../gen/NodeResourceManagerInfoGen.h"
#include "../inc/private/CGroupsMonitor.h"
#include "../inc/private/NrmSessionManager.h"
#include "../inc/private/NodeResourceManagerConfig.h"

/*********************************************************************************************************************
 *
 * D E F I N E S
 *
**********************************************************************************************************************/
#define HDR               "NodeResourceManagerInfo service: "
#define ONE_SEC_IN_US             1000000
#define MIN_SYSTEMD_TIMEOUT_US    (2 * ONE_SEC_IN_US)
DLT_DECLARE_CONTEXT(NrmiCtx)

/*********************************************************************************************************************
 *
 * G L O B A L   V A R I A B L E S
 *
**********************************************************************************************************************/
static GMainLoop          *g_pMainLoop          = NULL;
static Nrmi               *g_pNrmiSkeleton      = NULL;
static gboolean            g_bMonitorDone        = FALSE;

/*********************************************************************************************************************
 *
 * L O C A L   F U N C T I O N   D E C L A R A T I O N S
 *
**********************************************************************************************************************/
static void nrm_on_bus_acquired_cb(GDBusConnection *connection, const gchar* name, gpointer user_data);
static void nrm_on_name_acquired_cb(GDBusConnection *connection, const gchar* name, gpointer user_data);
static void nrm_on_name_lost_cb(GDBusConnection *connection, const gchar* name, gpointer user_data);
static gboolean nrm_on_handle_get_memory_status(Nrmi *pObject,
    GDBusMethodInvocation *pInvocation,
    const gchar *arg_GroupName);

static gboolean nrm_on_handle_get_processor_usage(Nrmi *pObject,
    GDBusMethodInvocation *pInvocation,
    const gchar *arg_GroupName);

static gboolean nrm_retrigger_watchdog_cb(gpointer user_data_param);
static guint nrm_get_wdog_retrigger_rate( void );


/*********************************************************************************************************************
 *
 * F U N C T I O N   D E F I N I T I O N S
 *
**********************************************************************************************************************/

int main(void)
{
  /* Function local variables                           */
  uint u32ConnectionId = 0;    /* D-Bus connection ID  */
  NrmConfig* nrm_cfg = NULL;

  gboolean bRes = FALSE;

  DLT_REGISTER_APP("NRM","NodeResourceManagement App");
  DLT_REGISTER_CONTEXT(NrmiCtx, "015", "NodeResourceManagement");

  nrm_log_str( "NodeResourceManager Service starting... ", HDR, DLT_LOG_INFO );

#if !GLIB_CHECK_VERSION(2,36,0)
  /* Initialize glib for using "g" types. Only necessary until version 2.36 */
  g_type_init();
#endif

  nrm_cfg = nrm_config_load();

  if( NULL != nrm_cfg )
  {
	  bRes = cgm_mem_set_soft_limit(nrm_cfg->mem_soft_limit);
	  if(FALSE == bRes)
	  {
		  nrm_log_str( "Could not set mem soft limit from conf file. Invalid value. ", HDR, DLT_LOG_ERROR );
	  }

	  bRes = cgm_mem_set_hard_limit(nrm_cfg->mem_hard_limit);
	  if(FALSE == bRes)
	  {
		  nrm_log_str( "Could not set mem hard limit from conf file. Invalid value. ", HDR, DLT_LOG_ERROR );
	  }
  }
  else
  {
	  nrm_log_str( "nrm_config_load return NULL", HDR, DLT_LOG_ERROR );
  }

  /* Create the main loop */
  g_pMainLoop = g_main_loop_new(NULL, FALSE);

  /* Connect to the D-Bus. Obtain a bus name to offer NodeStateManager objects */
  u32ConnectionId = g_bus_own_name( (GBusType)NRM_BUS_TYPE
      , NRM_BUS_NAME
      , G_BUS_NAME_OWNER_FLAGS_NONE
      , &nrm_on_bus_acquired_cb
      , &nrm_on_name_acquired_cb
      , &nrm_on_name_lost_cb
      , NULL
      , NULL);

  nrm_log_str( "NodeResourceManager Service started.", HDR, DLT_LOG_INFO);

  g_bMonitorDone = (gboolean)FALSE;
  if( TRUE == cgm_start_cgroups_monitor() )
  {
    nrm_log_str("CGrpoupsMonitor started OK", HDR, DLT_LOG_INFO);
  }

  /* The main loop is only canceled if the Node is completely shut down or the D-Bus connection fails */
  g_main_loop_run(g_pMainLoop);

  /* Unregister session that was created when dbus connection was obtained */
  (void) nrm_session_manager_unregister();

  /* If the main loop returned, clean up. Release bus name and main loop */
  g_bus_unown_name(u32ConnectionId);
  g_main_loop_unref(g_pMainLoop);

  /* Release the (created) skeleton object */
  if( NULL != g_pNrmiSkeleton)
  {
    g_object_unref(g_pNrmiSkeleton);
  }
  g_bMonitorDone = TRUE;
  nrm_config_free(nrm_cfg);

  nrm_log_str( "Service stopped.", HDR, DLT_LOG_INFO );

  DLT_UNREGISTER_CONTEXT(NrmiCtx);
  DLT_UNREGISTER_APP();

  return 0;
}

/*******************************************************************************************************
 *
 * Called when a connection to the D-Bus is established.
 * The objects are exported here.
 *
 * @param connection: Pointer to the connection
 * @param name:       Bus name
 * @param user_data:   User data, optional
 *
 * @return void
 *
 *******************************************************************************************************/
static void nrm_on_bus_acquired_cb(GDBusConnection *connection, const gchar* name, gpointer user_data)
{
  GError *pError = NULL;
  static GDBusConnection    *pBusConnection = NULL;
  /* Store the connection. It is needed to create proxies for lifecycle clients */
  pBusConnection = connection;

  /* create real object to offer on the DBus */
  g_pNrmiSkeleton = nrmi__skeleton_new();

  /* here you can do other module initialization which were dependent on DBUS connection */
  (void) nrm_session_manager_register(connection, NrmMemSession_Normal);

  /* Connect signals to call methods for node resource manager functions. No need to save returned handler ID */
  (void) g_signal_connect(g_pNrmiSkeleton
      , "handle-get-memory-status"
      ,  G_CALLBACK(&nrm_on_handle_get_memory_status)
      , user_data);
  (void) g_signal_connect(g_pNrmiSkeleton
      , "handle-get-processor-usage"
      ,  G_CALLBACK(&nrm_on_handle_get_processor_usage)
      , user_data);
  /* for signals just signal name (lower case and '-') Example: GetStatus => get-status */
  /* Attach interfaces to the objects and export them */
  if(TRUE == g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(g_pNrmiSkeleton),
      pBusConnection,
      NRM_MGR_OBJ_PATH,
      &pError))
  {
    nrm_log_str("Successfully connected to D-Bus and exported object", HDR, DLT_LOG_INFO);
  }
  else
  {
    /* Error: The NRMI interface could not be exported. */
    nrm_log_str("Failed to export NRMI object", HDR, DLT_LOG_ERROR );
    g_main_loop_quit(g_pMainLoop);
  }
}


/*********************************************************************************************************
 *
 * Called when the "bus name" could be acquired on the D-Bus.
 *
 * @param connection: Connection for which the bus name was acquired
 * @param name:       Bus name
 * @param user_data:   User data, optional
 *
 * @return void
 *
 *********************************************************************************************************/
static void nrm_on_name_acquired_cb(GDBusConnection *connection, const gchar* name, gpointer user_data)
{
  /* Trace success */
  gchar strLog[ MAX_LOG_SIZE ];
  guint uRetriggerRate = 0;

  (void)snprintf(strLog, MAX_LOG_SIZE, "successfully obtained D-Bus name: %s", name);
  nrm_log_str( strLog, HDR, DLT_LOG_INFO);

  uRetriggerRate = nrm_get_wdog_retrigger_rate();

  /* Start timer for systemd WDOG */
  g_timeout_add(uRetriggerRate, &nrm_retrigger_watchdog_cb, NULL);
}


/*****************************************************************************************************
 *
 * Called if either no connection to D-Bus could be established or the bus name could not be acquired.
 *
 * @param connection: Connection. If it is NULL, the D-Bus connection could not be established,
 *                     if not, the bus name was lost.
 * @param name:       Bus name.
 * @param user_data:   User data, optional.
 *
 * @return void
 *
 *****************************************************************************************************/
static void nrm_on_name_lost_cb(GDBusConnection *connection, const gchar* name, gpointer user_data)
{
  if(connection == NULL)
  {
    /* Error: If connection is NULL, the connection could not be established. */
    nrm_log_str( "Failed to establish D-Bus connection.", HDR, DLT_LOG_INFO);
  }
  else
  {
    /* Error: Connection established, but name not obtained. This might be a second instance of NRM */
    nrm_log_str( "Failed to obtain bus name.", HDR, DLT_LOG_ERROR );
  }
  /* In both cases leave the main loop. */
  g_main_loop_quit(g_pMainLoop);
}

/*********************************************************************
 *
 * Callback for "getmemorystatus" method call from bus.
 *
 * @param pObject:           Pointer to a Nrmi structure
 * @param pInvocation:       Pointer to method invocation object
 * @param arg_GroupName:     cgroup name
 *
 * @return:                  TRUE:  Tell D-Bus that method succeeded.
 *                           FALSE: Let  D-Bus send an error.
 *
 *********************************************************************/
static gboolean nrm_on_handle_get_memory_status(Nrmi *pObject, GDBusMethodInvocation *pInvocation, const gchar *arg_GroupName)
{
  gchar strLog[ MAX_LOG_SIZE ];

  NrmMemStatus_e eMemStatus = NrmMemStatus_Normal;
  guint32 uCurrentUsage = 0;
  NrmErrorStatus_e eErrorStatus = NrmErrorStatus_Ok;

  (void)snprintf( strLog, MAX_LOG_SIZE, "Function 'nrm_on_handle_get_memory_status' has been called (received signal 'handle-get-memory-status') for group %s\n", arg_GroupName);
  nrm_log_str( strLog, HDR, DLT_LOG_INFO );

  eErrorStatus = cgm_get_group_memory_status( arg_GroupName, &uCurrentUsage, &eMemStatus );

  /* Complete this function call. Pass return value */
  nrmi__complete_get_memory_status ( pObject, pInvocation, (gint)eMemStatus, (guint)uCurrentUsage, (gint)eErrorStatus );


  return TRUE; /* Return TRUE so D-Bus does not send errors */
}


/**********************************************************************************************************************
 *
 * The function is called from the g_main_loop, when the "hangup" GetProcessorUsage is called.
 *
 * @param pObject:           Pointer to a Nrmi object
 * @param pInvocation:       Pointer to method invocation object
 * @param arg_GroupName:     control group name
 *
 * @return:                  TRUE:  Tell D-Bus that method succeeded.
 *                           FALSE: Let  D-Bus send an error.
 *
 **********************************************************************************************************************/
static gboolean nrm_on_handle_get_processor_usage(Nrmi *pObject, GDBusMethodInvocation *pInvocation, const gchar *arg_GroupName)
{
  uint64_t uUserTime = 0;
  uint64_t uSystemTime = 0;
  NrmErrorStatus_e eErrorStatus = NrmErrorStatus_Ok;

  nrm_log_str( "Function 'nrm_on_handle_get_processor_usage' has been called (received signal 'handle-get-processor-usage')", HDR, DLT_LOG_INFO);

  eErrorStatus = cgm_get_group_processor_usage( arg_GroupName, &uUserTime, &uSystemTime);
  /* Complete this function call. Pass return value */
  nrmi__complete_get_processor_usage (pObject, pInvocation, (guint)uUserTime, (guint)uSystemTime,  (gint)eErrorStatus);


  return TRUE; /* Return TRUE so D-Bus does not send errors */
}
/**********************************************************************************************************************
 *
 * Sends CGroupMemoryUsage Signal
 *
 * @param strGrpName:       control group name
 * @param eMemStatus:       Memory status
 *
 * @return:                  TRUE:  Signal sent
 *                           FALSE: NULL g_pNrmiSkeleton
 *
 **********************************************************************************************************************/
gboolean nrm_send_cgroup_memory_usage_signal( const gchar * strGrpName, NrmMemStatus_e eMemStatus )
{
  gboolean bRet = FALSE;

  switch(eMemStatus)
  {
    case NrmMemStatus_Normal:
      (void) nrm_session_manager_set(NrmMemSession_Normal);
    break;

    case NrmMemStatus_Soft:
      (void) nrm_session_manager_set(NrmMemSession_Soft);
    break;

    default:
      (void) nrm_session_manager_set(NrmMemSession_Hard);
    break;
  }

  if( NULL != g_pNrmiSkeleton )
  {
    nrm_log_str( "nrm_send_cgroup_memory_usage_signal", HDR, DLT_LOG_INFO);
    /* send signal here */
    nrmi__emit_cgroup_memory_status ( g_pNrmiSkeleton, strGrpName, (gint)eMemStatus);
    bRet = TRUE;
  }
  return bRet;
}

/**********************************************************************************************************************
 *
 * Sends NodeUsageSignal Signal
 *
 * @param eMemStatus:       Memory status
 *
 * @return:                  TRUE:  Signal sent
 *                           FALSE: NULL g_pNrmiSkeleton
 *
 **********************************************************************************************************************/
gboolean nrm_send_node_usage_signal( NrmMemStatus_e eMemStatus )
{
  gboolean bRet = FALSE;

  if( NULL != g_pNrmiSkeleton )
  {
    /* send signal here */
    nrmi__emit_node_memory_status ( g_pNrmiSkeleton, (gint)eMemStatus);
    bRet = TRUE;
  }
  return bRet;
}

/**********************************************************************************************************************
 * nrm_is_monitoring_done
 *
 *
 * @return:                  TRUE:  service stopped
 *                           FALSE: service running
 *
 **********************************************************************************************************************/

gboolean nrm_is_monitoring_done( void )
{
  return g_bMonitorDone;
}

/**********************************************************************************************************************
 * log a string w
 *
  * @param strHdr:            string log
 *
 *
 **********************************************************************************************************************/

void nrm_log_str( char* strLog, char* strHeader, DltLogLevelType logType  )
{
  DLT_LOG(NrmiCtx, logType,  DLT_STRING(strHeader); DLT_STRING(strLog) );
/*  (void)printf( "%s %s\n", strHeader, strLog ); */
}

/**
 * nrm_retrigger_watchdog_cb:
 * @user_data_param: Optional user data
 *
 * The function is a timer callback, used to trigger the watchdog periodically.
 *
 * Return value: Always %TRUE to keep timer for callback alive.
 */
static gboolean nrm_retrigger_watchdog_cb(gpointer user_data_param)
{
  nrm_log_str("NRM: nrm_retrigger_watchdog_cb", HDR, DLT_LOG_DEBUG);
  (void) sd_notify(0, "WATCHDOG=1");
  nrm_log_str("NRM: Triggered systemd WDOG.", HDR, DLT_LOG_DEBUG);

  return (gboolean)TRUE;
}

static guint nrm_get_wdog_retrigger_rate( void ) /* returns the value in [s] */
{
  gchar strLog[ MAX_LOG_SIZE ];
  const gchar *sWdogSec   = NULL;
  guint        u32WdogMSec = 0;

  sWdogSec = g_getenv("WATCHDOG_USEC");

  if(NULL == sWdogSec)
  {
    nrm_log_str( "Daemon not observed by WDOG", HDR, DLT_LOG_INFO);
  }
  else
  {
    u32WdogMSec = (guint)strtoul(sWdogSec, NULL, 10);

    /* The min. valid value for systemd is 1 s => WATCHDOG_USEC at least needs to contain 1.000.000 us */
    if( u32WdogMSec < MIN_SYSTEMD_TIMEOUT_US )
    {
      (void)snprintf( strLog, MAX_LOG_SIZE, "Error: Invalid WDOG config: WATCHDOG_USEC: %d", u32WdogMSec);
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR);
    }
    else
    {
      u32WdogMSec /= 2 * 1000;
      (void)snprintf( strLog, MAX_LOG_SIZE, "WDOG retrigger rate [ms]: %d", u32WdogMSec);
      nrm_log_str( strLog, HDR, DLT_LOG_INFO);
    }
  }

  return u32WdogMSec;
}
