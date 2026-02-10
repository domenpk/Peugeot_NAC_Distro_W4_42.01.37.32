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

#ifndef NSM_LC_CLIENT_OLD_DBUS_STUB_H
#define NSM_LC_CLIENT_OLD_DBUS_STUB_H

#include "NodeStateTypes.h"
#include "../../../../gen/NodeStateConsumer.h"
#include <glib.h>

extern gboolean          nsm_lc_client_old_dbus_setup_callbacks_called;
extern gboolean          nsm_lc_client_dbus_old_init_called;
extern NsmErrorStatus_e  nsm_lc_client_dbus_old_init_return;
extern gboolean          nsm_lc_client_old_dbus_call_called;
extern NsmErrorStatus_e  nsm_lc_client_old_dbus_call_return;

NsmErrorStatus_e nsm_lc_client_old_dbus_setup_callbacks_stub(GDBusConnection *conn, NodeStateConsumer *consumer_obj);
NsmErrorStatus_e nsm_lc_client_dbus_old_init_stub(void);
NsmErrorStatus_e nsm_lc_client_old_dbus_call_stub(const gchar *client_id, const guint  timeout, const guint  mode);

#endif
