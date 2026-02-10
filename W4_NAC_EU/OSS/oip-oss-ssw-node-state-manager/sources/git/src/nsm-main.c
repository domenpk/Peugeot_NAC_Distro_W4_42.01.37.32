/*******************************************************************************
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the NodeStateManager
*
* The NodeStateManager (NSM) is a central state manager for the system node.
* It manages the "NodeState", the "ApplicationMode" and many other states of
* the complete system. In addition, the NSM offers a session handling and a
* shutdown management. The NSM communicates with the NodeStateMachine (NSMC)
* to request and inform it about state changes.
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

/* Generated header files                                                  */
#include "NodeStateConsumer.h"           /* NodeStateConsumer object       */
#include "NodeStateLifecycleControl.h"   /* LifecycleControl  object       */
#include "NodeStateLifecycleConsumer.h"  /* LifecycleConsumer object       */

/* Own header files                                                        */
#include "NodeStateManager.h"            /* Own Header file                */
#include "NodeStateTypes.h"              /* Typedefinitions to use the NSM */
#include "nsm-lc-client-dbus.h"          /* Shutdown interface             */
#include "nsm-lc-client.h"               /* LC client sub system           */
#include "nsm-lc-group.h"                /* Shutdown groups                */
#include "nsm-lc-client-old-dbus.h"      /* Old dbus clients               */
#include "nsm-lc.h"                      /* Lifecycle handling             */
#include "nsm-states.h"                  /* NodeState, ApplicationMode ... */
#include "nsm-session.h"                 /* Session states                 */
#include "nsm-app-status.h"              /* App handling                   */
#include "nsm-nsmc.h"                    /* NSMC communication             */
#include "nsm-data.h"                    /* Persistence access             */

/* System header files                                                     */
#include <stdlib.h>                      /* free, strtoul etc.             */
#include <string.h>                      /* Memcpy etc.                    */
#include <glib.h>                        /* GLib lists                     */
#include <gio/gio.h>                     /* GDBus                          */
#include <glib-unix.h>                   /* Catch SIGTERM                  */
#include <dlt.h>                         /* DLT Log'n'Trace                */
#include <systemd/sd-daemon.h>           /* Systemd wdog                   */
#include <signal.h>                      /* Definitions of SIGTERM, SIGUSR1*/


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Linux signal callback */
static gboolean nsm_main_on_sigterm(gpointer data);
static gboolean nsm_main_on_sigint (gpointer data);

/* Internal bus connection callbacks */
static void nsm_main_on_bus_acquired (GDBusConnection       *conn,
                                      const gchar           *name,
                                      gpointer               data);
static void nsm_main_on_name_acquired(GDBusConnection      *conn,
                                      const gchar          *name,
                                      gpointer              data);
static void nsm_main_on_name_lost    (GDBusConnection      *conn,
                                      const gchar          *name,
                                      gpointer              data);

/* D-Bus callbacks */
static gboolean nsm_main_on_get_interface_version(NodeStateConsumer     *obj,
                                                  GDBusMethodInvocation *inv,
                                                  gpointer               data);

/* Internal helper functions  */
static void     nsm_main_init      (void);
static void     nsm_main_deinit    (void);
static gboolean nsm_main_bus_deinit(void);

/* Systemd watchdog functions */
static void     nsm_main_configure_wdog_timer(void);
static gboolean nsm_main_on_timer_wdog(gpointer data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Variables to handle main loop and bus connection */
static GMainLoop           *nsm_main_loop             = NULL;
static GDBusConnection     *nsm_main_dbus_conn        = NULL;
static gint                 nsm_main_return           = EXIT_FAILURE;
static guint                nsm_main_connection_id    = 0;

/* Variables for D-Bus objects */
NodeStateConsumer          *nsm_main_consumer_obj   = NULL;
NodeStateLifecycleControl  *nsm_main_lc_control_obj = NULL;

/* Context for Log'n'Trace. The NSMA context is a relict from the time when
 * the D-Bus access was located in a seperate library.
 */
DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)
DLT_DECLARE_CONTEXT(nsm_nsma_dlt_ctx)


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nsm_main_configure_wdog_timer:
 *
 * The function checks if the NSM is observed by a systemd wdog and installs a
 * timer if necessary.
 */
