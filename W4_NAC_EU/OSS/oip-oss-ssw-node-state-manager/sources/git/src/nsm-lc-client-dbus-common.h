#ifndef NSM_LC_CLIENT_DBUS_COMMON_H
#define NSM_LC_CLIENT_DBUS_COMMON_H

/* NSM - NodeStateManager
 *
 * Common definitions to manage the dbus communication with old and new clients.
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
* Exported variables, constants and defines
*
*******************************************************************************/

typedef gboolean (*NsmLcClientDBusCommonBusVanishedCb)(gpointer user_data);


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NsmErrorStatus_e nsm_lc_client_dbus_common_init            (void);
NsmErrorStatus_e nsm_lc_dbus_client_common_add_bus_watch   (GDBusConnection                          *conn,
                                                            const gchar                              *bus_name,
                                                            const NsmLcClientDBusCommonBusVanishedCb  cb,
                                                            gpointer                                  user_data,
															gpointer                                 *watch_id);
NsmErrorStatus_e nsm_lc_client_dbus_common_remove_bus_watch(const gpointer                            watch_id);

gchar*           nsm_lc_client_dbus_common_get_app         (GDBusConnection *conn,
                                                            const gchar     *bus_name);
NsmErrorStatus_e nsm_lc_client_dbus_common_deinit          (void);

#endif /* NSM_LC_CLIENT_DBUS_COMMON_H */
