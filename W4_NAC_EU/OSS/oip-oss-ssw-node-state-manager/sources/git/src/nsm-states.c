/*******************************************************************************
*
* Copyright (c) 2016 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the state handling
*
* The NodeStateManager (NSM) maintains the information for different system
* states (e. g. NodeState, ApplicationMode). The state handling is implemented
* here.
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
#include "nsm-states.h"                     /* Own header               */
#include "NodeStateTypes.h"                 /* NSM types                */
#include "nsm-nsmc.h"                       /* State changes to NSMC    */
#include "nsm-lc-group.h"                   /* Initiate shutdown        */
#include "nsm-data.h"                       /* Store states             */

/* System header files                                                  */
#include <glib.h>                           /* GLib lists               */
#include <gio/gio.h>                        /* GDBus                    */
#include <dlt.h>                            /* DLT traces               */
#include <persistence_client_library.h>     /* Init/DeInit PCL          */
#include <persistence_client_library_key.h> /* Access persistent data   */

/* Generated header files                                               */
#include "NodeStateLifecycleControl.h"      /* LifecycleControl  object */
#include "NodeStateConsumer.h"              /* NodeStateConsumer object */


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

static gboolean nsm_states_on_set_boot_mode(       NodeStateLifecycleControl *obj,
                                                   GDBusMethodInvocation     *inv,
                                                   const gint                 boot_mode,
                                                   gpointer                   data);
static gboolean nsm_states_on_set_node_state      (NodeStateLifecycleControl *obj,
                                                   GDBusMethodInvocation     *inv,
                                                   const gint                 node_state,
                                                   gpointer                   data);
static gboolean nsm_states_on_get_node_state      (NodeStateConsumer         *obj,
                                                   GDBusMethodInvocation     *inv,
                                                   gpointer                   data);
static gboolean nsm_states_on_set_application_mode(NodeStateLifecycleControl *obj,
                                                   GDBusMethodInvocation     *inv,
                                                   const gint                 app_mode,
                                                   gpointer                   data);
static gboolean nsm_states_on_get_application_mode(NodeStateConsumer         *obj,
                                                   GDBusMethodInvocation     *inv,
                                                   gpointer                   data);
static NsmErrorStatus_e nsm_states_get_boot_mode_from_pers  (NsmBootMode_e             *boot_mode);
static NsmErrorStatus_e nsm_states_set_boot_mode_to_pers  (NsmBootMode_e              boot_mode);

/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Defines to access persistence keys */
#define NSM_PERS_NEXT_APPLICATION_MODE_DB     0x00
#define NSM_PERS_NEXT_APPLICATION_MODE_KEY    "ERG_OIP_NSM_NODE_APPMODE"

#define NSM_PERS_CURRENT_APPLICATION_MODE_DB  0x00
#define NSM_PERS_CURRENT_APPLICATION_MODE_KEY "ERG_PKV_NSM_CURRENT_APPMODE"

#define NSM_PERS_BOOT_MODE_DB     0x00
#define NSM_PERS_BOOT_MODE_KEY    "ERG_OIP_NSM_NODE_BOOTMODE"


static NodeStateConsumer     *nsm_states_consumer             = NULL;
static GMutex                *nsm_states_node_state_mutex     = NULL;
static GMutex                *nsm_boot_mode_node_state_mutex  = NULL;
static GMutex                *nsm_app_mode_mutex              = NULL;
static NsmNodeState_e         nsm_states_node_state           = NsmNodeState_NotSet;
static NsmApplicationMode_e   nsm_states_app_mode             = NsmApplicationMode_NotSet;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nsm_states_on_set_boot_mode:
 *
 * @param obj:       Pointer to a LifecycleControl object.
 * @param inv:       Pointer to method invocation object.
 * @param boot_mode: New boot mode.
 * @param data:      Optionally user data (not used).
 * @return:          Always %TRUE.
 *
 * The function is called from the g_main_loop, when the "boot mode" should be
 * set.
 */
static gboolean
nsm_states_on_set_boot_mode(NodeStateLifecycleControl *obj,
                            GDBusMethodInvocation     *inv,
                            const gint                 boot_mode,
                            G_GNUC_UNUSED gpointer     data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  retval = nsm_states_change_boot_mode((NsmBootMode_e)boot_mode, TRUE);

  node_state_lifecycle_control_complete_set_boot_mode(obj,
                                                      inv,
                                                      (gint) retval);
  return TRUE;
}


