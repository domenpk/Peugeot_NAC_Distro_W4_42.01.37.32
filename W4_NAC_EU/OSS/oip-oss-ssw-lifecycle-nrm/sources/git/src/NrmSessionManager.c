/* NRM - NodeResourceManager
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION:nrm-session-manager
 * @title: NodeResourceManager (NRM): session manager
 * @short_description: communication with NSM
 *
 * Source code to communicate with the NodeStateManager (NSM)
 *
 */

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                                      */
#include "../inc/private/NrmSessionManager.h" /* Own header    */
#include "../inc/private/CGroupsMonitor.h"    /* DLT context   */
#include "../inc/public/NodeResourceMgr.h"    /* Session state */

/* System header files                                         */
#include <stdio.h>                            /* NULL          */
#include <dlt.h>                              /* Log and trace */
#include <gio/gio.h>                          /* gdbus         */
#include <glib.h>                             /* variant types */
#include <NodeStateTypes.h>


/*******************************************************************************
*
* Local constants and variables
*
*******************************************************************************/

/** Application (service) name to register at NSM as session owner */
const gchar *g_sNrmServiceName = "nrm.service";

/** Timeout in [ms] for synchronous NSM dbus calls                 */
const guint g_iNrmNsmCallTimeout = 2000u;

/** Stores connection and indicates if NsmInit has been called successfully */
GDBusConnection *g_pNsmConnection = NULL;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/**
 * NsmInit:
 * \pConnection Pointer to a connection on the dbus where NSM is started
 * \eInitialStatus Initial state for setting the session #NRM_NSM_SESSION
 *
 * The function will register the management session #NRM_NSM_SESSION and
 * store a reference of \pConnection for further NSM communication.
 *
 * \return #TRUE if session at NSM has been registered. Otherwise #FALSE.
 */
gboolean
nrm_session_manager_register(GDBusConnection       *pConnection,
                          const NrmMemSession_e  eInitialStatus)
{
  gboolean          retVal     = FALSE;
  GError           *pError     = NULL;
  GVariant         *pNsmRetval = NULL;
  NsmErrorStatus_e  eNsmRetval = NsmErrorStatus_Ok;

  DLT_LOG(NrmiCtx,
          DLT_LOG_INFO,
          DLT_STRING("NRM: Register session at NSM.");
          DLT_STRING("Session:"); DLT_STRING(NRM_NSM_SESSION);
          DLT_STRING("State:");   DLT_INT(eInitialStatus));

  if(pConnection != NULL)
  {
    /* Call the NSM synchronously to get result for further initialization */
    pNsmRetval = g_dbus_connection_call_sync(pConnection,
                                             NSM_BUS_NAME,
                                             NSM_CONSUMER_OBJECT,
                                             "org.genivi.NodeStateManager.Consumer",
                                             "RegisterSession",
                                             g_variant_new("(ssii)",
                                                           NRM_NSM_SESSION,
                                                           g_sNrmServiceName,
                                                           (gint) NsmSeat_Driver,
                                                           (gint) eInitialStatus),
                                             (const GVariantType*) "(i)",
                                             G_DBUS_CALL_FLAGS_NONE,
                                             g_iNrmNsmCallTimeout,
                                             NULL,
                                             &pError);

    if(pError == NULL)
    {
      /* NSM successfully called. Check its return value. */
      g_variant_get(pNsmRetval, "(i)", &eNsmRetval);
      g_variant_unref(pNsmRetval);

      if(eNsmRetval == NsmErrorStatus_Ok)
      {
        /* Session registration succeeded. */
        retVal = TRUE;
        g_pNsmConnection = pConnection;
        g_object_ref(g_pNsmConnection);
      }
      else
      {
        /* Error: Invalid NSM return. */
        DLT_LOG(NrmiCtx,
                DLT_LOG_ERROR,
                DLT_STRING("NRM: Failed to register NSM session.");
                DLT_STRING("Reason: Invalid NSM return.");
                DLT_STRING("Return:"); DLT_INT(eNsmRetval));
      }
    }
    else
    {
      /* Error: NSM dbus call to NSM failed. */
      DLT_LOG(NrmiCtx,
              DLT_LOG_ERROR,
              DLT_STRING("NRM: Failed to register NSM session.");
              DLT_STRING("Reason: NSM dbus call failed.");
              DLT_STRING("Error:"); DLT_STRING(pError->message));
      g_error_free(pError);
    }
  }
  else
  {
    DLT_LOG(NrmiCtx,
            DLT_LOG_ERROR,
            DLT_STRING("NRM: Failed to register NSM session.");
            DLT_STRING("Reason: Invalid connection passed."));
  }

  return retVal;
}


/**
 * NsmSetSession:
 * \eStatus Session state to be set
 *
 * Set the state of the #NRM_NSM_SESSION session.
 *
 * \return #TRUE if session state at NSM has been set. Otherwise #FALSE.
 */
