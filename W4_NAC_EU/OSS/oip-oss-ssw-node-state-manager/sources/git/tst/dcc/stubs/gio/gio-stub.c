/* NSM - NodeStateManager
 *
 * Implementation of stubs for gio
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                           */
#include "gio-stub.h" /* own header                 */

/* System header files                              */
#include <gio/gio.h>  /* Include header of real gio */
#include <glib.h>     /* gtypes                     */
#include <stddef.h>   /* NULL                       */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

gboolean  g_bus_get_sync_set_error                              = FALSE;
gboolean  g_dbus_interface_skeleton_export_stub_set_error       = FALSE;
gboolean  g_main_loop_quit_stub_called                          = FALSE;
guint     g_timeout_add_seconds_called_interval                 = 0;
gboolean  g_timeout_add_seconds_called                          = FALSE;
gboolean  g_dbus_connection_new_for_address_sync_stub_set_error = FALSE;
gboolean  g_dbus_connection_call_stub_called                    = FALSE;
gboolean  g_source_remove_return                                = FALSE;
gboolean  g_source_remove_called                                = FALSE;
gboolean  g_dbus_connection_new_for_address_stub_called         = FALSE;
gboolean  g_file_test_stub_return                               = FALSE;
const gchar *g_getenv_stub_return                               = NULL;
gboolean  g_timeout_add_stub_called                             = FALSE;
guint     g_timeout_add_stub_interval                           = 0;
GMainLoop* g_main_loop_new_return                               = NULL;
gboolean  g_main_loop_new_called                                = FALSE;
gboolean  g_free_called                                         = FALSE;
gboolean  g_dbus_connection_set_exit_on_close_called            = FALSE;
gboolean  g_bus_unown_name_called                               = FALSE;
gboolean  g_object_unref_called                                 = FALSE;
gboolean  g_main_loop_unref_called                              = FALSE;
gboolean  g_slist_free_full_called                              = FALSE;
gboolean  g_signal_connect_data_called                          = FALSE;
gboolean  g_hash_table_destroy_called                           = FALSE;
gboolean  g_hash_table_new_full_called                          = FALSE;
GHashTable *g_hash_table_new_full_return                        = NULL;
gboolean  g_hash_table_insert_called                            = FALSE;
gpointer  g_hash_table_insert_value                             = NULL;
gboolean  g_hash_table_insert_return                            = TRUE;
gboolean  g_hash_table_lookup_called                            = FALSE;
gpointer  g_hash_table_lookup_return                            = NULL;
gboolean  g_hash_table_remove_called                            = FALSE;
gboolean  g_hash_table_remove_return                            = FALSE;
guint     g_list_foreach_user_data                              = 0;
gboolean  g_list_foreach_called                                 = FALSE;
gchar*    g_dbus_method_invocation_get_sender_return            = NULL;
gboolean  g_bus_unwatch_name_called                             = FALSE;
gpointer  g_list_prepend_data                                   = NULL;
gboolean  g_bus_watch_name_on_connection_called                 = FALSE;
guint     g_bus_watch_name_on_connection_return                 = 0;
gboolean  g_dbus_connection_call_sync_set_error                 = FALSE;
GVariant* g_dbus_connection_call_sync_return                    = NULL;
gboolean  g_list_remove_called                                  = FALSE;
guint     g_list_length_return                                  = 0;
GCancellable* g_cancellable_new_return                          = NULL;
gboolean  g_cancellable_cancel_called                           = FALSE;
gboolean  g_module_supported_return                             = FALSE;
GModule*  g_module_open_return                                  = NULL;
gboolean  g_module_symbol_return                                = FALSE;
gboolean  g_module_close_return                                 = FALSE;

GDbusConnectionCallFinishStubCtrl  g_dbus_connection_call_finish_stub_ctrl;
GDbusConnectionCallSyncStubCtrl    g_dbus_connection_call_sync_stub_control;
GBusGetFinishStubCtrl              g_bus_get_finish_stub_ctrl;
GSpawnAsyncStubCall                g_spawn_async_stub_ctrl;

GFileReadLinkStubCall g_file_read_link_stub_ctrl;
GDirOpenStubCall      g_dir_open_stub_ctrl;
GDirReadNameStubCtrl  g_dir_read_name_stub_ctrl;
GDbusConnectionNewForAddressFinishCall g_dbus_connection_new_for_address_finish_ctrl;
GKeyFileLoadFromFileCall               g_key_file_load_from_file_ctrl;
GKeyFileGetIntegerCall                 g_key_file_get_integer_ctrl;
GKeyFileGetStringListCall              g_key_file_get_string_list_ctrl;

