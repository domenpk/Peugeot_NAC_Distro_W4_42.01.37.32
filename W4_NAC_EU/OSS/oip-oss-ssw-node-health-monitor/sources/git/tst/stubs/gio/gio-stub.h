/* NHM - NodeHealthMonitor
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
extern gboolean                               g_source_remove_stub_return;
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


#endif /* GIO_STUB_H */
