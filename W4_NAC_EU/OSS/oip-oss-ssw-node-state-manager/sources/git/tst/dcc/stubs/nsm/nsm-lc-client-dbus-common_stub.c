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

#include "nsm-lc-client-dbus-common_stub.h"
#include "NodeStateTypes.h"
#include <glib.h>

gboolean          nsm_lc_client_dbus_common_init_called             = FALSE;
NsmErrorStatus_e  nsm_lc_client_dbus_common_init_return             = NsmErrorStatus_NotSet;
gboolean          nsm_lc_client_dbus_common_remove_bus_watch_called = FALSE;
NsmErrorStatus_e  nsm_lc_client_dbus_common_remove_bus_watch_return = NsmErrorStatus_NotSet;
gboolean          nsm_lc_client_dbus_common_get_app_called          = FALSE;
gchar*            nsm_lc_client_dbus_common_get_app_return          = NULL;
gboolean          nsm_lc_dbus_client_common_add_bus_watch_called    = FALSE;
NsmErrorStatus_e  nsm_lc_dbus_client_common_add_bus_watch_return    = NsmErrorStatus_NotSet;

/**
 * nsm_lc_client_dbus_common_init_stub:
 *
 * Stub for nsm_lc_client_dbus_common_init().
 */
NsmErrorStatus_e nsm_lc_client_dbus_common_init_stub(void)
{
  nsm_lc_client_dbus_common_init_called = TRUE;
  return nsm_lc_client_dbus_common_init_return;
}


/**
 * nsm_lc_client_dbus_common_remove_bus_watch_stub:
 *
 * Stub for nsm_lc_client_dbus_common_remove_bus_watch().
 */
NsmErrorStatus_e nsm_lc_client_dbus_common_remove_bus_watch_stub(const gpointer watch_id)
{
  nsm_lc_client_dbus_common_remove_bus_watch_called = TRUE;
  return nsm_lc_client_dbus_common_remove_bus_watch_return;
}


/**
 * nsm_lc_client_dbus_common_get_app_stub:
 *
 * Stub for nsm_lc_client_dbus_common_get_app().
 */
gchar* nsm_lc_client_dbus_common_get_app_stub(GDBusConnection *conn,const gchar *bus_name)
{
  nsm_lc_client_dbus_common_get_app_called = TRUE;
  return nsm_lc_client_dbus_common_get_app_return;
}


/**
 * nsm_lc_dbus_client_common_add_bus_watch_stub:
 *
 * Stub for nsm_lc_dbus_client_common_add_bus_watch().
 */
NsmErrorStatus_e nsm_lc_dbus_client_common_add_bus_watch_stub(GDBusConnection                          *conn,
                                                              const gchar                              *bus_name,
                                                              const NsmLcClientDBusCommonBusVanishedCb  cb,
                                                              gpointer                                  user_data,
                                                              gpointer                                 *watch_id)
{
  nsm_lc_dbus_client_common_add_bus_watch_called = TRUE;
  return nsm_lc_dbus_client_common_add_bus_watch_return;
}
