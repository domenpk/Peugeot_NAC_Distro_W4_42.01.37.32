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

#ifndef NSM_LC_CLIENT_DBUS_STUB_H
#define NSM_LC_CLIENT_DBUS_STUB_H

#include <gio/gio.h>                     /* GDBus                          */
#include "NodeStateTypes.h"

extern NsmErrorStatus_e  nsm_lc_client_dbus_export_if_return;
extern gboolean          nsm_lc_client_dbus_send_signal_called;
extern NsmErrorStatus_e  nsm_lc_client_dbus_send_signal_return;
extern gboolean          nsm_lc_client_dbus_init_called;
extern NsmErrorStatus_e  nsm_lc_client_dbus_init_return;

NsmErrorStatus_e nsm_lc_client_dbus_export_if_stub(GDBusConnection *conn);
NsmErrorStatus_e nsm_lc_client_dbus_send_signal_stub(const gchar *client_path, const guint  mode);
NsmErrorStatus_e nsm_lc_client_dbus_init_stub(void);

#endif