/**
 * nsm_states_on_set_node_state:
 *
 * @param obj: Pointer to a LifecycleControl object.
 * @param inv: Pointer to method invocation object.
 * @param node_state: New node state.
 * @param data: Optionally user data (not used)
 * @return: Always %TRUE.
 *
 * The function is called from the g_main_loop, when the "node state" should be
 * set.
 */
static gboolean
nsm_states_on_set_node_state(NodeStateLifecycleControl *obj,
                             GDBusMethodInvocation     *inv,
                             const gint                 node_state,
                             G_GNUC_UNUSED gpointer     data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  retval = nsm_states_set_node_state((NsmNodeState_e) node_state, TRUE, TRUE);

  node_state_lifecycle_control_complete_set_node_state(obj, inv, (gint) retval);

  return TRUE;
}


/**
 * nsm_states_on_get_node_state:
 *
 * @param obj: Pointer to a NodeStateConsumer object
 * @param inv: Pointer to a method invocation object
 * @param data: Pointer to optional user data (not used)
 * @return: Always %TRUE.
 *
 * The function is called from the g_main_loop when the NodeState needs to be
 * retrieved.
 */
static gboolean
nsm_states_on_get_node_state(NodeStateConsumer      *obj,
                             GDBusMethodInvocation  *inv,
                             G_GNUC_UNUSED gpointer  data)
{
  NsmErrorStatus_e retval     = NsmErrorStatus_NotSet;
  NsmNodeState_e   node_state = NsmNodeState_NotSet;

  retval = nsm_states_get_node_state(&node_state);

  node_state_consumer_complete_get_node_state(obj,
                                              inv,
                                              (gint) node_state,
                                              (gint) retval);

  return TRUE;
}


/**
 * nsm_states_on_set_application_mode:
 *
 * @param obj: Pointer to a LifecycleControl object
 * @param inv: Pointer to method invocation object
 * @param app_mode: New application mode
 * @param data: Optionally user data (not used)
 * @return: Always %TRUE.
 *
 * The function is called from the g_main_loop, when the "application mode"
 * should be set.
 */
static gboolean
nsm_states_on_set_application_mode(NodeStateLifecycleControl *obj,
                                   GDBusMethodInvocation     *inv,
                                   const gint                 app_mode,
                                   G_GNUC_UNUSED gpointer     data)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  retval = nsm_states_set_application_mode((NsmApplicationMode_e) app_mode,
                                           TRUE,
                                           TRUE);

  node_state_lifecycle_control_complete_set_application_mode(obj,
                                                             inv,
                                                             (gint) retval);

  return TRUE;
}


/**
 * nsm_states_on_get_application_mode:
 *
 * @param obj: Pointer to a NodeStateConsumer object.
 * @param inv: Pointer to a method invocation object.
 * @param data: Pointer to optional user data (not used).
 * @return: Always %TRUE.
 *
 * The function is called from the g_main_loop when the application mode needs
 * to be retrieved.
 */
