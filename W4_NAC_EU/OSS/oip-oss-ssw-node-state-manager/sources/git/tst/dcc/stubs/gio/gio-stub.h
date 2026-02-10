/* NSM - NodeStateManager
 *
 * Definition of stubs for gio and glib
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef GIO_STUB_H
#define GIO_STUB_H

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                             */
#include <gio/gio.h> /* Include header of real gio */
#include <glib.h>    /* gtypes                     */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/


/**
 * GDbusConnectionCallSyncCall:
 * @rval:  Value returned by function call.
 * @error: Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_dbus_connection_call_sync_stub().
 */
typedef struct
{
  GVariant *rval;
  GError   *error;
} GDbusConnectionCallSyncCall;


/**
 * GDbusConnectionCallSyncStubCtrl:
 * @count: Increased with every call to g_dbus_connection_call_sync_stub().
 *         It is used to address the correct item in the @calls array and
 *         return predictable values from it in a sequence with multiple
 *         calls. Tester should set @count to '0', before call chain starts.
 * @calls: Pointer to an array of %GDbusConnectionCallSyncCall structures,
 *         which include information to control the related function call.
 *
 * The structure is used to control the output of multiple different calls
 * to g_dbus_connection_call_sync_stub().
 */
typedef struct
{
  guint                        count;
  GDbusConnectionCallSyncCall *calls;
} GDbusConnectionCallSyncStubCtrl;


/**
 * GDbusConnectionCallFinishCall:
 * @rval:  Value returned by function call.
 * @error: Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_dbus_connection_call_finish_stub().
 */
typedef struct
{
  GVariant *retval;
  GError   *out_error;
} GDbusConnectionCallFinishCall;


/**
 * GDbusConnectionCallFinishStubCtrl:
 * @count: Increased with every call to g_dbus_connection_call_finish_stub().
 *         It is used to address the correct item in the @calls array and
 *         return predictable values from it in a sequence with multiple
 *         calls. Tester should set @count to '0', before call chain starts.
 * @calls: Pointer to an array of %GDbusConnectionCallFinishCall structures,
 *         which include information to control the related function call.
 *
 * The structure is used to control the output of multiple different calls
 * to g_dbus_connection_call_finish_stub().
 */
typedef struct
{
  guint                          count;
  GDbusConnectionCallFinishCall *calls;
} GDbusConnectionCallFinishStubCtrl;


/**
 * GBusGetFinishCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_bus_get_finish_stub().
 */
typedef struct
{
  GError          *error;
  GDBusConnection *retval;
} GBusGetFinishCall;


/**
 * GBusGetFinishStubCtrl:
 * @count: Increased with every call to g_bus_get_finish_stub().
 *         It is used to address the correct item in the @calls array and
 *         return predictable values from it in a sequence with multiple
 *         calls. Tester should set @count to '0', before call chain starts.
 * @calls: Pointer to an array of %GDbusConnectionCallFinishCall structures,
 *         which include information to control the related function call.
 *
 * The structure is used to control the output of multiple different calls
 * to g_bus_get_finish_stub().
 */
typedef struct
{
  guint              idx;
  GBusGetFinishCall *call;
} GBusGetFinishStubCtrl;


/**
 * GSpawnAsyncStubCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_spawn_async_stub().
 */
typedef struct
{
  gboolean  retval;
  GError   *error;
} GSpawnAsyncStubCall;


/**
 * GFileReadLinkStubCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_read_link_stub().
 */
typedef struct
{
  gchar  *retval;
  GError *error;
} GFileReadLinkStubCall;


/**
 * GDirOpenStubCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_dir_open().
 */
typedef struct
{
  GDir   *retval;
  GError *error;
} GDirOpenStubCall;


/**
 * GDirReadNameStubCall:
 * @retval: Value returned by function call.
 *
 * The structure is used to control the output of
 * g_dir_read_name_stub().
 */
typedef struct
{
  const gchar *retval;
} GDirReadNameStubCall;


