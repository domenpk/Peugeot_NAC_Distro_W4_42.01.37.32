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
 * SECTION:nhm-userland
 * @title: NodeHealthMonitor (NHM) userland observation
 * @short_description: Process 'userland' checks of the NHM
 *
 * The userland check will test a number of product defined criteria with the
 * aim to ensure that userland is stable and functional. It is able to validate
 * that:
 *
 *   - defined files are present
 *   - defined processes are still running
 *   - user defined processes can be executed with an expected result
 *   - communication on defined dbus addresses is possible
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                         */
#include "nhm-userland.h" /* Own header           */
#include "nhm-helper.h"   /* NHM helper functions */

/* System header files                            */
#include <sys/wait.h> /* Evaluate exit codes      */
#include <stddef.h>   /* NULL                     */
#include <glib.h>     /* glib utilities           */
#include <gio/gio.h>  /* gio to check busses      */
#include <dlt.h>      /* DLT traces               */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

/**
 * NhmUserlandDbusState:
 * @NHM_USERLAND_DBUS_UNKNOWN:    Unknown state to init variables
 * @NHM_USERLAND_DBUS_IDLE:       Dbus ready for communication
 * @NHM_USERLAND_DBUS_REQUESTING: A request is pending
 * @NHM_USERLAND_DBUS_LAST:       Last state for range checking
 *
 * The enumeration is used to control the status of a dbus connection.
 */
typedef enum
{
  NHM_USERLAND_DBUS_UNKNOWN,
  NHM_USERLAND_DBUS_IDLE,
  NHM_USERLAND_DBUS_CONNECTING,
  NHM_USERLAND_DBUS_REQUESTING,
  NHM_USERLAND_DBUS_LAST
} NhmUserlandDbusState;


/**
 * NhmUserlandDbus:
 * @addr: Bus address of the observed dbus.
 * @conn: Connection to bus, created at first check.
 *
 * Used to create an array of monitored busses, based on the config.
 */
typedef struct
{
  gchar                *addr;
  GDBusConnection      *conn;
  NhmUserlandDbusState  state;
} NhmUserlandDbus;


/**
 * NhmUserlandProc:
 * @name:  Path to executable program.
 * @pid:   PID of the started process.
 * @watch: Installed source to check when process finished.
 *
 * The structure is used to remember if processes are currently running and
 * to obtain and verify their exit code.
 */
typedef struct
{
  gchar *name;
  GPid   pid;
  guint  watch;
} NhmUserlandProc;


/**
 * NhmUserlandFile:
 * @name: Path and name of the file.
 *
 * The structure is used to store monitored files.
 */
typedef struct
{
  gchar *name;
} NhmUserlandFile;


/**
 * NhmUserlandProg:
 * @name: Name of the program.
 *
 * The structure is used to store monitored programs.
 */
typedef struct
{
  gchar *name;
} NhmUserlandProg;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Local callbacks for (asynchronous ) checks */
static void nhm_userland_spawn_async_cb    (GPid          pid,
                                            gint          status,
                                            gpointer      user_data);
static void nhm_userland_dbus_get_id_cb    (GObject      *source_object,
                                            GAsyncResult *res,
                                            gpointer      user_data);
static void nhm_userland_dbus_connection_cb(GObject      *source_object,
                                            GAsyncResult *res,
                                            gpointer      user_data);

/* Function to perform (or initiate) checks */
static void nhm_userland_check_file(gpointer data, gpointer user_data);
static void nhm_userland_check_prog(gpointer data, gpointer user_data);
static void nhm_userland_check_proc(gpointer data, gpointer user_data);
static void nhm_userland_check_dbus(gpointer data, gpointer user_data);

/* The main callback of the userland check */
static gboolean nhm_userland_check_cb(gpointer user_data);

/* Add observed objects to lists */
static void nhm_userland_add_file(gchar *str, gpointer user_data);
static void nhm_userland_add_dbus(gchar *str, gpointer user_data);
static void nhm_userland_add_proc(gchar *str, gpointer user_data);
static void nhm_userland_add_prog(gchar *str, gpointer user_data);


/* Free observed objects */
static void nhm_userland_free_file(gpointer data);
static void nhm_userland_free_prog(gpointer data);
static void nhm_userland_free_proc(gpointer data);
static void nhm_userland_free_dbus(gpointer data);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Source ID of a registered userland callback */
static guint                nhm_userland_check_src = 0;

