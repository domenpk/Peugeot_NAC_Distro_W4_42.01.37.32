/*******************************************************************************
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the access to the NodeStateMachine (NSMC)
*
* The NodeStateManager (NSM) loads the NSMC. It finally controls the Lifecycle.
* The implementation to interact with the NSMC is done in this file.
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

/* Component header files                                               */
#include "nsm-nsmc.h"                       /* Own header               */
#include "NodeStateManager.h"               /* NSM types                */
#include "nsm-session.h"                    /* Sessions                 */
#include "nsm-states.h"                     /* States                   */

/* System header files                                                  */
#include <glib.h>                           /* GLib lists               */
#include <gio/gio.h>                        /* GDBus                    */
#include <dlt.h>                            /* DLT traces               */
#include <string.h>                         /* memcpy                   */

/* Generated header files                                               */
#include "NodeStateLifecycleControl.h"      /* LifecycleControl  object */
#include "NodeStateConsumer.h"              /* NodeStateConsumer object */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/

/* Configuration file of the NSM */
#define NSM_CFG_FILE        "/etc/node-state-manager.conf"
#define NSM_DEFAULT_MACHINE "/usr/lib/libNodeStateMachine.so"


/* Function pointers to load NSMC interfaces */
typedef unsigned char    (*NsmNsmcInitFunc)               (void);
typedef unsigned char    (*NsmNsmcLucRequiredFunc)        (void);
typedef NsmErrorStatus_e (*NsmNsmcSetDataFunc)            (NsmDataType_e       data_type,
                                                           unsigned char      *data,
                                                           unsigned int        data_len);
typedef unsigned char    (*NsmNsmcRequestNodeRestartFunc) (NsmRestartReason_e  restart_reason,
                                                           unsigned int        restart_type);
typedef unsigned int     (*NsmNsmcGetInterfaceVersionFunc)(void);


/* Structure defining the NSMC interface */
typedef struct
{
  NsmNsmcInitFunc                init;
  NsmNsmcLucRequiredFunc         luc_required;
  NsmNsmcSetDataFunc             set_data;
  NsmNsmcRequestNodeRestartFunc  request_node_restart;
  NsmNsmcGetInterfaceVersionFunc get_interface_version;
} NsmMachineInterface;


/* Import of DLT contexts */
DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)
DLT_IMPORT_CONTEXT(nsm_nsma_dlt_ctx)


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* D-Bus callbacks */
static gboolean nsm_nsmc_on_request_node_restart(NodeStateLifecycleControl *obj,
                                                 GDBusMethodInvocation     *inv,
                                                 const gint                 restart_reason,
                                                 const guint                restart_type,
                                                 gpointer                   data);
static gboolean nsm_nsmc_on_check_luc_required  (NodeStateLifecycleControl *obj,
                                                 GDBusMethodInvocation     *inv,
                                                 gpointer                   data);

/* Helper function to load machine path */
static gchar* nsm_nsmc_get_machine_path(void);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Interfaces of the NSMC */
static NsmMachineInterface  nsm_nsmc_if;

/* Pointer to a loaded NodeStateMachine */
static GModule             *nsm_nsmc_machine = NULL;

/* Consumer object to set D-Bus properties */
static NodeStateConsumer   *nsm_nsmc_consumer_obj;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nsm_nsmc_on_request_node_restart:
 *
 * @param obj:            Pointer to a LifecycleControl object
 * @param inv:            Pointer to method invocation object
 * @param restart_reason: Restart reason
 * @param restart_type:   Restart type
 * @param data:           Optionally user data (not used)
 * @return:               Always %TRUE.
 *
 * The function is called from the g_main_loop, when the node should be reset.
 */