/**
 * GDirReadNameStubCtrl:
 * @idx:   Increased with every call to g_dir_read_name_stub().
 *         It is used to address the correct item in the @call array and
 *         return predictable values from it in a sequence with multiple
 *         calls. Tester should set @idx to '0', before call chain starts.
 * @call:  Pointer to an array of %GDirReadNameStubCall structures,
 *         which include information to control the related function call.
 *
 * The structure is used to control the output of multiple different calls
 * to g_dir_read_name_stub().
 */
typedef struct
{
  guint                 idx;
  GDirReadNameStubCall *call;
} GDirReadNameStubCtrl;


/**
 * GDbusConnectionNewForAddressFinishCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_dbus_connection_new_for_address_finish_stub().
 */
typedef struct
{
  GError          *error;
  GDBusConnection *retval;
} GDbusConnectionNewForAddressFinishCall;


/**
 * GKeyFileLoadFromFileCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_key_load_from_file_stub().
 */
typedef struct
{
  gboolean  retval;
  GError   *error;
} GKeyFileLoadFromFileCall;


/**
 * GKeyFileGetIntegerCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_key_file_get_integer_stub().
 */
typedef struct
{
  GError *error;
  gint    retval;
} GKeyFileGetIntegerCall;


/**
 * GKeyFileGetStringListCall:
 * @retval: Value returned by function call.
 * @error:  Error to store in callers out parameter.
 *
 * The structure is used to control the output of
 * g_key_file_get_string_list_stub().
 */
typedef struct
{
  gchar **retval;
  GError *error;
} GKeyFileGetStringListCall;


/**
 * GKeyFileGetStringListCall:
 * @symbol_name: The symbol name to be loaded.
 * @symbol     : The symbol value to be loaded.
 * @retval: Value returned by function call.
 *
 * The structure is used to control the output of
 * g_module_symbol_stub().
 */
typedef struct
{
  gchar*   symbol_name;
  gpointer symbol;
  gboolean retval;
} GModuleSymbolCall;

/*******************************************************************************
*
* Exported variables
*
*******************************************************************************/