static gboolean
nsm_states_on_get_application_mode(NodeStateConsumer      *obj,
                                   GDBusMethodInvocation  *inv,
                                   G_GNUC_UNUSED gpointer  data)
{
  NsmErrorStatus_e     retval   = NsmErrorStatus_NotSet;
  NsmApplicationMode_e app_mode = NsmApplicationMode_NotSet;

  retval = nsm_states_get_application_mode(&app_mode);

  node_state_consumer_complete_get_application_mode(obj,
                                                    inv,
                                                    (gint) app_mode,
                                                    (gint) retval);

  return TRUE;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * nsm_states_init:
 *
 * The function initializes the subsystem to handle states like NodeState,
 * ApplicationMode, BootMode, etc...
 */
void nsm_states_init(void)
{
  nsm_states_consumer            = NULL;
  nsm_states_node_state          = NsmNodeState_NotSet;
  nsm_states_app_mode            = NsmApplicationMode_NotSet;
  nsm_states_node_state_mutex    = g_mutex_new();
  nsm_boot_mode_node_state_mutex = g_mutex_new();
  nsm_app_mode_mutex             = g_mutex_new();
}


/**
 * nsm_states_connect_signals:
 *
 * @control: LifecycleControl D-Bus skeleton to attach callbacks.
 * @consumer: NodeStateConsumer D-Bus skeleton to attach callbacks.
 *
 * The function attachs the state relevant callbacks to the D-Bus skeleton
 * objects.
 */
void
nsm_states_connect_signals(NodeStateLifecycleControl *control,
                           NodeStateConsumer         *consumer)
{
  nsm_states_consumer = g_object_ref(consumer);

  (void) g_signal_connect(control,
                          "handle-set-boot-mode",
                          G_CALLBACK(nsm_states_on_set_boot_mode),
                          NULL);
  (void) g_signal_connect(control,
                          "handle-set-node-state",
                          G_CALLBACK(nsm_states_on_set_node_state),
                          NULL);
  (void) g_signal_connect(control,
                          "handle-set-application-mode",
                          G_CALLBACK(nsm_states_on_set_application_mode),
                          NULL);
  (void) g_signal_connect(consumer,
                          "handle-get-node-state",
                          G_CALLBACK(nsm_states_on_get_node_state),
                          NULL);
  (void) g_signal_connect(consumer,
                          "handle-get-application-mode",
                          G_CALLBACK(nsm_states_on_get_application_mode),
                          NULL);
}


/**
 * nsm_states_set_shutdown_reason:
 *
 * @param shutdown_reason: New ShutdownReason that should be stored.
 * @param inform_machine: Determines if StateMachine needs to be called on a
 * successful change. Most of the time this should be false, because the
 * machine sets the value and can check the return value for errors.
 * @return see NsmErrorStatus_e
 *
 * The function is called from the StateMachine. There is no D-Bus interface to
 * set the ShutdownReason, because it is a property.
 */
NsmErrorStatus_e
nsm_states_set_shutdown_reason(NsmShutdownReason_e shutdown_reason,
                               gboolean            inform_machine)
{
  NsmErrorStatus_e    retval         = NsmErrorStatus_NotSet;
  NsmShutdownReason_e current_reason = NsmShutdownReason_NotSet;

  /* Check if the passed parameter is valid */
  if(    (shutdown_reason > NsmShutdownReason_NotSet)
      && (shutdown_reason < NsmShutdownReason_Last))
  {
    /* The passed parameter is valid. Return OK */
    retval = NsmErrorStatus_Ok;
    current_reason = (NsmShutdownReason_e)
                         node_state_consumer_get_shutdown_reason(nsm_states_consumer);

    /* Only store the new value and emit a signal, if the new value is different */
    if(shutdown_reason != current_reason)
    {
      /* Store new value and emit signal with new application mode */
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Changed ShutdownReason.");
              DLT_STRING(" Old ShutdownReason: "); DLT_INT((gint) current_reason);
              DLT_STRING(" New ShutdownReason: "); DLT_INT((gint) shutdown_reason));

      node_state_consumer_set_shutdown_reason(nsm_states_consumer,
                                              (gint) shutdown_reason);

      if(inform_machine == TRUE)
      {
        nsm_nsmc_set_data(NsmDataType_ShutdownReason,
                          (unsigned char*) &shutdown_reason,
                          sizeof(NsmShutdownReason_e));
      }
    }
  }
  else
  {
    /* Error: The passed application mode is invalid. Return an error. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to change ShutdownReason. Invalid parameter.");
            DLT_STRING(" Old ShutdownReason: ");     DLT_INT((gint) current_reason);
            DLT_STRING(" Desired ShutdownReason: "); DLT_INT((gint) shutdown_reason));
  }

  return retval;
}


/**
 * nsm_states_set_node_state:
 *
 * @param node_state: New NodeState that should be stored.
 * @param inform_bus: Defines whether a D-Bus signal should be send when the
 * NodeState could be changed.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about the new NodeState.
 *
 * The function is called from IPC and StateMachine to set the NodeState.
 *
 * @return see %NsmErrorStatus_e
 */
NsmErrorStatus_e
nsm_states_set_node_state(NsmNodeState_e node_state,
                          gboolean       inform_bus,
                          gboolean       inform_machine)
{
  NsmErrorStatus_e retval         = NsmErrorStatus_NotSet;
  gboolean         set_allowed    = TRUE;
  gboolean         switch_to_fast = FALSE;

  /* Check if the passed parameter is valid */
  if((node_state > NsmNodeState_NotSet) && (node_state < NsmNodeState_Last))
  {
    /* Assert that the Node not already is shut down. Otherwise it will switch of immediately */
    retval = NsmErrorStatus_Ok;

    g_mutex_lock(nsm_states_node_state_mutex);
    /* Do not allow the change of node state from a dbus call during shutdown states */
    if (inform_machine == TRUE)
    {
      switch(nsm_states_node_state)
      {
        case NsmNodeState_ShuttingDown :
        case NsmNodeState_ShutdownDelay:
        case NsmNodeState_FastShutdown :
        case NsmNodeState_Shutdown     :
          set_allowed = FALSE;
        break;
        default:
          set_allowed = TRUE;
        break;
      }
    }
    else
    {
      set_allowed = TRUE;
    }
    /* If fast shutdown is requested, NSM should cancel the current normal
     * shutdown request and call fast shutdown client.
     */
    if (   (node_state == NsmNodeState_FastShutdown)
        && (nsm_states_node_state == NsmNodeState_ShuttingDown))
    {
      switch_to_fast = TRUE;
    }

    /* Only store the new value and emit a signal, if the new value is different */
    if((nsm_states_node_state != node_state) && (set_allowed == TRUE))
    {
      /* Store the last NodeState, before switching to the new one */
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Changed NodeState.");
              DLT_STRING(" Old NodeState: ");
              DLT_INT((gint) nsm_states_node_state);
              DLT_STRING(" New NodeState: ");
              DLT_INT((gint) node_state));

      /* if we canceled the (fast)shutdown , signal the peristency*/
      if(    (   (nsm_states_node_state == NsmNodeState_ShuttingDown)
              || (nsm_states_node_state == NsmNodeState_ShutdownDelay)
              || (nsm_states_node_state == NsmNodeState_Shutdown)
              || (nsm_states_node_state == NsmNodeState_FastShutdown))
         && (node_state != NsmNodeState_ShuttingDown)
         && (node_state != NsmNodeState_ShutdownDelay)
         && (node_state != NsmNodeState_Shutdown)
         && (node_state != NsmNodeState_FastShutdown)
        )
      {
        pclLifecycleSet(PCL_SHUTDOWN_CANCEL);
        /*No need to check transitions validity, the check is done inside nsm_lc_group_set_mode()*/
        nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_RUNUP);
      }

      /*No need to check transitions validity, the check is done inside nsm_lc_group_set_mode()*/
      switch(node_state)
      {
        case NsmNodeState_ShuttingDown:
          nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);
        break;

        case NsmNodeState_FastShutdown:
          nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_FAST);
        break;

        default:
        break;
      }

      /* Store passed NodeState and emit signal that the NodeState changed */
      nsm_states_node_state = node_state;

      g_mutex_unlock(nsm_states_node_state_mutex);

      /* If required, inform the D-Bus about the change (send signal) */
      if(inform_bus == TRUE)
      {
        node_state_consumer_emit_node_state(nsm_states_consumer,
                                            (gint) node_state);
      }

      /* If required, inform the StateMachine about the change */
      if(inform_machine == TRUE)
      {
        nsm_nsmc_set_data(NsmDataType_NodeState,
                          (unsigned char*) &node_state,
                          sizeof(NsmDataType_NodeState));
      }
    }
    else
    {
      /* NodeState stays the same. Just leave the lock. */
      g_mutex_unlock(nsm_states_node_state_mutex);
    }
  }
  else
  {
    /* Error: The passed boot mode is invalid. Return an error. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to change NodeState. Invalid parameter.");
            DLT_STRING(" Old NodeState: "); DLT_INT(nsm_states_node_state);
            DLT_STRING(" Desired NodeState: "); DLT_INT((gint) node_state));
  }

  return retval;
}


/**
 * nsm_states_get_node_state:
 * @param node_state: Pointer where to store current NodeState.
 * @return see %NsmErrorStatus_e
 *
 * The function is called from IPC and StateMachine to get the NodeState.
 */
NsmErrorStatus_e
nsm_states_get_node_state(NsmNodeState_e *node_state)
{
  NsmErrorStatus_e retval = NsmErrorStatus_NotSet;

  if(node_state != NULL)
  {
    retval = NsmErrorStatus_Ok;

    g_mutex_lock(nsm_states_node_state_mutex);
    *node_state = nsm_states_node_state;
    g_mutex_unlock(nsm_states_node_state_mutex);
  }
  else
  {
    retval = NsmErrorStatus_Parameter;
  }

  return retval;
}
/**
 * nsm_states_set_boot_mode:
 * @param boot_mode: Current BootMode to store in persistency.
 * @return see %NsmErrorStatus_e
 *
 * The function is used to save the BootMode to the persistency.
 */
static NsmErrorStatus_e nsm_states_set_boot_mode_to_pers  (NsmBootMode_e              boot_mode)
{
  int              pcl_return        = 0;
  NsmErrorStatus_e retval = NsmErrorStatus_Ok;

  DLT_LOG(nsm_main_dlt_ctx,
      DLT_LOG_INFO,
      DLT_STRING("NSM: Writing new BootMode to persistence."));

  /* initialize persistency */
  nsm_data_init();

  /* Write the new application mode to persistence */
  pcl_return = pclKeyWriteData(NSM_PERS_BOOT_MODE_DB,
                               NSM_PERS_BOOT_MODE_KEY,
                               0,
                               0,
                               (unsigned char*) &boot_mode,
                               sizeof(boot_mode));

  if(pcl_return != sizeof(NsmBootMode_e))
  {
    /* Failed to store the passed application mode. Return an error. */
    retval = NsmErrorStatus_Internal;
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_ERROR,
        DLT_STRING("NSM: Failed to persist BootMode.");
        DLT_STRING("Error: Unexpected PCL return.");
        DLT_STRING("Return:"); DLT_INT(pcl_return));
  }

  return retval;
}