/* Callback if a userland check fails */
static NhmUserlandFailedCb nhm_userland_failed_cb  = NULL;

/* Lists of items that are checked in userland */
static GSList              *nhm_userland_file_list = NULL;
static GSList              *nhm_userland_prog_list = NULL;
static GSList              *nhm_userland_proc_list = NULL;
static GSList              *nhm_userland_dbus_list = NULL;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_userland_dbus_get_id_cb:
 * @source_object: Source of the callback (dbus connection).
 * @res:           Result of the call to GetId.
 * @user_data:     Optional user data (NhmUserlandDbus object).
 *
 * The callback is invoked when there is a result for the GetId call on the
 * dbus, which is used to determine if communication on the dbus is possible.
 */
static void
nhm_userland_dbus_get_id_cb(GObject      *source_object,
                            GAsyncResult *res,
                            gpointer      user_data)
{
  NhmUserlandDbus *dbus    = (NhmUserlandDbus*) user_data;
  GVariant        *var_ret = NULL;
  GError          *error   = NULL;

  if(g_slist_find(nhm_userland_dbus_list, dbus) != NULL)
  {
    /* Dbus is observed. Get result of call to GetId */
    var_ret = g_dbus_connection_call_finish(dbus->conn,
                                            res,
                                            &error);

    if(error == NULL)
    {
      /* Call to GetId successful */
      g_variant_unref(var_ret);
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_DEBUG,
              DLT_STRING("NHM: Userland check sucessful.");
              DLT_STRING("DBus:"); DLT_STRING(dbus->addr));
    }
    else
    {
      /* Call to GetId failed */
      nhm_userland_failed_cb();
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Userland check for dbus failed.");
              DLT_STRING("Error: Failed to call 'GetId'.");
              DLT_STRING("Reason"); DLT_STRING(error->message);
              DLT_STRING(". DBus:"); DLT_STRING(dbus->addr));
      g_error_free(error);
    }

    dbus->state = NHM_USERLAND_DBUS_IDLE;
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_DEBUG,
            DLT_STRING("NHM: Userland check skipped.");
            DLT_STRING("Reason: Returned dbus not observed any longer."));
  }
}


/**
 * nhm_userland_dbus_connection_new_for_address_cb:
 * @source_object: Source of the callback.
 * @res:           Result of the dbus connection request.
 * @user_data:     Optional user data (NhmUserlandDbus object).
 *
 * The callback is invoked when there is a result for a dbus connection request.
 * If a connection was obtained, the test will proceed and call GetId to test if
 * the communication on the dbus is possible. If the connection request failed,
 * the "failed callback" will be called.
 */
static void
nhm_userland_dbus_connection_cb(GObject      *source_object,
                                GAsyncResult *res,
                                gpointer      user_data)
{
  NhmUserlandDbus *dbus  = (NhmUserlandDbus*) user_data;
  GError          *error = NULL;
  GDBusConnection *conn  = NULL;

  /* Check if the dbus is still on the list */
  if(g_slist_find(nhm_userland_dbus_list, dbus) != NULL)
  {
    /* Retrieve the result of the connection request */
    conn = g_dbus_connection_new_for_address_finish(res, &error);

    if(error == NULL)
    {
      dbus->conn = conn;

      /* Protect us from exiting when connection is closed */
      g_dbus_connection_set_exit_on_close(dbus->conn, FALSE);

      dbus->state = NHM_USERLAND_DBUS_REQUESTING;
      g_dbus_connection_call(dbus->conn,
                             "org.freedesktop.DBus",
                             "/org/freedesktop/DBus",
                             "org.freedesktop.DBus",
                             "GetId",
                             NULL,
                             NULL,
                             G_DBUS_CALL_FLAGS_NONE,
                             -1,
                             NULL,
                             &nhm_userland_dbus_get_id_cb,
                             dbus);
    }
    else
    {
      nhm_userland_failed_cb();

      dbus->state = NHM_USERLAND_DBUS_IDLE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Userland check for dbus failed.");
              DLT_STRING("Error: Failed to obtain connection.");
              DLT_STRING("Reason"); DLT_STRING(error->message);
              DLT_STRING("DBus:");  DLT_STRING(dbus->addr));
      g_error_free(error);
    }
  }
  else if(nhm_userland_dbus_list == NULL)
  {
    /* list is NULL: userland_stop was called in the meantime. dbus is an invalid pointer */
    DLT_LOG(nhm_helper_trace_ctx,
        DLT_LOG_INFO,
        DLT_STRING("NHM: Userland check ignored dbus.");
        DLT_STRING("Reason: List is NULL."));
  }
  else
  {
    /* The dbus for which the callback arrived is not on the list anymore */
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Userland check ignored dbus.");
            DLT_STRING("Reason"); DLT_STRING("DBus not on list anymore");
            DLT_STRING("DBus:");  DLT_STRING(dbus->addr));
  }
}