static void
nsm_main_configure_wdog_timer(void)
{
  const gchar *wdog_sec  = NULL;
  guint        wdog_msec = 0;

  wdog_sec = g_getenv("WATCHDOG_USEC");

  if(wdog_sec != NULL)
  {
    wdog_msec = strtoul(wdog_sec, NULL, 10);

    /* Min. value is 1 s => WATCHDOG_USEC should be at least 1.000.000 us */
    if(wdog_msec >= 1000000)
    {
      /* Convert us to ms and divide by two to trigger every half timeout */
      wdog_msec /= 2000;

      (void) g_timeout_add(wdog_msec, &nsm_main_on_timer_wdog, NULL);

      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
              DLT_STRING("NSM: Started wdog timer.");
              DLT_STRING("Interval [ms]:"), DLT_UINT(wdog_msec));
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_ERROR,
              DLT_STRING("NSM: Error. Invalid wdog config.");
              DLT_STRING("WATCHDOG_USEC:"), DLT_STRING(wdog_sec));
    }
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
            DLT_STRING("NSM: Daemon not observed by wdog"));
  }
}


/**
 * nsm_main_init:
 *
 * The function initializes all file local variables and sub modules. Also the
 * D-Bus skeleton objects are created here, because they may be accessed early
 * by the NSMC.
 */
static void
nsm_main_init(void)
{
  /* Peristence initialization is done on-demand to save time */
  nsm_session_init();
  nsm_states_init();
  nsm_main_loop = g_main_loop_new(NULL, FALSE);

  nsm_main_consumer_obj   = node_state_consumer_skeleton_new();
  nsm_main_lc_control_obj = node_state_lifecycle_control_skeleton_new();

  /* Set the properties to initial values */
  node_state_consumer_set_boot_mode(nsm_main_consumer_obj, 0);
  node_state_consumer_set_restart_reason(nsm_main_consumer_obj,
                                         (gint) NsmRestartReason_NotSet);
  node_state_consumer_set_shutdown_reason(nsm_main_consumer_obj,
                                          (gint) NsmShutdownReason_NotSet);
  node_state_consumer_set_wake_up_reason(nsm_main_consumer_obj,
                                         (gint) NsmRunningReason_WakeupCan);

  /* Register local D-Bus callbacks */
  (void) g_signal_connect(nsm_main_consumer_obj,
                          "handle-get-interface-version",
                          G_CALLBACK(nsm_main_on_get_interface_version),
                          NULL);

  /* Register the D-Bus callbacks at sub modules */
  (void) nsm_states_connect_signals(nsm_main_lc_control_obj,
                                    nsm_main_consumer_obj);
  (void) nsm_nsmc_connect_signals(nsm_main_lc_control_obj,
                                  nsm_main_consumer_obj);
  (void) nsm_session_connect_signals(nsm_main_consumer_obj);
  nsm_app_status_connect_signals(nsm_main_lc_control_obj,
                                 nsm_main_consumer_obj);
}


/**
 * nsm_main_deinit:
 *
 * The function deinitializes all file local variables and sub modules.
 */
static void
nsm_main_deinit(void)
{
  nsm_states_deinit();
  nsm_session_deinit();
  nsm_app_status_deinit();

  /* Persistence initialization done on demand. Deinit always. */
  nsm_data_deinit();
  nsm_lc_deinit();
}


/**
 * nsm_main_on_sigterm
 * @param data: Optional user data (not used)
 * @return      Always %TRUE to keep callback installed.
 *
 * The function is called when the SIGTERM signal is received.
 */
static gboolean
nsm_main_on_sigterm(G_GNUC_UNUSED gpointer data)
{
  /* The NSMC currently has no deinit interface. Because it is not informed
   * about the termination, it may crash when NSM wants to exit. It has been
   * agreed with the architects that the termination currently is not supported.
   */

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSMA: Ignored SIGTERM, because NSM is a Lifecycle component."));

  return TRUE;
}


/**
 * nsm_main_on_sigint
 * @param data: Optional user data (not used)
 * @return      Always %TRUE to keep callback installed.
 *
 * The function is called when the SIGINT signal is received.
 * It is used for debug purposes only, to be able to stop NSM
 * execution.
 */
static gboolean
nsm_main_on_sigint(G_GNUC_UNUSED gpointer data)
{
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: SIGINT received, quitting the main loop"));

  nsm_main_return = EXIT_SUCCESS;
  g_main_loop_quit(nsm_main_loop);

  return TRUE;
}




/**
 * nsm_main_on_bus_acquired:
 *
 * @param conn: Connection, which was acquired
 * @param name: Bus name
 * @param data: Optionally user data
 *
 * The function is called when a connection to the D-Bus could be established.
 */