static GModuleSymbolCall                g_module_symbol_call_table[] =
{
    {"NsmcInit",                  FALSE},
    {"NsmcLucRequired",           FALSE},
    {"NsmcSetData",               FALSE},
    {"NsmcRequestNodeRestart",    FALSE},
    {"NsmcGetInterfaceVersion",   FALSE}
};


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/


/**
 * g_file_test_stub:
 *
 * Stub for g_file_test()
 */
gboolean
g_file_test_stub(const gchar *filename,
                 GFileTest    test)
{
  return g_file_test_stub_return;
}


/**
 * g_file_read_link_stub:
 *
 * Stub for g_file_read_link()
 */
gchar*
g_file_read_link_stub(const gchar  *filename,
                      GError      **error)
{
  if(error != NULL)
  {
    *error = g_file_read_link_stub_ctrl.error;
  }

  return g_file_read_link_stub_ctrl.retval;
}

/**
 * g_dir_open_stub:
 *
 * Stub for g_dir_open()
 */
GDir*
g_dir_open_stub(const gchar *path,
                guint        flags,
                GError     **error)
{
  *error = g_dir_open_stub_ctrl.error;
  return g_dir_open_stub_ctrl.retval;
}


/**
 * g_dir_read_name_stub:
 *
 * Stub for g_dir_read_name()
 */
const gchar*
g_dir_read_name_stub(GDir *dir)
{
  guint        idx    = 0;
  const gchar *retval = NULL;

  idx    = g_dir_read_name_stub_ctrl.idx;
  retval = g_dir_read_name_stub_ctrl.call[idx].retval;

  g_dir_read_name_stub_ctrl.idx++;

  return retval;
}

/**
 * g_dir_close_stub:
 *
 * Stub for g_dir_close()
 */
void
g_dir_close_stub(GDir *dir)
{
}


/**
 * g_bus_get_sync_stub:
 *
 * Stub for g_bus_get_sync()
 */
GDBusConnection*
g_bus_get_sync_stub(GBusType       bus_type,
                    GCancellable  *cancellable,
                    GError       **error)
{
  GDBusConnection *retval = NULL;

  if(g_bus_get_sync_set_error == FALSE)
  {
    retval = g_object_new(G_TYPE_DBUS_CONNECTION, NULL);
  }
  else
  {
    retval = NULL;
    g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);
  }

  return retval;
}



/**
 * g_bus_get_stub:
 *
 * Stub for g_bus_get()
 */
void
g_bus_get_stub(GBusType             bus_type,
               GCancellable        *cancellable,
               GAsyncReadyCallback  callback,
               gpointer             user_data)
{

}


/**
 * g_bus_get_finish_stub:
 *
 * Stub for g_bus_get_finish().
 */
GDBusConnection*
g_bus_get_finish_stub(GAsyncResult   *res,
                      GError       **error)
{
  guint              idx    = 0;
  GBusGetFinishCall *call   = NULL;
  GDBusConnection   *retval = NULL;

  idx    =  g_bus_get_finish_stub_ctrl.idx;
  call   = &g_bus_get_finish_stub_ctrl.call[idx];
  retval = call->retval;
  *error = call->error;

  g_bus_get_finish_stub_ctrl.idx++;

  return retval;
}


/**
 * g_dbus_connection_call_stub:
 *
 * Stub for g_dbus_connection_call()
 */
void
g_dbus_connection_call_stub(GDBusConnection    *connection,
                            const gchar        *bus_name,
                            const gchar        *object_path,
                            const gchar        *interface_name,
                            const gchar        *method_name,
                            GVariant           *parameters,
                            const GVariantType *reply_type,
                            GDBusCallFlags      flags,
                            gint                timeout_msec,
                            GCancellable       *cancellable,
                            GAsyncReadyCallback callback,
                            gpointer            user_data)
{
  if(parameters != NULL)
  {
    g_variant_unref(parameters);
  }

  if(cancellable != NULL)
  {
    g_object_unref(cancellable);
  }

  g_dbus_connection_call_stub_called = TRUE;
}