static gboolean
nsm_nsmc_on_request_node_restart(NodeStateLifecycleControl *obj,
                                 GDBusMethodInvocation     *inv,
                                 const gint                 restart_reason,
                                 const guint                restart_type,
                                 G_GNUC_UNUSED gpointer     data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
          DLT_STRING("NSM: Node restart has been requested."));


  node_state_consumer_set_restart_reason(nsm_nsmc_consumer_obj,
                                       (gint) restart_reason);

  /* Flush the skeleton, so the restart reason is set before
   * the node state signal is sent from the call after it.*/
  g_dbus_interface_skeleton_flush(G_DBUS_INTERFACE_SKELETON (nsm_nsmc_consumer_obj));

  if(nsm_nsmc_if.request_node_restart((NsmRestartReason_e) restart_reason,
                                      (unsigned int)       restart_type) == 0x01)
  {
    retval = NsmErrorStatus_Ok;
  }
  else
  {
    retval = NsmErrorStatus_Error;
  }

  node_state_lifecycle_control_complete_request_node_restart(obj,
                                                             inv,
                                                             (gint) retval);

  return TRUE;
}


/***
 * nsm_nsmc_on_check_luc_required:
 *
 * @param obj:  Pointer to a LifecycleControl object
 * @param inv:  Pointer to method invocation object
 * @param data: Optionally user data (not used)
 * @return:               Always %TRUE.
 *
 * The function is called from the g_main_loop, when check for LUC is required.
 */
static gboolean
nsm_nsmc_on_check_luc_required(NodeStateLifecycleControl *obj,
                               GDBusMethodInvocation     *inv,
                               G_GNUC_UNUSED gpointer     data)
{
  gboolean luc_required = FALSE;

  luc_required = (nsm_nsmc_if.luc_required() == 0x01) ? TRUE : FALSE;

  node_state_lifecycle_control_complete_check_luc_required(obj,
                                                           inv,
                                                           luc_required);

  return TRUE;
}


/**
 * nsm_nsmc_get_machine_path:
 * @return String containing the path to the NSMC. Has to be freed with
 * g_free().
 *
 * The function retrieves the path to the NSMC. The path is obtained from the
 * configuration file "node-state-manager.conf". If there is an error loading
 * the path, the path "$(lib_dir)/libNodeStateMachine.so" is used.
 */
static gchar*
nsm_nsmc_get_machine_path(void)
{
  GKeyFile *file   = NULL;
  GError   *error  = NULL;
  gchar    *path   = NULL;

  /* Open the key file and read path to NSMC */
  file = g_key_file_new();
  (void) g_key_file_load_from_file(file, NSM_CFG_FILE, G_KEY_FILE_NONE, &error);

  if(error == NULL)
  {
    /* Load value from key */
    path = g_key_file_get_string(file, "machine", "nsmc_path", &error);

    if(error != NULL)
    {
      path = g_strdup(NSM_DEFAULT_MACHINE);
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NSM: Load state machine warning.");
              DLT_STRING("Error: Loading key failed.");
              DLT_STRING("File:");   DLT_STRING(NSM_CFG_FILE);
              DLT_STRING("Group:");  DLT_STRING("machine");
              DLT_STRING("Key:");    DLT_STRING("nsmc_path");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }
  }
  else
  {
    path = g_strdup(NSM_DEFAULT_MACHINE);
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Load state machine warning.");
            DLT_STRING("Error: Loading key file failed.");
            DLT_STRING("File:");    DLT_STRING(NSM_CFG_FILE);
            DLT_STRING("Reason:");  DLT_STRING(error->message));
    g_error_free(error);
  }

  g_key_file_free(file);

  return path;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/


/**
 * nsm_nsmc_load_machine:
 *
 * @return %TRUE:  The NSMC and all interfaces were successfully loaded.
 *         %FALSE: There was an error loading the NSMC.
 *
 * The function loads the NodeStateMachine (NSMC) shared library object and its
 * interfaces.
 */
