/*******************************************************************************
 *
 * Copyright (C) 2017 Continental Automotive Systems, Inc.
 *
 * Author: Liviu.Ciocanta@continental-corporation.com
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 *******************************************************************************/

#include "nsm-lc-client-dbus_stub.h"
#include "NodeStateTypes.h"
#include <glib.h>

NsmErrorStatus_e  nsm_lc_client_dbus_export_if_return   = NsmErrorStatus_NotSet;
gboolean          nsm_lc_client_dbus_send_signal_called = TRUE;
NsmErrorStatus_e  nsm_lc_client_dbus_send_signal_return = NsmErrorStatus_NotSet;
gboolean          nsm_lc_client_dbus_init_called        = TRUE;
NsmErrorStatus_e  nsm_lc_client_dbus_init_return        = NsmErrorStatus_NotSet;

/**
 * nsm_lc_client_dbus_export_if_stub:
 *
 * Stub for nsm_lc_client_dbus_export_if().
 */
NsmErrorStatus_e nsm_lc_client_dbus_export_if_stub(GDBusConnection *conn)
{
   return nsm_lc_client_dbus_export_if_return;
}


/**
 * nsm_lc_client_dbus_send_signal_stub:
 *
 * Stub for nsm_lc_client_dbus_send_signal().
 */
NsmErrorStatus_e nsm_lc_client_dbus_send_signal_stub(const gchar *client_path, const guint  mode)
{
  nsm_lc_client_dbus_send_signal_called = TRUE;
  return nsm_lc_client_dbus_send_signal_return;
}


/**
 * nsm_lc_client_dbus_init_stub:
 *
 * Stub for nsm_lc_client_dbus_init().
 */
NsmErrorStatus_e nsm_lc_client_dbus_init_stub(void)
{
  nsm_lc_client_dbus_init_called = TRUE;
  return nsm_lc_client_dbus_init_return;
}