GVariant*
g_dbus_connection_call_finish_stub(GDBusConnection  *connection,
                                   GAsyncResult     *res,
                                   GError          **error)
{
  GVariant                      *retval = NULL;
  guint                          idx    = 0;
  GDbusConnectionCallFinishCall *call   = NULL;

  idx    = g_dbus_connection_call_finish_stub_ctrl.count;
  call   = &g_dbus_connection_call_finish_stub_ctrl.calls[idx];
  retval = call->retval;
  if(error != NULL)
  {
    *error = call->out_error;
  }

  g_dbus_connection_call_finish_stub_ctrl.count++;

  return retval;
}


/**
 * g_bus_own_name_stub:
 *
 * Stub for g_bus_own_name()
 */
guint
g_bus_own_name_stub(GBusType                  bus_type,
                    const gchar              *name,
                    GBusNameOwnerFlags        flags,
                    GBusAcquiredCallback      bus_acquired_handler,
                    GBusNameAcquiredCallback  name_acquired_handler,
                    GBusNameLostCallback      name_lost_handler,
                    gpointer                  user_data,
                    GDestroyNotify            user_data_free_func)
{
  return 0;
}


/**
 * g_bus_unown_name_stub:
 *
 * Stub for g_bus_unown_name()
 */
void
g_bus_unown_name_stub (guint owner_id)
{
  g_bus_unown_name_called = TRUE;
}

/**
 * g_dbus_connection_get_unique_name_stub:
 *
 * Stub for g_dbus_connection_get_unique_name()
 */
const gchar*
g_dbus_connection_get_unique_name_stub(GDBusConnection *connection)
{
  return NULL;
}

/**
 * g_dbus_interface_skeleton_export_stub:
 *
 * Stub for g_dbus_interface_skeleton_export()
 */
gboolean
g_dbus_interface_skeleton_export_stub(GDBusInterfaceSkeleton *interface_,
                                      GDBusConnection        *connection,
                                      const gchar            *object_path,
                                      GError                **error)
{
  gboolean retval = FALSE;

  if(g_dbus_interface_skeleton_export_stub_set_error == FALSE)
  {
    retval = TRUE;
  }
  else
  {
    retval = FALSE;
    if(error!=NULL)
    {
      /*Produces unidentified segfault! Kept for further investigation.*/
      /*g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);*/
    }
  }

  return retval;
}


/**
 * g_dbus_connection_new_for_address_stub:
 *
 * Stub for g_dbus_connection_new_for_address()
 */
void
g_dbus_connection_new_for_address_stub(const gchar            *address,
                                       GDBusConnectionFlags    flags,
                                       GDBusAuthObserver      *observer,
                                       GCancellable           *cancellable,
                                       GAsyncReadyCallback     callback,
                                       gpointer                user_data)
{
  g_dbus_connection_new_for_address_stub_called = TRUE;
}


GDBusConnection*
g_dbus_connection_new_for_address_finish_stub(GAsyncResult  *res,
                                              GError       **error)
{
  if(error != NULL)
  {
    *error = g_dbus_connection_new_for_address_finish_ctrl.error;
  }

  return g_dbus_connection_new_for_address_finish_ctrl.retval;
}


/**
 * g_dbus_connection_new_for_address_sync_stub:
 *
 * Stub for g_dbus_connection_new_for_address_sync()
 */
GDBusConnection*
g_dbus_connection_new_for_address_sync_stub(const gchar          *address,
                                            GDBusConnectionFlags  flags,
                                            GDBusAuthObserver    *observer,
                                            GCancellable         *cancellable,
                                            GError              **error)
{
  GDBusConnection *retval = NULL;

  if(g_dbus_connection_new_for_address_sync_stub_set_error == FALSE)
  {
    retval = g_object_new(G_TYPE_DBUS_CONNECTION, NULL);
  }
  else
  {
    retval = NULL;
    g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);
  }

  return retval;
}


/**
 * g_dbus_connection_call_sync_stub:
 *
 * Stub for g_dbus_connection_call_sync()
 */
GVariant*
g_dbus_connection_call_sync_stub(GDBusConnection    *connection,
                                 const gchar        *bus_name,
                                 const gchar        *object_path,
                                 const gchar        *interface_name,
                                 const gchar        *method_name,
                                 GVariant           *parameters,
                                 const GVariantType *reply_type,
                                 GDBusCallFlags      flags,
                                 gint                timeout_msec,
                                 GCancellable       *cancellable,
                                 GError            **error)
{
  GVariant                    *rval     = NULL;
  GDbusConnectionCallSyncCall *call     = NULL;
  guint                        call_idx = 0;

  call_idx = g_dbus_connection_call_sync_stub_control.count;
  call     = &g_dbus_connection_call_sync_stub_control.calls[call_idx];
  rval     = call->rval;
  *error   = call->error;

  g_dbus_connection_call_sync_stub_control.count++;

  return rval;
}