gboolean
nsm_nsmc_load_machine(void)
{
  gchar *path = NULL;

  /* Get the path to the NSMC to load */
  path = nsm_nsmc_get_machine_path();

  /* Load the NSMC and its interfaces using the determined path */
  if(g_module_supported() == TRUE)
  {
    /* Load the module */
    nsm_nsmc_machine = g_module_open(path, G_MODULE_BIND_LAZY);

    if(nsm_nsmc_machine != NULL)
    {
      /* Load NsmcInit interface */
      if(   (g_module_symbol(nsm_nsmc_machine,
                             "NsmcInit",
                             (gpointer*) &nsm_nsmc_if.init) == FALSE)
         || (nsm_nsmc_if.init == NULL                               ))
      {
        g_module_close(nsm_nsmc_machine);
        nsm_nsmc_machine = NULL;
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NSM: Failed to load state machine.");
                DLT_STRING("Error: Could not load NsmcInit interface."));
      }

      /* Load NsmcLucRequired interface */
      if(nsm_nsmc_machine != NULL)
      {
        if(   (g_module_symbol(nsm_nsmc_machine,
                               "NsmcLucRequired",
                               (gpointer*) &nsm_nsmc_if.luc_required) == FALSE)
           || (nsm_nsmc_if.luc_required == NULL                               ))
        {
          g_module_close(nsm_nsmc_machine);
          nsm_nsmc_machine = NULL;
          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NSM: Failed to load state machine.");
                  DLT_STRING("Error: Could not load NsmcLucRequired interface."));
        }
      }

      /* Load NsmcSetData interface */
      if(nsm_nsmc_machine != NULL)
      {
        if(   (g_module_symbol(nsm_nsmc_machine,
                               "NsmcSetData",
                               (gpointer*) &nsm_nsmc_if.set_data) == FALSE)
           || (nsm_nsmc_if.set_data == NULL                               ))
        {
          g_module_close(nsm_nsmc_machine);
          nsm_nsmc_machine = NULL;
          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NSM: Failed to load state machine.");
                  DLT_STRING("Error: Could not load NsmcSetData interface."));
        }
      }

      /* Load NsmcRequestNodeRestart interface */
      if(nsm_nsmc_machine != NULL)
      {
        if(   (g_module_symbol(nsm_nsmc_machine,
                               "NsmcRequestNodeRestart",
                               (gpointer*) &nsm_nsmc_if.request_node_restart) == FALSE)
           || (nsm_nsmc_if.request_node_restart == NULL                               ))
        {
          g_module_close(nsm_nsmc_machine);
          nsm_nsmc_machine = NULL;
          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NSM: Failed to load state machine.");
                  DLT_STRING("Error: Could not load NsmcRequestNodeRestart interface."));
        }
      }

      /* Load NsmcGetInterfaceVersion interface */
      if(nsm_nsmc_machine != NULL)
      {
        if(   (g_module_symbol(nsm_nsmc_machine,
                               "NsmcGetInterfaceVersion",
                               (gpointer*) &nsm_nsmc_if.get_interface_version) == FALSE)
           || (nsm_nsmc_if.get_interface_version == NULL                               ))
        {
          g_module_close(nsm_nsmc_machine);
          nsm_nsmc_machine = NULL;
          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NSM: Failed to load state machine.");
                  DLT_STRING("Error: Could not load NsmcGetInterfaceVersion interface."));
        }
      }
    }
    else
    {
      nsm_nsmc_machine = NULL;
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to load state machine.");
              DLT_STRING("Error: Module open failed.");
              DLT_STRING("Reason:"); DLT_STRING(g_module_error()));
    }
  }
  else
  {
    nsm_nsmc_machine = NULL;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to load state machine.");
            DLT_STRING("Error: System does not support shared objects."));
  }

  /* Free the dynamically created path string */
  g_free(path);

  return (nsm_nsmc_machine != NULL) ? TRUE : FALSE;
}