/**
 * nhm_userland_spawn_async_cb:
 * @pid:       Former PID of child process that terminated.
 * @status:    Exit status according to waitpid().
 * @user_data: Optional user data. Structure of type NhmUserlandProc
 *             that describes the observed process.
 *
 * The function is called when an observed process finishes. It is set up as
 * a callback in g_child_watch_add(). In the function the exit code of the
 * process is obtained. In case the program terminated unusual or the exit
 * code is not '0, the "failed callback" is called.
 */
static void
nhm_userland_spawn_async_cb(GPid     pid,
                            gint     status,
                            gpointer user_data)
{
  NhmUserlandProc *proc      = (NhmUserlandProc*) user_data;
  gint             exit_code = 0;

  if(g_slist_find(nhm_userland_proc_list, proc) != NULL)
  {
    if(WIFEXITED(status))
    {
      /* Program terminated valid. Check exit status. */
      exit_code = WEXITSTATUS(status);

      if(exit_code == 0)
      {
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_DEBUG,
                DLT_STRING("NHM: Userland check successful.");
                DLT_STRING("Proc:"); DLT_STRING(proc->name));
      }
      else
      {
        nhm_userland_failed_cb();
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_INFO,
                DLT_STRING("NHM: Userland check failed.");
                DLT_STRING("Reason: Invalid process exit code.");
                DLT_STRING("Proc:"); DLT_STRING(proc->name);
                DLT_STRING("Code:"); DLT_INT(exit_code));
      }
    }
    else
    {
      /* Program terminated unusal. Assume that this is an error. */
      nhm_userland_failed_cb();
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Observed process terminated unusual.");
              DLT_STRING("Proc:"); DLT_STRING(proc->name));
    }

    g_source_remove(proc->watch);
    proc->watch = 0;

    g_spawn_close_pid(proc->pid);
    proc->pid   = 0;
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_DEBUG,
            DLT_STRING("NHM: Userland check skipped.");
            DLT_STRING("Reason: Returned process not observed any longer."));
  }
}


/**
 * nhm_userland_check_file:
 * @file:      The full path to a file
 * @user_data: Optional user_data.
 *
 * Tests if a file exists and passes the result to the given callback.
 * The function is used as a callback in g_slist_foreach().
 */
static void
nhm_userland_check_file(gpointer data,
                        gpointer user_data)
{
  NhmUserlandFile *file = (NhmUserlandFile*) data;

  if(g_file_test(file->name, G_FILE_TEST_EXISTS) == TRUE)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_DEBUG,
            DLT_STRING("NHM: Userland check successful.");
            DLT_STRING("File:"); DLT_STRING(file->name));
  }
  else
  {
    nhm_userland_failed_cb();
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Userland check failed.");
            DLT_STRING("File:"); DLT_STRING(file->name));
  }
}


/**
 * nhm_userland_check_prog:
 * @prog:      Name of the program.
 * @user_data: Optional user data.
 *
 * The function checks if a process is running (based on the process info in
 * '/proc') and passes the result to the given callback. The function is used
 * as a callback in g_slist_foreach().
 */
static void
nhm_userland_check_prog(gpointer data,
                        gpointer user_data)
{
  GDir            *root_dir   = NULL;
  const gchar     *proc_dir   = NULL;
  gchar           *exe_link   = NULL;
  gchar           *prog_name  = NULL;
  gboolean         prog_found = FALSE;
  GError          *error      = NULL;
  NhmUserlandProg *prog       = (NhmUserlandProg*) data;

  root_dir = g_dir_open("/proc/", 0, &error);

  if(error == NULL)
  {
    for(proc_dir = g_dir_read_name(root_dir);
        (proc_dir != NULL) && (prog_found == FALSE);
        proc_dir = g_dir_read_name(root_dir))
    {
      exe_link = g_strconcat("/proc/", proc_dir, "/exe", NULL);

      prog_name = g_file_read_link(exe_link, NULL);
      if(prog_name != NULL)
      {
        prog_found = (g_strcmp0(prog_name, prog->name) == 0);
        g_free(prog_name);
      }

      g_free(exe_link);
    }

    if(prog_found == TRUE)
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_DEBUG,
              DLT_STRING("NHM: Userland check successful.");
              DLT_STRING("Prog:"); DLT_STRING(prog->name));
    }
    else
    {
      nhm_userland_failed_cb();
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Userland check failed.");
              DLT_STRING("Prog:"); DLT_STRING(prog->name));
    }

    g_dir_close(root_dir);
  }
  else
  {
    nhm_userland_failed_cb();
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Userland check failed.");
            DLT_STRING("Error: Proc folder for program check not readable.");
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }
}