static void
nsm_main_on_bus_acquired(GDBusConnection           *conn,
                         G_GNUC_UNUSED const gchar *name,
                         G_GNUC_UNUSED gpointer     data)
{
  /* Store the connection. Needed later, to create life cycle clients. */
  nsm_main_dbus_conn = conn;

  /* Do not automatically exit the main loop when connection is lost.
   * The program terminates nevertheless, but will give useful traces.
   */
  g_dbus_connection_set_exit_on_close(nsm_main_dbus_conn, FALSE);

  /* Export the interfaces */
  if(g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(nsm_main_consumer_obj),
                                      nsm_main_dbus_conn,
                                      NSM_CONSUMER_OBJECT,
                                      NULL) == TRUE)
  {
    if(g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(nsm_main_lc_control_obj),
                                        nsm_main_dbus_conn,
                                        NSM_LIFECYCLE_OBJECT,
                                        NULL) == TRUE)
    {
      DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING("NSM: Bus acquired."));

      nsm_lc_client_old_dbus_setup_callbacks(nsm_main_dbus_conn,
                                             nsm_main_consumer_obj);

      if(nsm_lc_client_dbus_export_if(nsm_main_dbus_conn) != NsmErrorStatus_Ok)
      {
        /* Error: The Shutdown interface could not be exported */
        DLT_LOG(nsm_main_dlt_ctx,
                   DLT_LOG_ERROR,
                   DLT_STRING("NSM: The Shutdown interface could not be exported."));
        nsm_main_return = EXIT_FAILURE;
        g_main_loop_quit(nsm_main_loop);
      }
    }
    else
    {
      /* Error: The LifecycleControl interface could not be exported */
      DLT_LOG(nsm_main_dlt_ctx,
                 DLT_LOG_ERROR,
                 DLT_STRING("NSM: The LifecycleControl interface could not be exported."));
      nsm_main_return = EXIT_FAILURE;
      g_main_loop_quit(nsm_main_loop);
    }
  }
  else
  {
    /* Error: The NodeStateConsumer interface could not be exported */
    DLT_LOG(nsm_main_dlt_ctx,
               DLT_LOG_ERROR,
               DLT_STRING("NSM: The NodeStateConsumer interface could not be exported."));
    nsm_main_return = EXIT_FAILURE;
    g_main_loop_quit(nsm_main_loop);
  }
}


/**
 * nsm_main_on_name_acquired:
 *
 * @param conn: Connection over which the bus name was acquired
 * @param name: Acquired bus name
 * @param data: Optionally user data
 *
 * The function is called when the "bus name" could be acquired on the D-Bus.
 */
static void
nsm_main_on_name_acquired(G_GNUC_UNUSED GDBusConnection *conn,
                          G_GNUC_UNUSED const gchar     *name,
                          G_GNUC_UNUSED gpointer         data)
{
  /* System tests showed that the dbus interface of systemd is activated very
   * late at startup. However, systemd is able to process notifications during
   * its own startup. To speed things up, the NSM therefore uses type "notify".
   */
  sd_notify(0, "READY=1");

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO, DLT_STRING("NSMA: Bus name obtained."));
}


/**
 * nsm_main_on_name_lost:
 *
 * @param conn: Connection. If it is NULL, no D-Bus connection could be
 *              established. Otherwise the bus name was lost.
 * @param name: Bus name
 * @param data: Optionally user data
 *
 * The function is called if either no connection to D-Bus could be established
 * or the bus name could not be acquired.
 */
static void
nsm_main_on_name_lost(G_GNUC_UNUSED GDBusConnection *conn,
                      G_GNUC_UNUSED const gchar     *name,
                      G_GNUC_UNUSED gpointer         data)
{
  /* If this function was called, either the bus connection could not be
   * established or the bus name could not be obtained. In both cases, stop
   * the main loop.
   */

  if(conn == NULL)
  {
    /* If the connection pointer is NULL connection has been lost */
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: nsm_main_on_name_lost: D-Bus connection failed."));
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: nsm_main_on_name_lost: D-Bus name not obtained or lost."));
  }
  nsm_main_return = EXIT_FAILURE;
  g_main_loop_quit(nsm_main_loop);
}


/**
 * nsm_main_on_get_interface_version:
 *
 * @param obj:  Pointer to a NodeStateConsumer object
 * @param inv:  Pointer to a method invocation object
 * @param data: Pointer to optional user data (not used)
 *
 * @return             %TRUE:  Tell D-Bus that method succeeded.
 *                     %FALSE: Let  D-Bus send an error.
 *
 * The function is called from the g_main_loop when the interface version needs
 * to be retrieved.
 */
static gboolean
nsm_main_on_get_interface_version(NodeStateConsumer      *obj,
                                  GDBusMethodInvocation  *inv,
                                  G_GNUC_UNUSED gpointer  data)
{
  node_state_consumer_complete_get_interface_version(obj,
                                                     inv,
                                                     NSM_INTERFACE_VERSION);

  return TRUE;
}


/**
 * nsm_main_on_timer_wdog:
 *
 * @data:   Optional user data.
 * @return: Always %TRUE to keep the timer alive.
 *
 * The function is called cyclically and triggers the systemd wdog.
 */
static gboolean
nsm_main_on_timer_wdog(G_GNUC_UNUSED gpointer data)
{
  (void) sd_notify(0, "WATCHDOG=1");

  DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
          DLT_STRING("NSM: Triggered systemd WDOG. "));

  return TRUE;
}