gboolean
nrm_session_manager_set(const NrmMemSession_e eStatus)
{
  gboolean          retVal     = FALSE;
  GError           *pError     = NULL;
  GVariant         *pNsmRetval = NULL;
  NsmErrorStatus_e  eNsmRetval = NsmErrorStatus_Ok;

  DLT_LOG(NrmiCtx,
          DLT_LOG_INFO,
          DLT_STRING("NRM: Set session state at NSM.");
          DLT_STRING("Session:"); DLT_STRING(NRM_NSM_SESSION);
          DLT_STRING("State:");   DLT_INT(eStatus));

  if(g_pNsmConnection != NULL)
  {
    pNsmRetval = g_dbus_connection_call_sync(g_pNsmConnection,
                                             NSM_BUS_NAME,
                                             NSM_CONSUMER_OBJECT,
                                             "org.genivi.NodeStateManager.Consumer",
                                             "SetSessionState",
                                             g_variant_new("(ssii)",
                                                           NRM_NSM_SESSION,
                                                           "nrm.service",
                                                           NsmSeat_Driver,
                                                           (gint) eStatus),
                                             (const GVariantType*) "(i)",
                                             G_DBUS_CALL_FLAGS_NO_AUTO_START,
                                             g_iNrmNsmCallTimeout,
                                             NULL,
                                             &pError);
    if(pError == NULL)
    {
      /* NSM successfully called. Check its return value. */
      g_variant_get(pNsmRetval, "(i)", &eNsmRetval);
      g_variant_unref(pNsmRetval);

      if(eNsmRetval == NsmErrorStatus_Ok)
      {
        /* Session state set. */
        retVal = TRUE;
      }
      else
      {
        /* Error: Invalid NSM return. */
        DLT_LOG(NrmiCtx,
                DLT_LOG_ERROR,
                DLT_STRING("NRM: Failed to set NSM session.");
                DLT_STRING("Reason: Invalid NSM return.");
                DLT_STRING("Return:"); DLT_INT(eNsmRetval));
      }
    }
    else
    {
      /* Error: NSM dbus call to NSM failed. */
      DLT_LOG(NrmiCtx,
              DLT_LOG_ERROR,
              DLT_STRING("NRM: Failed to set NSM session.");
              DLT_STRING("Reason: NSM dbus call failed.");
              DLT_STRING("Error:"); DLT_STRING(pError->message));
      g_error_free(pError);
    }
  }
  else
  {
    DLT_LOG(NrmiCtx,
            DLT_LOG_ERROR,
            DLT_STRING("NRM: Failed to set NSM session.");
            DLT_STRING("Reason: No NSM connection obtained."));
  }

  return retVal;
}


/**
 * NsmDeinit:
 *
 * Unregister session at NSM and dereference dbus connection.
 *
 * \return #TRUE if session at NSM has been unregistered. Otherwise #FALSE.
 */
gboolean
nrm_session_manager_unregister(void)
{
  gboolean          retVal     = FALSE;
  GError           *pError     = NULL;
  GVariant         *pNsmRetval = NULL;
  NsmErrorStatus_e  eNsmRetval = NsmErrorStatus_Ok;

  DLT_LOG(NrmiCtx,
          DLT_LOG_INFO,
          DLT_STRING("NRM: Unregister session at NSM.");
          DLT_STRING("Session:"); DLT_STRING(NRM_NSM_SESSION));

  if(g_pNsmConnection != NULL)
  {
    pNsmRetval = g_dbus_connection_call_sync(g_pNsmConnection,
                                             NSM_BUS_NAME,
                                             NSM_CONSUMER_OBJECT,
                                             "org.genivi.NodeStateManager.Consumer",
                                             "UnRegisterSession",
                                             g_variant_new("(ssi)",
                                                           NRM_NSM_SESSION,
                                                           g_sNrmServiceName,
                                                           (gint) NsmSeat_Driver),
                                             (const GVariantType*) "(i)",
                                             G_DBUS_CALL_FLAGS_NO_AUTO_START,
                                             g_iNrmNsmCallTimeout,
                                             NULL,
                                             &pError);

    if(pError == NULL)
    {
      g_variant_get(pNsmRetval, "(i)", &eNsmRetval);
      g_variant_unref(pNsmRetval);

      if(eNsmRetval == NsmErrorStatus_Ok)
      {
        retVal = TRUE;
      }
      else
      {
        DLT_LOG(NrmiCtx,
                DLT_LOG_ERROR,
                DLT_STRING("NRM: Failed to unregister NSM session.");
                DLT_STRING("Reason: Invalid NSM return.");
                DLT_STRING("Return:"); DLT_INT(eNsmRetval));
      }
    }
    else
    {
      DLT_LOG(NrmiCtx,
              DLT_LOG_ERROR,
              DLT_STRING("NRM: Failed to unregister NSM session.");
              DLT_STRING("Reason: NSM dbus call failed.");
              DLT_STRING("Error:"); DLT_STRING(pError->message));
      g_error_free(pError);
    }

    g_object_unref(g_pNsmConnection);
    g_pNsmConnection = NULL;
  }
  else
  {
    DLT_LOG(NrmiCtx,
            DLT_LOG_ERROR,
            DLT_STRING("NRM: Failed to unregister NSM session.");
            DLT_STRING("Reason: No NSM connection obtained."));
  }

  return retVal;
}
