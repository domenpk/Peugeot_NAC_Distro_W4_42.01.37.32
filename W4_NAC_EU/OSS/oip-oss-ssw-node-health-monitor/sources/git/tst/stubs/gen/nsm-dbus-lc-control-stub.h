/* NHM - NodeHealthMonitor
 *
 * Definition of stubs for nsm-dbus-lc-control
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef NSM_DBUS_LC_CONTROL_STUB_H
#define NSM_DBUS_LC_CONTROL_STUB_H

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                                           */
#include <gio/gio.h>                          /* gdbus           */
#include <glib.h>                             /* gtypes          */

/* Generated header files                                        */
#include "../../../gen/nsm-dbus-lc-control.h" /* original header */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

/**
 * NsmDbusLcControlCallRequestNodeRestartFinishCall:
 * @error:         Error to store in callers out parameter.
 * @out_ErrorCode: Error code (from NSM).
 * @retval:        Return value of function.
 *
 * The structure is used to control the output of the
 * nsm_dbus_lc_control_call_request_node_restart_finish_stub().
 */
typedef struct
{
  gint      out_ErrorCode;
  GError   *error;
  gboolean  retval;
} NsmDbusLcControlCallRequestNodeRestartFinishCall;

extern gboolean nsm_dbus_lc_control_proxy_new_sync_stub_set_error;
extern gboolean nsm_dbus_lc_control_call_set_app_health_status_sync_stub_set_error;
extern gboolean nsm_dbus_lc_control_call_request_node_restart_sync_stub_set_error;
extern gint     nsm_dbus_lc_control_call_request_node_restart_sync_stub_out_ErrorCode;
extern NsmDbusLcControlCallRequestNodeRestartFinishCall nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

NsmDbusLcControl* nsm_dbus_lc_control_proxy_new_sync_stub                 (GDBusConnection  *connection,
                                                                           GDBusProxyFlags   flags,
                                                                           const gchar      *name,
                                                                           const gchar      *object_path,
                                                                           GCancellable     *cancellable,
                                                                           GError          **error);



gboolean          nsm_dbus_lc_control_call_set_app_health_status_sync_stub(NsmDbusLcControl *proxy,
                                                                           const gchar      *arg_AppName,
                                                                           gboolean          arg_AppRunning,
                                                                           gint             *out_ErrorCode,
                                                                           GCancellable     *cancellable,
                                                                           GError          **error);


gboolean          nsm_dbus_lc_control_call_request_node_restart_sync_stub (NsmDbusLcControl  *proxy,
                                                                           gint               arg_RestartReason,
                                                                           guint              arg_RestartType,
                                                                           gint              *out_ErrorCode,
                                                                           GCancellable      *cancellable,
                                                                           GError           **error);

void              nsm_dbus_lc_control_call_request_node_restart_stub      (NsmDbusLcControl   *proxy,
                                                                           gint                arg_RestartReason,
                                                                           guint               arg_RestartType,
                                                                           GCancellable       *cancellable,
                                                                           GAsyncReadyCallback callback,
                                                                           gpointer            user_data);

gboolean          nsm_dbus_lc_control_call_request_node_restart_finish_stub(NsmDbusLcControl  *proxy,
                                                                            gint              *out_ErrorCode,
                                                                            GAsyncResult      *res,
                                                                            GError           **error);

void              nsm_dbus_lc_control_call_set_app_health_status_stub      (NsmDbusLcControl    *proxy,
                                                                            const gchar         *arg_AppName,
                                                                            gboolean             arg_AppRunning,
                                                                            GCancellable        *cancellable,
                                                                            GAsyncReadyCallback  callback,
                                                                            gpointer             user_data);

#endif /* NSM_DBUS_LC_CONTROL_STUB_H */