/**
 * nhm_userland_check_proc:
 * @proc: Full path to the executable of the process.
 *
 * The function spawns a process whose return value should be observed,
 * if the process is not already running. The determination whether the
 * process exited successful is done in a child callback when the process
 * terminated. This function is used as a callback in g_slist_foreach().
 */
static void
nhm_userland_check_proc(gpointer data,
                        gpointer user_data)
{
  NhmUserlandProc *proc   = (NhmUserlandProc*) data;
  gchar           *argv[] = {NULL, NULL};
  GError          *error  = NULL;

  if(proc->pid == 0)
  {
    /* Start the process.*/
    argv[0] = proc->name;

    if(g_spawn_async(NULL,
                     argv,
                     NULL,
                       G_SPAWN_STDOUT_TO_DEV_NULL
                     | G_SPAWN_STDERR_TO_DEV_NULL
                     | G_SPAWN_DO_NOT_REAP_CHILD,
                     NULL,
                     NULL,
                     &proc->pid,
                     &error) == TRUE)
    {
      proc->watch = g_child_watch_add(proc->pid,
                                      &nhm_userland_spawn_async_cb,
                                      proc);
    }
    else
    {
      /* Prog. execution failed. */
      nhm_userland_failed_cb();

      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Process check failed.");
              DLT_STRING("Error: Monitored process not started.");
              DLT_STRING("Reason:"); DLT_STRING(error->message));
      g_error_free(error);
    }
  }
  else
  {
    /* The process is still running. Do not spawn another instance */
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Userland check skipped.");
            DLT_STRING("Reason: Observed process still running.");
            DLT_STRING("Proc:"); DLT_STRING(proc->name));
  }
}


/**
 * nhm_userland_check_dbus:
 * @data:      Carries a pointer to an object of type NhmUserlandDbus.
 * @user_data: Optional user data (unused).
 *
 * The function initiates a check if the dbus communication on the passed bus
 * is possible. If the NHM is not connected to the bus yet, a connection is
 * obtained asynchronously and the test (a call to org.freedesktop.DBus.GetId)
 * is issued in the callback nhm_userland_dbus_connection_new_for_address_cb(),
 * when the connection was obtained. If the connection is already present, the
 * call to "GetId" is immediately done. This function is used as a callback in
 * g_slist_foreach().
 */
static void
nhm_userland_check_dbus(gpointer data,
                        gpointer user_data)
{
  NhmUserlandDbus *dbus = (NhmUserlandDbus*) data;

  /* Check the state of the connection */
  switch(dbus->state)
  {
    /* No communication on the connection */
    case NHM_USERLAND_DBUS_IDLE:
      if(dbus->conn == NULL)
      {
        /* The connection is not initialized. Connect. */
        dbus->state = NHM_USERLAND_DBUS_CONNECTING;
        g_dbus_connection_new_for_address(
            dbus->addr,
              G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT
            | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
            NULL,
            NULL,
            &nhm_userland_dbus_connection_cb,
            dbus);
      }
      else
      {
        /* Connection initialized and no call pending. Call. */
        dbus->state = NHM_USERLAND_DBUS_REQUESTING;
        g_dbus_connection_call(dbus->conn,
                               "org.freedesktop.DBus",
                               "/org/freedesktop/DBus",
                               "org.freedesktop.DBus",
                               "GetId",
                               NULL,
                               NULL,
                               G_DBUS_CALL_FLAGS_NONE,
                               -1,
                               NULL,
                               &nhm_userland_dbus_get_id_cb,
                               dbus);
      }
    break;

    case NHM_USERLAND_DBUS_REQUESTING:
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Userland check skipped.");
              DLT_STRING("Reason: Waiting for pending request on dbus.");
              DLT_STRING("Addr:"); DLT_STRING(dbus->addr));
    break;

    case NHM_USERLAND_DBUS_CONNECTING:
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Userland check skipped.");
              DLT_STRING("Reason: Waiting for connection on dbus.");
              DLT_STRING("Addr:"); DLT_STRING(dbus->addr));
    break;

    default:
      nhm_userland_failed_cb();
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Userland check failed.");
              DLT_STRING("Reason: DBus connection in unexpected state.");
              DLT_STRING("Addr:"); DLT_STRING(dbus->addr);
              DLT_STRING("State:"); DLT_INT(dbus->state));
    break;
  }
}