/**
 * nsm_states_change_boot_mode:
 *
 * @param boot_mode: New BootMode that should be stored.
 * @param inform_bus: Defines whether a D-Bus signal should be send when the
 * BootMode could be changed.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about the new BootMode.
 * @return see %NsmErrorStatus_e
 *
 * The function is called from IPC and StateMachine to set the BootMode.
 */
NsmErrorStatus_e
nsm_states_change_boot_mode(const NsmBootMode_e boot_mode,
                            gboolean            inform_machine)
{
  NsmBootMode_e             current_boot_mode = 0;
  NsmErrorStatus_e retval            = NsmErrorStatus_Ok;

  /* Check if the passed parameter is valid */
  if(    (boot_mode > NsmBootMode_NotSet)
      && (boot_mode < NsmBootMode_Last ))
  {
    g_mutex_lock(nsm_boot_mode_node_state_mutex);

    /*First, try to get the boot mode from persistency*/
    retval = nsm_states_get_boot_mode_from_pers(&current_boot_mode);

    /*If the boot mode could not be get from persistency, get it from the dbus property*/
    if(retval != NsmErrorStatus_Ok)
    {
      current_boot_mode = node_state_consumer_get_boot_mode(nsm_states_consumer);
      /*do not propagate persistency error, it is ok to have only the property value*/
      retval = NsmErrorStatus_Ok;
    }

    /*update on change only*/
    if(current_boot_mode != boot_mode)
    {
      /*store the boot mode in persistency*/
      retval = nsm_states_set_boot_mode_to_pers(boot_mode);

      if(retval == NsmErrorStatus_Ok)
      {
        /*if boot mode was successfully stored in persistency, update the dbus property*/
        node_state_consumer_set_boot_mode(nsm_states_consumer, boot_mode);

        DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NSM: Changed BootMode.");
            DLT_STRING(" Old BootMode: "), DLT_INT(current_boot_mode);
            DLT_STRING(" New BootMode: "), DLT_INT(boot_mode));

        /* Inform NSMC if desired. D-Bus will update, because this is a property */
        if(inform_machine == TRUE)
        {
          nsm_nsmc_set_data(NsmDataType_BootMode,
              (unsigned char*) &boot_mode,
               sizeof(gint));
        }
      }
    }
    g_mutex_unlock(nsm_boot_mode_node_state_mutex);
  }
  else
  {
    /* Error: The passed boot mode is invalid. Return an error. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
        DLT_LOG_ERROR,
        DLT_STRING("NSM: Failed to change BootMode.");
        DLT_STRING("Error:"); DLT_STRING("Invalid parameter.");
        DLT_STRING("BootMode:"); DLT_INT((int) boot_mode));
  }
  return retval;
}


/**
 * nsm_states_get_boot_mode:
 * @param boot_mode: Pointer where to store current BootMode.
 * @return see %NsmErrorStatus_e
 *
 * The function is used to get the BootMode from the persistency.
 */
NsmErrorStatus_e
nsm_states_get_boot_mode_from_pers(NsmBootMode_e *boot_mode)
{
  NsmErrorStatus_e retval     = NsmErrorStatus_NotSet;
  int              pcl_return = 0;

  if(boot_mode != NULL)
  {
    DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Reading BootMode from persistence."));

    /* initialize persistency */
    nsm_data_init();

    /* There was no read attempt before. Read from persistence */
    pcl_return = pclKeyReadData(NSM_PERS_BOOT_MODE_DB,
                                NSM_PERS_BOOT_MODE_KEY,
                                0,
                                0,
                                (unsigned char*) boot_mode,
                                sizeof(*boot_mode));

    if(pcl_return == sizeof(*boot_mode))
    {
      /* BootMode read. Store it. */
      retval = NsmErrorStatus_Ok;

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Read BootMode.");
              DLT_STRING("BootMode:"); DLT_INT(*boot_mode));
    }
    else
    {
      /* PCL read failed. */
      retval = NsmErrorStatus_Internal;
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to read BootMode.");
              DLT_STRING("Error: Unexpected PCL return.");
              DLT_STRING("Return:"); DLT_INT(pcl_return));
    }
  }
  else
  {
    /* Error: Pointer to store boot mode is NULL */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to read BootMode.");
            DLT_STRING("Error: Pointer to store boot mode is NULL."));
  }

  return retval;
}


