#ifndef NSM_LC_CLIENT_DBUS_IF_H
#define NSM_LC_CLIENT_DBUS_IF_H

/* NSM - NodeStateManager
 *
 * Functions to manage the dbus comunication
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

/* System header files               */
#include <glib.h>    /* Use GTypes   */
#include <gio/gio.h> /* Use GObjects */

/* Own header files                  */
#include "NodeStateTypes.h"


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NsmErrorStatus_e nsm_lc_client_dbus_init       (void);
NsmErrorStatus_e nsm_lc_client_dbus_export_if  (GDBusConnection *conn);
NsmErrorStatus_e nsm_lc_client_dbus_send_signal(const gchar     *client_path,
                                                const guint      mode);
NsmErrorStatus_e nsm_lc_client_dbus_deinit     (void);

#endif /* NSM_LC_CLIENT_DBUS_IF_H */