/**
 * nhm_userland_check_cb:
 * @user_data: Optional user data
 *
 * Timer callback, called periodically to perform 'userland' checks.
 *
 * Return value: Always %TRUE to keep timer for callback alive.
 */
static gboolean
nhm_userland_check_cb(gpointer user_data)
{
  /* Check if monitored files exist */
  g_slist_foreach(nhm_userland_file_list, &nhm_userland_check_file, NULL);

  /* Check if monitored programs are running */
  g_slist_foreach(nhm_userland_prog_list, &nhm_userland_check_prog, NULL);

  /* Check if monitored processes return valid */
  g_slist_foreach(nhm_userland_proc_list, &nhm_userland_check_proc, NULL);

  /* Check if monitored dbusses are alive */
  g_slist_foreach(nhm_userland_dbus_list, &nhm_userland_check_dbus, NULL);

  return TRUE;
}


/**
 * nhm_userland_add_file:
 * @str:       String containing a file name.
 * @user_data: Optional user data (not used).
 *
 * The function creates a NhmUserlandFile object for an observed file and adds
 * it to the list of observed files. The function is used as callback in
 * nhm_helper_strv_foreach().
 */
static void
nhm_userland_add_file(gchar    *str,
                      gpointer  user_data)
{
  NhmUserlandFile *file = NULL;

  file       = g_new(NhmUserlandFile, (gsize) 1U);
  file->name = g_strdup(str);

  nhm_userland_file_list = g_slist_append(nhm_userland_file_list, file);
}


/**
 * nhm_userland_add_dbus:
 * @str:       String containing a dbus address.
 * @user_data: Optional user data (not used).
 *
 * The function creates a NhmUserlandDbus object for an observed dbus and adds
 * it to the list of observed busses. The function is used as callback in
 * nhm_helper_strv_foreach().
 */
static void
nhm_userland_add_dbus(gchar    *str,
                      gpointer  user_data)
{
  NhmUserlandDbus *dbus = NULL;

  dbus = g_new(NhmUserlandDbus, (gsize) 1U);
  dbus->conn  = NULL;
  dbus->state = NHM_USERLAND_DBUS_IDLE;
  dbus->addr  = g_strdup(str);

  nhm_userland_dbus_list = g_slist_append(nhm_userland_dbus_list, dbus);
}


/**
 * nhm_userland_add_proc:
 * @str:       String containing path to an executable process.
 * @user_data: Optional user data (not used).
 *
 * The function creates a NhmUserlandProc object for an observed process and
 * adds it to the list of observed processes. The function is used as callback
 * in nhm_helper_strv_foreach().
 */
static void
nhm_userland_add_proc(gchar    *str,
                      gpointer  user_data)
{
  NhmUserlandProc *proc = NULL;

  proc        = g_new(NhmUserlandProc, (gsize) 1U);
  proc->pid   = 0;
  proc->name  = g_strdup(str);
  proc->watch = 0;

  nhm_userland_proc_list = g_slist_append(nhm_userland_proc_list, proc);
}


/**
 * nhm_userland_add_prog:
 * @str:       String containing path to an executable program.
 * @user_data: Optional user data (not used).
 *
 * The function creates a NhmUserlandProg object for an observed program and
 * adds it to the list of observed programs. The function is used as callback
 * in nhm_helper_strv_foreach().
 */
static void
nhm_userland_add_prog(gchar    *str,
                      gpointer  user_data)
{
  NhmUserlandProg *prog = NULL;

  prog        = g_new(NhmUserlandProg, (gsize) 1U);
  prog->name  = g_strdup(str);

  nhm_userland_prog_list = g_slist_append(nhm_userland_prog_list, prog);
}


/**
 * nhm_userland_free_file:
 * @data: Pointer to a NhmUserlandFile object.
 *
 * The function frees the NhmUserlandFile object and its members.
 * It is used as a callback in g_slist_free_full().
 */