/**
 * nsm_states_get_application_mode:
 * @param app_mode: Pointer where to store current ApplicationMode.
 * @return see %NsmErrorStatus_e
 *
 * The function is called from IPC and StateMachine to get the ApplicationMode.
 */
NsmErrorStatus_e
nsm_states_get_application_mode(NsmApplicationMode_e *app_mode)
{
  NsmErrorStatus_e retval     = NsmErrorStatus_NotSet;
  int              pcl_return = 0;

  if(app_mode != NULL)
  {
    DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Reading ApplicationMode from persistence."));

    g_mutex_lock(nsm_app_mode_mutex);

    /* initialize persistency */
    nsm_data_init();

    /* There was no read attempt before. Read from persistence */
    pcl_return = pclKeyReadData(NSM_PERS_CURRENT_APPLICATION_MODE_DB,
                                NSM_PERS_CURRENT_APPLICATION_MODE_KEY,
                                0,
                                0,
                                (unsigned char*) app_mode,
                                sizeof(*app_mode));

    if(pcl_return == sizeof(*app_mode))
    {
      /* ApplicationMode read. Store it. */
      retval = NsmErrorStatus_Ok;

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM: Read ApplicationMode.");
              DLT_STRING("ApplicationMode:"); DLT_INT(*app_mode));
    }
    else
    {
      /* PCL read failed. */
      retval = NsmErrorStatus_Internal;
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to read ApplicationMode.");
              DLT_STRING("Error: Unexpected PCL return.");
              DLT_STRING("Return:"); DLT_INT(pcl_return));
    }

    g_mutex_unlock(nsm_app_mode_mutex);
  }
  else
  {
    /* Error: Pointer to store application mode is NULL */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to read ApplicationMode.");
            DLT_STRING("Error: Pointer to store application mode is NULL."));
  }

  return retval;
}