/**
 * nsm_nsmc_connect_signals:
 *
 * @control:  LifecycleControl skeleton object.
 * @consumer: NodeStateConsumer skeleton object.
 *
 * The function connects NSMC relevant callbacks to the D-Bus skeleton objects.
 */
void
nsm_nsmc_connect_signals(NodeStateLifecycleControl *control,
                         NodeStateConsumer         *consumer)
{
  (void) g_signal_connect(control,
                          "handle-request-node-restart",
                          G_CALLBACK(nsm_nsmc_on_request_node_restart),
                          NULL);
  (void) g_signal_connect(control,
                          "handle-check-luc-required",
                          G_CALLBACK(nsm_nsmc_on_check_luc_required),
                          NULL);

  /* Remeber the consumer object to set property values*/
  nsm_nsmc_consumer_obj = g_object_ref(consumer);
}


/**
 * nsm_nsmc_init_machine:
 * @return: %TRUE if NSMC initialization succeeded. Otherwise %FALSE.
 *
 * The function calls the init function of the NSMC.
 */
gboolean
nsm_nsmc_init_machine(void)
{
  unsigned char retval = 0;

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Calling NSMC init."));

  retval = nsm_nsmc_if.init();

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: NSMC init returned:");
          DLT_UINT(retval));

  return (retval == 0x01);
}


NsmErrorStatus_e
nsm_nsmc_set_data(NsmDataType_e data_type,
                  gpointer      data,
                  guint         data_len)
{
  return nsm_nsmc_if.set_data(data_type,
                              (unsigned char*) data,
                              (unsigned int)   data_len);
}