extern gboolean                               g_main_loop_quit_stub_called;
extern gboolean                               g_bus_get_sync_set_error;
extern guint                                  g_timeout_add_seconds_called_interval;
extern gboolean                               g_timeout_add_seconds_called;
extern gboolean                               g_dbus_interface_skeleton_export_stub_set_error;
extern gboolean                               g_dbus_connection_new_for_address_sync_stub_set_error;
extern gboolean                               g_dbus_connection_call_sync_stub_set_error;
extern GDbusConnectionCallSyncStubCtrl        g_dbus_connection_call_sync_stub_control;
extern const gchar                           *g_getenv_stub_return;
extern gboolean                               g_timeout_add_stub_called;
extern guint                                  g_timeout_add_stub_interval;
extern GDbusConnectionCallFinishStubCtrl      g_dbus_connection_call_finish_stub_ctrl;
extern gboolean                               g_dbus_connection_call_stub_called;
extern GBusGetFinishStubCtrl                  g_bus_get_finish_stub_ctrl;
extern gboolean                               g_source_remove_return;
extern gboolean                               g_source_remove_called;
extern gboolean                               g_dbus_connection_new_for_address_stub_called;
extern GSpawnAsyncStubCall                    g_spawn_async_stub_ctrl;
extern GFileReadLinkStubCall                  g_file_read_link_stub_ctrl;
extern GDirOpenStubCall                       g_dir_open_stub_ctrl;
extern GDirReadNameStubCtrl                   g_dir_read_name_stub_ctrl;
extern gboolean                               g_file_test_stub_return;
extern GDbusConnectionNewForAddressFinishCall g_dbus_connection_new_for_address_finish_ctrl;
extern GKeyFileLoadFromFileCall               g_key_file_load_from_file_ctrl;
extern GKeyFileGetIntegerCall                 g_key_file_get_integer_ctrl;
extern GKeyFileGetStringListCall              g_key_file_get_string_list_ctrl;
extern GMainLoop*                             g_main_loop_new_return;
extern gboolean                               g_main_loop_new_called;
extern gboolean                               g_free_called;
extern gboolean                               g_dbus_connection_set_exit_on_close_called;
extern gboolean                               g_bus_unown_name_called;
extern gboolean                               g_object_unref_called;
extern gboolean                               g_main_loop_unref_called;
extern gboolean                               g_slist_free_full_called;
extern gboolean                               g_signal_connect_data_called;
extern gboolean                               g_hash_table_destroy_called;
extern gboolean                               g_hash_table_new_full_called;
extern GHashTable                            *g_hash_table_new_full_return;
extern gboolean                               g_hash_table_insert_called;
extern gpointer                               g_hash_table_insert_value;
extern gboolean                               g_hash_table_insert_return;
extern gboolean                               g_hash_table_lookup_called;
extern gpointer                               g_hash_table_lookup_return;
extern gboolean                               g_hash_table_remove_called;
extern gboolean                               g_hash_table_remove_return;
extern guint                                  g_list_foreach_user_data;
extern gboolean                               g_list_foreach_called;
extern gchar*                                 g_dbus_method_invocation_get_sender_return;
extern gboolean                               g_bus_unwatch_name_called;
extern gpointer                               g_list_prepend_data;
extern gboolean                               g_bus_watch_name_on_connection_called;
extern guint                                  g_bus_watch_name_on_connection_return;
extern gboolean                               g_dbus_connection_call_sync_set_error;
extern GVariant*                              g_dbus_connection_call_sync_return;
extern gboolean                               g_list_remove_called;
extern guint                                  g_list_length_return;
extern GCancellable*                          g_cancellable_new_return;
extern gboolean                               g_cancellable_cancel_called;
extern gboolean                               g_module_supported_return;
extern GModule*                               g_module_open_return;
extern gboolean                               g_module_symbol_return;
extern gboolean                               g_module_close_return;

/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/* File and folder reading */
gboolean          g_file_test_stub                      (const gchar             *filename,
                                                         GFileTest                test);
gchar            *g_file_read_link_stub                 (const gchar             *filename,
                                                         GError                 **error);
GDir             *g_dir_open_stub                       (const gchar             *path,
                                                         guint                    flags,
                                                         GError                 **error);
const gchar      *g_dir_read_name_stub                  (GDir                    *dir);
void              g_dir_close_stub                      (GDir                    *dir);

/* Mainloop handling */
void              g_main_loop_run_stub                  (GMainLoop               *loop);
void              g_main_loop_quit_stub                 (GMainLoop               *loop);

/* Dbus handling */
void              g_bus_get_stub                        (GBusType                 bus_type,
                                                         GCancellable            *cancellable,
                                                         GAsyncReadyCallback      callback,
                                                         gpointer                 user_data);
GDBusConnection  *g_bus_get_finish_stub                 (GAsyncResult            *res,
                                                         GError                 **error);

GDBusConnection  *g_dbus_connection_new_for_address_finish_stub(GAsyncResult           *res,
                                                                GError                **error);

GDBusConnection  *g_bus_get_sync_stub                   (GBusType                 bus_type,
                                                         GCancellable            *cancellable,
                                                         GError                 **error);
const gchar      *g_dbus_connection_get_unique_name_stub(GDBusConnection         *connection);
guint             g_bus_own_name_stub                   (GBusType                 bus_type,
                                                         const gchar             *name,
                                                         GBusNameOwnerFlags       flags,
                                                         GBusAcquiredCallback     bus_acquired_handler,
                                                         GBusNameAcquiredCallback name_acquired_handler,
                                                         GBusNameLostCallback     name_lost_handler,
                                                         gpointer                 user_data,
                                                         GDestroyNotify           user_data_free_func);

void              g_bus_unown_name_stub (guint owner_id);