/**
 * nsm_states_set_application_mode:
 *
 * @param app_mode: New application mode that should be stored.
 * @param inform_bus: Defines whether a D-Bus signal should be send when the
 * ApplicationMode could be changed.
 * @param inform_machine: Defines whether the StateMachine should be informed
 * about the new ApplicationMode.
 * @return see %NsmErrorStatus_e
 *
 * The function is called from IPC and StateMachine to set the ApplicationMode.
 */
NsmErrorStatus_e
nsm_states_set_application_mode(NsmApplicationMode_e app_mode,
                          gboolean                   inform_bus,
                          gboolean                   inform_machine)
{
  NsmErrorStatus_e retval     = NsmErrorStatus_NotSet;
  int              pcl_return = 0;

  /* Check if the passed parameter is valid */
  if(    (app_mode > NsmApplicationMode_NotSet)
      && (app_mode < NsmApplicationMode_Last  ))
  {
    g_mutex_lock(nsm_app_mode_mutex);

    /* Only store new value and emit signal, if new value is different */
    if(nsm_states_app_mode == app_mode)
    {
      /* Passed application mode already active */
      retval = NsmErrorStatus_Ok;
    }
    else
    {
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NSM: Writing new ApplicationMode to persistence."));

        /* initialize persistency */
        nsm_data_init();

        /* Write the new application mode to persistence */
        pcl_return = pclKeyWriteData(NSM_PERS_NEXT_APPLICATION_MODE_DB,
                                     NSM_PERS_NEXT_APPLICATION_MODE_KEY,
                                     0,
                                     0,
                                     (unsigned char*) &app_mode,
                                     sizeof(app_mode));

        if(pcl_return == sizeof(nsm_states_app_mode))
        {
          /* The passed application mode has been persisted. Return OK */
          retval = NsmErrorStatus_Ok;
        }
        else
        {
          /* Failed to store the passed application mode. Return an error. */
          retval = NsmErrorStatus_Internal;
          DLT_LOG(nsm_main_dlt_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NSM: Failed to persist ApplicationMode.");
                  DLT_STRING("Error: Unexpected PCL return.");
                  DLT_STRING("Return:"); DLT_INT(pcl_return));
        }

        /* Store new value and emit signal with new application mode */
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NSM: Changed ApplicationMode.");
                DLT_STRING("Old AppMode:"); DLT_INT((int) nsm_states_app_mode);
                DLT_STRING("New AppMode:"); DLT_INT((int) app_mode));

        nsm_states_app_mode = app_mode;

        if(inform_bus == TRUE)
        {
          node_state_consumer_emit_node_application_mode(nsm_states_consumer,
                                                        (gint) nsm_states_app_mode);
        }

        if(inform_machine == TRUE)
        {
          nsm_nsmc_set_data(NsmDataType_AppMode,
                            (unsigned char*) &nsm_states_app_mode,
                            sizeof(NsmApplicationMode_e));
        }
    }
    g_mutex_unlock(nsm_app_mode_mutex);
  }
  else
  {
    /* Error: The passed application mode is invalid. Return an error. */
    retval = NsmErrorStatus_Parameter;
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to change ApplicationMode.");
            DLT_STRING("Error:"); DLT_STRING("Invalid parameter.");
            DLT_STRING("Old AppMode:"); DLT_INT((int) nsm_states_app_mode);
            DLT_STRING("New AppMode:"); DLT_INT((int) app_mode));
  }

  return retval;
}

