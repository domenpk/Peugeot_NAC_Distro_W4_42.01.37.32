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

#include "nsm-lc-client-old-dbus_stub.h"
#include "NodeStateTypes.h"

gboolean          nsm_lc_client_old_dbus_setup_callbacks_called = FALSE;
gboolean          nsm_lc_client_dbus_old_init_called            = TRUE;
NsmErrorStatus_e  nsm_lc_client_dbus_old_init_return            = NsmErrorStatus_NotSet;
gboolean          nsm_lc_client_old_dbus_call_called            = TRUE;
NsmErrorStatus_e  nsm_lc_client_old_dbus_call_return            = NsmErrorStatus_NotSet;

/**
 * nsm_lc_client_old_dbus_setup_callbacks_stub:
 *
 * Stub for nsm_lc_client_old_dbus_setup_callbacks().
 */
NsmErrorStatus_e nsm_lc_client_old_dbus_setup_callbacks_stub(GDBusConnection   *conn,
                                       NodeStateConsumer *consumer_obj)
{
  nsm_lc_client_old_dbus_setup_callbacks_called = TRUE;
  return NsmErrorStatus_Ok;
}

/**
 * nsm_lc_client_dbus_old_init_stub:
 *
 * Stub for nsm_lc_client_dbus_old_init().
 */
NsmErrorStatus_e nsm_lc_client_dbus_old_init_stub(void)
{
  nsm_lc_client_dbus_old_init_called = TRUE;
  return nsm_lc_client_dbus_old_init_return;
}

NsmErrorStatus_e nsm_lc_client_old_dbus_call_stub(const gchar *client_id, const guint  timeout, const guint  mode)
{
  nsm_lc_client_old_dbus_call_called = TRUE;
  return nsm_lc_client_old_dbus_call_return;

}