/**
 * g_dbus_connection_signal_subscribe_stub:
 *
 * Stub for g_dbus_connection_signal_subscribe()
 */
guint
g_dbus_connection_signal_subscribe_stub(GDBusConnection     *connection,
                                        const gchar         *sender,
                                        const gchar         *interface_name,
                                        const gchar         *member,
                                        const gchar         *object_path,
                                        const gchar         *arg0,
                                        GDBusSignalFlags     flags,
                                        GDBusSignalCallback  callback,
                                        gpointer             user_data,
                                        GDestroyNotify       user_data_free_func)
{
  return 0;
}


/**
 * g_dbus_connection_signal_unsubscribe_stub:
 *
 * Stub for g_dbus_connection_signal_unsubscribe()
 */
void
g_dbus_connection_signal_unsubscribe_stub(GDBusConnection *connection,
                                          guint            subscription_id)
{

}


/**
 * g_main_loop_run_stub:
 *
 * Stub for g_main_loop_run()
 */
void
g_main_loop_run_stub(GMainLoop *loop)
{
}

/**
 * g_main_loop_quit_stub:
 *
 * Stub for g_main_loop_quit()
 */
void
g_main_loop_quit_stub(GMainLoop *loop)
{
  g_main_loop_quit_stub_called = TRUE;
}


/**
 * g_source_remove_stub:
 *
 * Stub for g_source_remove().
 */
gboolean
g_source_remove_stub(guint tag)
{
  g_source_remove_called = TRUE;
  return g_source_remove_return;
}


/**
 * g_timeout_add_seconds_stub:
 *
 * Stub for g_timeout_add_seconds()
 */
guint
g_timeout_add_seconds_stub(guint       interval,
                           GSourceFunc function,
                           gpointer    data)
{
  g_timeout_add_seconds_called_interval = interval;
  g_timeout_add_seconds_called          = TRUE;

  return 0;
}

/**
 * g_signal_connect_data_stub:
 *
 * Stub for g_signal_connect_data()
 */
gulong
g_signal_connect_data_stub(gpointer       instance,
                           const gchar   *detailed_signal,
                           GCallback      c_handler,
                           gpointer       data,
                           GClosureNotify destroy_data,
                           GConnectFlags  connect_flags)
{
  g_signal_connect_data_called = TRUE;
  return 0;
}


/**
 * g_spawn_close_pid_stub:
 *
 * Stub for g_spawn_close_pid()
 */
void
g_spawn_close_pid_stub(GPid pid)
{

}


/**
 * g_child_watch_add_stub:
 *
 * Stub for g_child_watch_add()
 */
guint
g_child_watch_add_stub(GPid            pid,
                       GChildWatchFunc function,
                       gpointer        data)
{
  return 0;
}


/**
 * g_spawn_sync_stub:
 *
 * Stub for g_spawn_sync()
 */
gboolean
g_spawn_sync_stub(const gchar          *working_directory,
                  gchar               **argv,
                  gchar               **envp,
                  GSpawnFlags           flags,
                  GSpawnChildSetupFunc  child_setup,
                  gpointer              user_data,
                  gchar               **standard_output,
                  gchar               **standard_error,
                  gint                 *exit_status,
                  GError              **error)
{
  gboolean retval = FALSE;

  return retval;
}


/**
 * g_spawn_async_stub:
 *
 * Stub for g_spawn_async()
 */
gboolean
g_spawn_async_stub(const gchar           *working_directory,
                   gchar                **argv,
                   gchar                **envp,
                   GSpawnFlags            flags,
                   GSpawnChildSetupFunc   child_setup,
                   gpointer               user_data,
                   GPid                  *child_pid,
                   GError               **error)
{
  *error = g_spawn_async_stub_ctrl.error;
  return g_spawn_async_stub_ctrl.retval;
}


/**
 * g_getenv_stub:
 *
 * Stub for g_getenv().
 */
const gchar*
g_getenv_stub(const gchar *variable)
{
  return g_getenv_stub_return;
}


/**
 * g_timeout_add_stub:
 *
 * Stub for g_timeout_add().
 */
guint
g_timeout_add_stub(guint       interval,
                   GSourceFunc function,
                   gpointer    data)
{
  g_timeout_add_stub_called   = TRUE;
  g_timeout_add_stub_interval = interval;

  return 0;
}