/**
 * nsm_set_node_to_shutdown:
 *
 * The function is called by the Lifecycle client subsystem when all clients
 * have been informed about the shutdown and the NodeState should be set to
 * "shutdown".
 */
void
nsm_states_set_node_to_shutdown(void)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: Informed all registered clients about 'shutdown'. Set NodeState to 'shutdown'."));

  pclLifecycleSet(PCL_SHUTDOWN);

  nsm_states_node_state = NsmNodeState_Shutdown;
  nsm_nsmc_set_data(NsmDataType_NodeState,
                    (unsigned char*) &nsm_states_node_state,
                    sizeof(NsmNodeState_e));
  node_state_consumer_emit_node_state(nsm_states_consumer,
                                      (gint) nsm_states_node_state);
}


/**
 * nsm_states_deinit:
 *
 * Frees all sources
 */
void
nsm_states_deinit(void)
{
  if(nsm_states_node_state_mutex != NULL)
  {
    g_mutex_free(nsm_states_node_state_mutex);
    nsm_states_node_state_mutex = NULL;
  }

  if(nsm_boot_mode_node_state_mutex != NULL)
  {
    g_mutex_free(nsm_boot_mode_node_state_mutex);
    nsm_boot_mode_node_state_mutex = NULL;
  }

  if(nsm_states_consumer != NULL)
  {
    g_object_unref(nsm_states_consumer);
    nsm_states_consumer = NULL;
  }

  if(nsm_app_mode_mutex != NULL)
  {
    g_mutex_free(nsm_app_mode_mutex);
    nsm_app_mode_mutex = NULL;
  }
}
