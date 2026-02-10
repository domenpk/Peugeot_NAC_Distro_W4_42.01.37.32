#ifndef NSM_LC_CLIENT_OLD_DBUS_IF_H
#define NSM_LC_CLIENT_OLD_DBUS_IF_H

/* NSM - NodeStateManager
 *
 * Functions to manage the comunication with v1 dbus clients
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2016 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                */
#include <glib.h>    /* Use GTypes   */
#include <gio/gio.h> /* Use GObjects */

/* Own header files */
#include "NodeStateTypes.h"

/* Generated header files */
#include "NodeStateConsumer.h"


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NsmErrorStatus_e nsm_lc_client_dbus_old_init(void);
NsmErrorStatus_e nsm_lc_client_old_dbus_setup_callbacks(GDBusConnection   *conn,
                                                        NodeStateConsumer *consumer_obj);
NsmErrorStatus_e nsm_lc_client_old_dbus_call(const gchar *client_id,
                                             const guint  timeout,
                                             const guint  mode);

#endif /* NSM_LC_CLIENT_OLD_DBUS_IF_H */
