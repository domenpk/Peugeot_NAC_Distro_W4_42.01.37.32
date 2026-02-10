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

#ifndef NSM_LC_CLIENT_DBUS_COMMON_STUB_H
#define NSM_LC_CLIENT_DBUS_COMMON_STUB_H

#include <glib.h>
#include <gio/gio.h>
#include "NodeStateTypes.h"
#include "../../../../src/nsm-lc-client-dbus-common.h"

extern gboolean          nsm_lc_client_dbus_common_init_called;
extern NsmErrorStatus_e  nsm_lc_client_dbus_common_init_return;
extern gboolean          nsm_lc_client_dbus_common_remove_bus_watch_called;
extern NsmErrorStatus_e  nsm_lc_client_dbus_common_remove_bus_watch_return;
extern gboolean          nsm_lc_client_dbus_common_get_app_called;
extern gchar*            nsm_lc_client_dbus_common_get_app_return;
extern gboolean          nsm_lc_dbus_client_common_add_bus_watch_called;
extern NsmErrorStatus_e  nsm_lc_dbus_client_common_add_bus_watch_return;


NsmErrorStatus_e nsm_lc_client_dbus_common_init_stub(void);
NsmErrorStatus_e nsm_lc_client_dbus_common_remove_bus_watch_stub(const gpointer watch_id);
gchar*           nsm_lc_client_dbus_common_get_app_stub(GDBusConnection *conn,const gchar *bus_name);
NsmErrorStatus_e nsm_lc_dbus_client_common_add_bus_watch_stub(GDBusConnection                          *conn,
                                                              const gchar                              *bus_name,
                                                              const NsmLcClientDBusCommonBusVanishedCb  cb,
                                                              gpointer                                  user_data,
                                                              gpointer                                 *watch_id);

#endif
