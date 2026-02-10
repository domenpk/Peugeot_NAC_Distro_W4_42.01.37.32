/* NHM - NodeHealthMonitor
 *
 * Definition of stubs for nsm-dbus-consumer
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef NSM_DBUS_CONSUMER_STUB_H
#define NSM_DBUS_CONSUMER_STUB_H

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                                         */
#include <gio/gio.h>                        /* gdbus           */
#include <glib.h>                           /* gtypes          */

/* Generated header files                                      */
#include "../../../gen/nsm-dbus-consumer.h" /* original header */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

/**
 * NsmDbusConsumerCallUnRegisterShutdownClientSyncStubCtrl:
 * @error:         Error to store in callers out parameter.
 * @out_ErrorCode: Error code (from NSM).
 * @retval:        Return value of function.
 *
 * The structure is used to control the output of the 
 * nsm_dbus_consumer_call_un_register_shutdown_client_stub().
 */
typedef struct
{
  GError   *error;
  gint      out_ErrorCode;
  gboolean  retval;
} NsmDbusConsumerCallUnRegisterShutdownClientSyncStubCtrl;


extern gboolean nsm_dbus_consumer_proxy_new_sync_stub_set_error;
extern gboolean nsm_dbus_consumer_call_register_shutdown_client_sync_stub_set_error;
extern gint     nsm_dbus_consumer_call_register_shutdown_client_sync_stub_out_ErrorCode;
extern NsmDbusConsumerCallUnRegisterShutdownClientSyncStubCtrl nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

NsmDbusConsumer* nsm_dbus_consumer_proxy_new_sync_stub            (GDBusConnection  *connection,
                                                                   GDBusProxyFlags   flags,
                                                                   const gchar      *name,
                                                                   const gchar      *object_path,
                                                                   GCancellable     *cancellable,
                                                                   GError          **error);

gboolean nsm_dbus_consumer_call_register_shutdown_client_sync_stub(NsmDbusConsumer  *proxy,
                                                                   const gchar      *arg_BusName,
                                                                   const gchar      *arg_ObjName,
                                                                   guint             arg_ShutdownMode,
                                                                   guint             arg_TimeoutMs,
                                                                   gint             *out_ErrorCode,
                                                                   GCancellable     *cancellable,
                                                                   GError          **error);

gboolean nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub(NsmDbusConsumer *proxy,
                                                                      const gchar *arg_BusName,
                                                                      const gchar *arg_ObjName,
                                                                      guint arg_ShutdownMode,
                                                                      gint *out_ErrorCode,
                                                                      GCancellable *cancellable,
                                                                      GError **error);
#endif /* NSM_DBUS_CONSUMER_STUB_H */