/**
 * g_key_file_load_from_file_stub:
 *
 * Stub for g_key_file_load_from_file().
 */
gboolean
g_key_file_load_from_file_stub(GKeyFile       *key_file,
                               const gchar    *file,
                               GKeyFileFlags   flags,
                               GError        **error)
{
  if(error != NULL)
  {
    *error = g_key_file_load_from_file_ctrl.error;
  }

  return g_key_file_load_from_file_ctrl.retval;
}


/**
 * g_key_file_get_integer_stub:
 *
 * Stub for g_key_file_get_integer().
 */
gint
g_key_file_get_integer_stub(GKeyFile     *key_file,
                            const gchar  *group_name,
                            const gchar  *key,
                            GError      **error)
{
  if(error != NULL)
  {
    *error = g_key_file_get_integer_ctrl.error;
  }

  return g_key_file_get_integer_ctrl.retval;
}


/**
 * g_key_file_get_string_list_stub:
 *
 * Stub for g_key_file_get_string_list().
 */
gchar**
g_key_file_get_string_list_stub(GKeyFile     *key_file,
                                const gchar  *group_name,
                                const gchar  *key,
                                gsize        *length,
                                GError      **error)
{
  if(error != NULL)
  {
    *error = g_key_file_get_string_list_ctrl.error;
  }

  return g_key_file_get_string_list_ctrl.retval;
}


/**
 * g_main_loop_new_stub:
 *
 * Stub for g_main_loop_new().
 */
GMainLoop*
g_main_loop_new_stub (GMainContext *context,
                 gboolean is_running)
{
  g_main_loop_new_called = TRUE;
  return g_main_loop_new_return;
}


/**
 * g_main_loop_unref_stub:
 *
 * Stub for g_main_loop_unref().
 */
void
g_main_loop_unref_stub (GMainLoop *loop)
{
  g_main_loop_unref_called = TRUE;
}


/**
 * g_object_unref_stub:
 *
 * Stub for g_object_unref().
 */
void g_object_unref_stub (gpointer object)
{
  g_object_unref_called = TRUE;
}


/**
 * g_free_stub:
 *
 * Stub for g_free().
 */
void g_free_stub()
{
  g_free_called = TRUE;
}


/**
 * g_key_file_new_stub:
 *
 * Stub for g_key_file_new().
 */
GKeyFile* g_key_file_new_stub (void)
{
  return NULL;
}


/**
 * g_key_file_free_stub:
 *
 * Stub for g_key_file_free().
 */
void g_key_file_free_stub (GKeyFile *key_file)
{
}


/**
 * g_dbus_connection_set_exit_on_close_stub:
 *
 * Stub for g_dbus_connection_set_exit_on_close().
 */
void g_dbus_connection_set_exit_on_close_stub (GDBusConnection *connection,
                                               gboolean exit_on_close)
{
  g_dbus_connection_set_exit_on_close_called = TRUE;
}


/**
 * g_type_init_stub:
 *
 * Stub for g_type_init().
 */
void g_type_init_stub (void)
{
}


/**
 * g_unix_signal_add_stub:
 *
 * Stub for g_unix_signal_add().
 */
guint g_unix_signal_add_stub (gint signum,
                              GSourceFunc handler,
                              gpointer user_data)
{
  return 0;
}


/**
 * g_slist_free_full_stub:
 *
 * Stub for g_slist_free_full().
 */
void g_slist_free_full_stub (GSList *list, GDestroyNotify free_func)
{
  g_slist_free_full_called = TRUE;
}


/**
 * g_hash_table_destroy_stub:
 *
 * Stub for g_hash_table_destroy_stub().
 */
void g_hash_table_destroy_stub (GHashTable *hash_table)
{
  g_hash_table_destroy_called = TRUE;
}


/**
 * g_hash_table_new_full_stub:
 *
 * Stub for g_hash_table_new_full().
 */
GHashTable *g_hash_table_new_full_stub (GHashFunc hash_func,
                                        GEqualFunc key_equal_func,
                                        GDestroyNotify key_destroy_func,
                                        GDestroyNotify value_destroy_func)
{
  g_hash_table_new_full_called = TRUE;
  return g_hash_table_new_full_return;
}


/**
 * g_hash_table_insert_stub:
 *
 * Stub for g_hash_table_insert().
 */