/* The function is called by the NSMC to set a "property" of the NSM */
NsmErrorStatus_e
NsmSetData(NsmDataType_e enData, unsigned char *pData, unsigned int u32DataLen)
{
  /* Function local variables                                      */
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet; /* Return value */

  /* Check which data the NSMC wants to set */
  switch(enData)
  {
    /* NSMC wants to set the NodeState */
    case NsmDataType_NodeState:
      retval =   (u32DataLen == sizeof(NsmNodeState_e))
               ? nsm_states_set_node_state((NsmNodeState_e) *pData, TRUE, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to set the AppMode */
    case NsmDataType_AppMode:
      retval =   (u32DataLen == sizeof(NsmApplicationMode_e))
               ? nsm_states_set_application_mode((NsmApplicationMode_e) *pData, TRUE, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to set the BootMode */
    case NsmDataType_BootMode:
      retval =   (u32DataLen == sizeof(gint))
               ? nsm_states_change_boot_mode((NsmBootMode_e) *pData, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to set the ShutdownReason */
    case NsmDataType_ShutdownReason:
      retval =   (u32DataLen == sizeof(NsmShutdownReason_e))
               ? nsm_states_set_shutdown_reason((NsmShutdownReason_e) *pData, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to set a SessionState */
    case NsmDataType_SessionState:
      retval =   (u32DataLen == sizeof(NsmSession_s))
               ? nsm_session_set_state((NsmSession_s*) pData, TRUE, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to register a session */
    case NsmDataType_RegisterSession:
      retval =   (u32DataLen == sizeof(NsmSession_s))
               ? nsm_session_register((NsmSession_s*) pData, TRUE, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* NSMC wants to unregister a session */
    case NsmDataType_UnRegisterSession:
      retval =   (u32DataLen == sizeof(NsmSession_s))
               ? nsm_session_unregister((NsmSession_s*) pData, TRUE, FALSE)
               : NsmErrorStatus_Parameter;
    break;

    /* Error: The type of the data NSMC is trying to set is unknown or the data is read only! */
    case NsmDataType_RestartReason:
    case NsmDataType_RunningReason:
    default:
      retval = NsmErrorStatus_Parameter;
    break;
  }

  return retval;
}


/* The function is called by the NSMC to get a "property" of the NSM. */
int
NsmGetData(NsmDataType_e enData, unsigned char *pData, unsigned int u32DataLen)
{
  /* Function local variables                                             */
  int retval = -1; /* Return value. Positive: Amount of written bytes.
                                    Negative: An error occurred.       */

  /* Check which data the NSMC wants to get */
  switch(enData)
  {
    /* NSMC wants to get the NodeState */
    case NsmDataType_NodeState:
      if(u32DataLen == sizeof(NsmNodeState_e))
      {
        if(nsm_states_get_node_state((NsmNodeState_e*) pData) == NsmErrorStatus_Ok)
        {
          retval = sizeof(NsmNodeState_e);
        }
      }
    break;

    /* NSMC wants to get the ApplicationMode */
    case NsmDataType_AppMode:
      if(u32DataLen == sizeof(NsmApplicationMode_e))
      {
        if(nsm_states_get_application_mode((NsmApplicationMode_e*) pData) == NsmErrorStatus_Ok)
        {
          retval = sizeof(NsmApplicationMode_e);
        }
      }
    break;

    /* NSMC wants to get the BootMode */
    case NsmDataType_BootMode:
      if(u32DataLen == sizeof(gint))
      {
        *((gint*) pData) = node_state_consumer_get_boot_mode(nsm_nsmc_consumer_obj);
        retval = sizeof(gint);
      }
    break;

    /* NSMC wants to get the RunningReason */
    case NsmDataType_RunningReason:
      if(u32DataLen == sizeof(NsmRunningReason_e))
      {
        *((NsmRunningReason_e*) pData) = (NsmRunningReason_e) node_state_consumer_get_wake_up_reason(nsm_nsmc_consumer_obj);
        retval = sizeof(NsmRunningReason_e);
      }
    break;

    /* NSMC wants to get the ShutdownReason */
    case NsmDataType_ShutdownReason:
      if(u32DataLen == sizeof(NsmShutdownReason_e))
      {
         *((NsmShutdownReason_e*) pData) = (NsmShutdownReason_e) node_state_consumer_get_shutdown_reason(nsm_nsmc_consumer_obj);
         DLT_LOG(nsm_nsma_dlt_ctx, DLT_LOG_INFO,
                DLT_STRING("NSMA: NSMA_boGetShutdownReason : Shutdown Reason = ");
                DLT_INT(*pData));

         retval = sizeof(NsmShutdownReason_e);
      }
    break;

    /* NSMC wants to get the RestartReason */
    case NsmDataType_RestartReason:
      if(u32DataLen == sizeof(NsmRestartReason_e))
      {
        *((NsmRestartReason_e*) pData)  = (NsmRestartReason_e) node_state_consumer_get_restart_reason(nsm_nsmc_consumer_obj);
        retval = sizeof(NsmRestartReason_e);
      }
    break;

    /* NSMC wants to get the SessionState */
    case NsmDataType_SessionState:
      if(u32DataLen == sizeof(NsmSession_s))
      {
        if(nsm_session_get_state((NsmSession_s*) pData) == NsmErrorStatus_Ok)
        {
          retval = sizeof(NsmSession_s);
        }
      }
    break;

    /* Error: The type of the data NSMC is trying to set is unknown. */
    default:
      retval = -1;
    break;
  }

  return retval;
}


/**
 * nsm_nsmc_unload_machine:
 * @return %TRUE:  The NSMC was successfully unloaded
 *         %FALSE: There was an error unloading the NSMC.
 *
 * The function unloads the NodeStateMachine (NSMC) shared library object and
 * its interfaces.
 */
gboolean
nsm_nsmc_unload_machine(void)
{
  gboolean retval = FALSE;

  if(nsm_nsmc_machine != NULL)
  {
    retval = TRUE;
    g_module_close(nsm_nsmc_machine);
    nsm_nsmc_machine = NULL;
  }
  else
  {
    retval = FALSE;
  }

  return retval;
}

/* TODO: Deinit: g_object_unref consumer */