gboolean          g_dbus_interface_skeleton_export_stub (GDBusInterfaceSkeleton  *interface_,
                                                         GDBusConnection         *connection,
                                                         const gchar             *object_path,
                                                         GError                 **error);

void             g_dbus_connection_new_for_address_stub     (const gchar            *address,
                                                             GDBusConnectionFlags    flags,
                                                             GDBusAuthObserver      *observer,
                                                             GCancellable           *cancellable,
                                                             GAsyncReadyCallback     callback,
                                                             gpointer                user_data);
GDBusConnection *g_dbus_connection_new_for_address_sync_stub(const gchar            *address,
                                                             GDBusConnectionFlags    flags,
                                                             GDBusAuthObserver      *observer,
                                                             GCancellable           *cancellable,
                                                             GError                **error);

GVariant        *g_dbus_connection_call_sync_stub           (GDBusConnection    *connection,
                                                             const gchar        *bus_name,
                                                             const gchar        *object_path,
                                                             const gchar        *interface_name,
                                                             const gchar        *method_name,
                                                             GVariant           *parameters,
                                                             const GVariantType *reply_type,
                                                             GDBusCallFlags      flags,
                                                             gint                timeout_msec,
                                                             GCancellable       *cancellable,
                                                             GError            **error);
void           g_dbus_connection_call_stub                  (GDBusConnection    *connection,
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
                                                             gpointer            user_data);
GVariant        *g_dbus_connection_call_finish_stub         (GDBusConnection    *connection,
                                                             GAsyncResult       *res,
                                                             GError            **error);
guint            g_dbus_connection_signal_subscribe_stub    (GDBusConnection     *connection,
                                                             const gchar         *sender,
                                                             const gchar         *interface_name,
                                                             const gchar         *member,
                                                             const gchar         *object_path,
                                                             const gchar         *arg0,
                                                             GDBusSignalFlags     flags,
                                                             GDBusSignalCallback  callback,
                                                             gpointer             user_data,
                                                             GDestroyNotify       user_data_free_func);
void             g_dbus_connection_signal_unsubscribe_stub  (GDBusConnection     *connection,
                                                             guint                subscription_id);
GVariant        *g_dbus_connection_call_sync_stub           (GDBusConnection    *connection,
                                                             const gchar        *bus_name,
                                                             const gchar        *object_path,
                                                             const gchar        *interface_name,
                                                             const gchar        *method_name,
                                                             GVariant           *parameters,
                                                             const GVariantType *reply_type,
                                                             GDBusCallFlags      flags,
                                                             gint                timeout_msec,
                                                             GCancellable       *cancellable,
                                                             GError            **error);

/* Timer and signals */
gboolean          g_source_remove_stub                  (guint                    tag);
guint             g_timeout_add_seconds_stub            (guint                    interval,
                                                         GSourceFunc              function,
                                                         gpointer                 data);
guint             g_timeout_add_stub                    (guint                    interval,
                                                         GSourceFunc              function,
                                                         gpointer                 data);

gulong            g_signal_connect_data_stub            (gpointer                 instance,
                                                         const gchar             *detailed_signal,
                                                         GCallback                c_handler,
                                                         gpointer                 data,
                                                         GClosureNotify           destroy_data,
                                                         GConnectFlags            connect_flags);

/* Process handling */
guint             g_child_watch_add_stub                (GPid                     pid,
                                                         GChildWatchFunc          function,
                                                         gpointer                 data);
void              g_spawn_close_pid_stub                (GPid                     pid);
gboolean          g_spawn_sync_stub                     (const gchar             *working_directory,
                                                         gchar                  **argv,
                                                         gchar                  **envp,
                                                         GSpawnFlags              flags,
                                                         GSpawnChildSetupFunc     child_setup,
                                                         gpointer                 user_data,
                                                         gchar                  **standard_output,
                                                         gchar                  **standard_error,
                                                         gint                    *exit_status,
                                                         GError                 **error);