/**
 * nsm_main_bus_deinit:
 *
 * The function destroys the objected that where created when a D-Bus
 * connection was obtained.
 */
static gboolean
nsm_main_bus_deinit(void)
{
  if(nsm_main_connection_id != 0)
  {
    g_bus_unown_name(nsm_main_connection_id);
  }

  g_main_loop_unref(nsm_main_loop);

  /* Release the (created) skeleton objects */
  if(nsm_main_consumer_obj != NULL)
  {
    if(nsm_main_dbus_conn != NULL)
    {
      /*This disconnects from all connections, so make sure that our connection is not null.
       *This is a safety,optional check */
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(nsm_main_consumer_obj));
    }
    g_object_unref(nsm_main_consumer_obj);
  }

  if(nsm_main_lc_control_obj != NULL)
  {
    if(nsm_main_dbus_conn != NULL)
    {
      /*This disconnects from all connections, so make sure that our connection is not null.
       *This is a safety,optional check */
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(nsm_main_lc_control_obj));
    }
    g_object_unref(nsm_main_lc_control_obj);
  }

  return TRUE;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

unsigned int NsmGetInterfaceVersion(void)
{
	return NSM_INTERFACE_VERSION;
}

/* The main function of the NodeStateManager */
int main(void)
{

#if !GLIB_CHECK_VERSION(2,36,0)
  /* Initialize glib for using "g" types */
  g_type_init();
#endif

  /* Register NSM for DLT */
  DLT_REGISTER_APP("NSM", "Node State Manager");
  DLT_REGISTER_CONTEXT(nsm_main_dlt_ctx, "005", "Context for the NSM");
  DLT_REGISTER_CONTEXT(nsm_nsma_dlt_ctx, "04A", "Context for the NSMA");

  /* Print first msg. to show that NSM is going to start */
  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: NodeStateManager started."),
          DLT_STRING("Version:"), DLT_STRING(VERSION));

  /* Initizialize the Lifecycle client subsystem */
  if(nsm_lc_init() == NsmErrorStatus_Ok)
  {
    if(nsm_nsmc_load_machine() == TRUE)
    {
      /* Currently no other resources accessing the NSM. Prepare it now! */
      nsm_main_init();     /* Initialize file local variables*/

      /* Initialize/start the NSMC */
      if(nsm_nsmc_init_machine() == TRUE)
      {
        /* Start timer to satisfy wdog */
        nsm_main_configure_wdog_timer();

        nsm_main_connection_id =  g_bus_own_name((GBusType) NSM_BUS_TYPE,
                                                 NSM_BUS_NAME,
                                                 G_BUS_NAME_OWNER_FLAGS_NONE,
                                                 &nsm_main_on_bus_acquired,
                                                 &nsm_main_on_name_acquired,
                                                 &nsm_main_on_name_lost,
                                                 NULL,
                                                 NULL);

        /* Add source to catch SIGTERM signal */
        g_unix_signal_add(SIGTERM, &nsm_main_on_sigterm, NULL);
        /* Add source to catch SIGINT signal */
        g_unix_signal_add(SIGINT, &nsm_main_on_sigint, NULL);


        /* Run main loop to get D-Bus connection and export objects. The
         * function will only return, if there was an internal error or
         * it has been cancelled by the user.
         */
        g_main_loop_run(nsm_main_loop);

        if(nsm_main_return == EXIT_SUCCESS)
        {
          DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                  DLT_STRING("NSM: Successfully canceled event loop.");
                  DLT_STRING("Shutting down NodeStateManager."));
        }
        else
        {
          DLT_LOG(nsm_main_dlt_ctx, DLT_LOG_INFO,
                  DLT_STRING("NSM: Error in event loop.");
                  DLT_STRING("Shutting down NodeStateManager."));
        }

        /* The event loop returned. Clean up. */
        (void) nsm_main_bus_deinit();
      }
      else
      {
        /* Failed to init NSMC. Clean up. */
        (void) nsm_main_bus_deinit();
        DLT_LOG(nsm_main_dlt_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NSM: Error. Failed to initialize the NSMC."));
      }

      nsm_main_deinit();

      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NSM:nsm_main_deinit finished"));

      (void) nsm_nsmc_unload_machine();
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed load machine."));
    }
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to load the Lifecycle client subsystem."));
  }

  DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NSM: NodeStateManager stopped."));

  /* Unregister NSM from DLT */
  DLT_UNREGISTER_CONTEXT(nsm_nsma_dlt_ctx);
  DLT_UNREGISTER_CONTEXT(nsm_main_dlt_ctx);
  DLT_UNREGISTER_APP();

  return nsm_main_return;
}