static void
nhm_userland_free_file(gpointer data)
{
  NhmUserlandFile *file = (NhmUserlandFile*) data;

  g_free(file->name);
  g_free(file);
}


/**
 * nhm_userland_free_prog:
 * @data: Pointer to a NhmUserlandProg object.
 *
 * The function frees the NhmUserlandProg object and its members.
 * It is used as a callback in g_slist_free_full().
 */
static void
nhm_userland_free_prog(gpointer data)
{
  NhmUserlandProg *prog = (NhmUserlandProg*) data;

  g_free(prog->name);
  g_free(prog);
}


/**
 * nhm_userland_free_proc:
 * @data: Pointer to a NhmUserlandProg object.
 *
 * The function frees the NhmUserlandProc object and its members.
 * It is used as a callback in g_slist_free_full().
 */
static void
nhm_userland_free_proc(gpointer data)
{
  NhmUserlandProc *proc = (NhmUserlandProc*) data;

  if(proc->watch != 0)
  {
    if(g_source_remove(proc->watch) != TRUE)
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: Issue in program deinitialization.");
              DLT_STRING("Reason: Failed to unregister watch source."));
    }
  }

  if(proc->pid != 0)
  {
    g_spawn_close_pid(proc->pid);
  }

  g_free(proc->name);
  g_free(proc);
}


/**
 * nhm_userland_free_dbus:
 * @data: Pointer to a NhmUserlandDbus object.
 *
 * The function frees the NhmUserlandDbus object and its members.
 * It is used as a callback in g_slist_free_full().
 */
static void
nhm_userland_free_dbus(gpointer data)
{
  NhmUserlandDbus *dbus = (NhmUserlandDbus*) data;

  g_free(dbus->addr);

  if(dbus->conn != NULL)
  {
    g_object_unref(dbus->conn);
  }

  g_free(dbus);
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/


/**
 * nhm_userland_start:
 * @cfg:       Configuration used to create the userland checks.
 *             The configuration data is consumed and therefore
 *             doesn't have to stay valid after the function returned.
 * @failed_cb: Callback that is invoked when the userland check fails.
 *
 * The function will start the userland check by creating the necessary
 * check objects from the passed configuration and installing the timer
 * with the given cycle time. Please note that the actual userland check
 * starts with the first timer event.
 */
void nhm_userland_start(NhmConfigUserland   *cfg,
                        NhmUserlandFailedCb  failed_cb)
{
  /* If a userland check is already running, stop it */
  if(nhm_userland_check_src != 0)
  {
    nhm_userland_stop();
  }

  /* Install timer, store callback  and create resources for userland checks */
  if(cfg->interval > 0)
  {
    nhm_userland_check_src = g_timeout_add_seconds(cfg->interval,
                                                   &nhm_userland_check_cb,
                                                   NULL);

    nhm_userland_failed_cb = failed_cb;

    nhm_helper_strv_foreach(cfg->file, &nhm_userland_add_file, NULL);
    nhm_helper_strv_foreach(cfg->prog, &nhm_userland_add_prog, NULL);
    nhm_helper_strv_foreach(cfg->proc, &nhm_userland_add_proc, NULL);
    nhm_helper_strv_foreach(cfg->dbus, &nhm_userland_add_dbus, NULL);

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Userland check enabled.");
            DLT_STRING("Cycle:"); DLT_UINT(cfg->interval); DLT_STRING("s"));
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_DEBUG,
            DLT_STRING("NHM: Userland check not enabled.");
            DLT_STRING("Reason: No cycle time configured."));
  }
}


/**
 * nhm_userland_stop:
 *
 * Stops an ongoing userland check and destroys all objects that have
 * been created for checks.
 */
void
nhm_userland_stop(void)
{
  if(nhm_userland_check_src != 0)
  {
    g_slist_free_full(nhm_userland_file_list, &nhm_userland_free_file);
    g_slist_free_full(nhm_userland_prog_list, &nhm_userland_free_prog);
    g_slist_free_full(nhm_userland_proc_list, &nhm_userland_free_proc);
    g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

    if(g_source_remove(nhm_userland_check_src) != TRUE)
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: Issue in userland deinitialization.");
              DLT_STRING("Reason: Failed to unregister timer source."));
    }

    nhm_userland_check_src = 0;
    nhm_userland_failed_cb = NULL;
    nhm_userland_file_list = NULL;
    nhm_userland_prog_list = NULL;
    nhm_userland_proc_list = NULL;
    nhm_userland_dbus_list = NULL;

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Userland check disabled."));
  }
}