gboolean          g_spawn_async_stub                    (const gchar             *working_directory,
                                                         gchar                  **argv,
                                                         gchar                  **envp,
                                                         GSpawnFlags              flags,
                                                         GSpawnChildSetupFunc     child_setup,
                                                         gpointer                 user_data,
                                                         GPid                    *child_pid,
                                                         GError                 **error);

/* environment */
const gchar      *g_getenv_stub                         (const gchar *variable);

/* key files */
gboolean  g_key_file_load_from_file_stub (GKeyFile             *key_file,
                                          const gchar          *file,
                                          GKeyFileFlags         flags,
                                          GError              **error);
gint      g_key_file_get_integer_stub    (GKeyFile             *key_file,
                                          const gchar          *group_name,
                                          const gchar          *key,
                                          GError              **error);
gchar   **g_key_file_get_string_list_stub(GKeyFile             *key_file,
                                          const gchar          *group_name,
                                          const gchar          *key,
                                          gsize                *length,
                                          GError              **error);

GMainLoop*  g_main_loop_new_stub   (GMainContext *context, gboolean is_running);
void        g_main_loop_unref_stub (GMainLoop *loop);
GKeyFile*   g_key_file_new_stub    (void);
void        g_key_file_free_stub   (GKeyFile *key_file);
void        g_dbus_connection_set_exit_on_close_stub (GDBusConnection *connection, gboolean exit_on_close);
void        g_type_init_stub (void);
guint       g_unix_signal_add_stub (gint signum, GSourceFunc handler, gpointer user_data);
void        g_slist_free_full_stub (GSList *list, GDestroyNotify free_func);
void        g_hash_table_destroy_stub (GHashTable *hash_table);
GHashTable* g_hash_table_new_full_stub (GHashFunc hash_func,
                                        GEqualFunc key_equal_func,
                                        GDestroyNotify key_destroy_func,
                                        GDestroyNotify value_destroy_func);
gboolean g_hash_table_insert_stub (GHashTable *hash_table,
                                   gpointer key,
                                   gpointer value);
gpointer g_hash_table_lookup_stub (GHashTable *hash_table, gconstpointer key);
gboolean g_hash_table_remove_stub (GHashTable *hash_table, gconstpointer key);
void     g_list_foreach_stub (GList *list, GFunc func, gpointer user_data);
const gchar* g_dbus_method_invocation_get_sender_stub (GDBusMethodInvocation *invocation);
gpointer g_object_ref_stub (gpointer object);
void g_bus_unwatch_name_stub (guint watcher_id);
void g_list_free_full_stub (GList *list, GDestroyNotify free_func);
GList* g_list_prepend_stub (GList *list, gpointer data);
guint g_bus_watch_name_on_connection_stub (GDBusConnection *connection,
                                           const gchar *name,
                                           GBusNameWatcherFlags flags,
                                           GBusNameAppearedCallback name_appeared_handler,
                                           GBusNameVanishedCallback name_vanished_handler,
                                           gpointer user_data,
                                           GDestroyNotify user_data_free_func);
GVariant* g_variant_new_stub (const gchar *format_string, ...);
void g_variant_get_stub (GVariant *value, const gchar *format_string, ...);
gint g_snprintf_stub (gchar *string, gulong n, gchar const *format, ...);
void g_variant_unref_stub (GVariant *value);
GList* g_list_remove_stub (GList *list, gconstpointer data);
guint g_list_length_stub (GList *list);
GCancellable* g_cancellable_new_stub (void);
void g_cancellable_cancel_stub (GCancellable *cancellable);
GModule * g_module_open_stub (const gchar *file_name, GModuleFlags flags);
gboolean g_module_symbol_stub (GModule *module, const gchar *symbol_name, gpointer *symbol);
gboolean g_module_symbol_set_return(const gchar* symbol_name, gpointer symbol, gboolean retval);
void g_dbus_interface_skeleton_flush_stub (GDBusInterfaceSkeleton *interface_);

#endif /* GIO_STUB_H */