gboolean g_hash_table_insert_stub (GHashTable *hash_table,
                                   gpointer key,
                                   gpointer value)
{
  g_hash_table_insert_value = value;
  g_hash_table_insert_called = TRUE;
  return g_hash_table_insert_return;
}


/**
 * g_hash_table_lookup_stub:
 *
 * Stub for g_hash_table_lookup().
 */
gpointer g_hash_table_lookup_stub (GHashTable *hash_table, gconstpointer key)
{
  g_hash_table_lookup_called = TRUE;
  return g_hash_table_lookup_return;
}


/**
 * g_hash_table_remove_stub:
 *
 * Stub for g_hash_table_remove().
 */
gboolean g_hash_table_remove_stub (GHashTable *hash_table, gconstpointer key)
{
  g_hash_table_remove_called = TRUE;
  return g_hash_table_remove_return;
}


void g_list_foreach_stub (GList *list, GFunc func, gpointer user_data)
{
  if(user_data != NULL)
  {
    g_list_foreach_user_data = *((guint*)(user_data));
  }
  g_list_foreach_called = TRUE;
}


const gchar* g_dbus_method_invocation_get_sender_stub (GDBusMethodInvocation *invocation)
{
  return g_dbus_method_invocation_get_sender_return;
}


gpointer g_object_ref_stub (gpointer object)
{
  return object;
}


void g_bus_unwatch_name_stub (guint watcher_id)
{
  g_bus_unwatch_name_called = TRUE;
}


void g_list_free_full_stub (GList *list, GDestroyNotify free_func)
{
}

GList* g_list_prepend_stub (GList *list, gpointer data)
{
  g_list_prepend_data = data;
  return NULL;
}

guint g_bus_watch_name_on_connection_stub (GDBusConnection *connection,
                                           const gchar *name,
                                           GBusNameWatcherFlags flags,
                                           GBusNameAppearedCallback name_appeared_handler,
                                           GBusNameVanishedCallback name_vanished_handler,
                                           gpointer user_data,
                                           GDestroyNotify user_data_free_func)
{
  g_bus_watch_name_on_connection_called = TRUE;
  return g_bus_watch_name_on_connection_return;
}


GVariant* g_variant_new_stub (const gchar *format_string, ...)
{

}


void g_variant_get_stub (GVariant *value, const gchar *format_string, ...)
{

}


gint g_snprintf_stub (gchar *string, gulong n, gchar const *format, ...)
{

}


void g_variant_unref_stub (GVariant *value)
{

}


GList* g_list_remove_stub (GList *list, gconstpointer data)
{
  g_list_remove_called = TRUE;
}


guint g_list_length_stub (GList *list)
{
  return g_list_length_return;
}


GCancellable* g_cancellable_new_stub (void)
{
  return g_cancellable_new_return;
}


void g_cancellable_cancel_stub (GCancellable *cancellable)
{
  g_cancellable_cancel_called = TRUE;
}


gboolean g_module_supported (void)
{
  return g_module_supported_return;
}


GModule* g_module_open_stub (const gchar *file_name, GModuleFlags flags)
{
  return g_module_open_return;
}

gboolean g_module_close_stub (GModule *module)
{
  return g_module_close_return;
}

gboolean g_module_symbol_stub (GModule *module, const gchar *symbol_name, gpointer *symbol)
{
  int count = sizeof(g_module_symbol_call_table)/sizeof(g_module_symbol_call_table[0]);
  int i = 0;
  gboolean retval = FALSE;

  for(i=0;i<count;++i)
  {
    if(g_strcmp0(g_module_symbol_call_table[i].symbol_name, symbol_name) == 0)
    {
      if(symbol != NULL)
      {
        *symbol = g_module_symbol_call_table[i].symbol;
      }
      retval = g_module_symbol_call_table[i].retval;
      break;
    }
  }

  return retval;
}

gboolean g_module_symbol_set_return(const gchar* symbol_name, gpointer symbol, gboolean retval)
{
  int count = sizeof(g_module_symbol_call_table)/sizeof(g_module_symbol_call_table[0]);
  int i = 0;
  gboolean found = FALSE;

  for(i=0;i<count;++i)
  {
    if(g_strcmp0(g_module_symbol_call_table[i].symbol_name, symbol_name) == 0)
    {
      g_module_symbol_call_table[i].symbol = symbol;
      g_module_symbol_call_table[i].retval = retval;
      found = TRUE;
      break;
    }
  }
  return found;
}


void g_dbus_interface_skeleton_flush_stub (GDBusInterfaceSkeleton *interface_)
{

}
