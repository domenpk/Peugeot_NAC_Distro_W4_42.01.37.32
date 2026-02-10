#ifndef NHM_NSM_H
#define NHM_NSM_H

/* NHM - NodeHealthMonitor
 *
 * Definitions to access NodeStateManager (NSM).
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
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

/* Component header files                                               */
#include "../inc/NodeHealthMonitor.h" /* NHM dbus defines               */

/* System header files                                                  */
#include <glib.h>                     /* GLIB for lists, arrays, etc.   */
#include <NodeStateTypes.h>           /* NSM types for dbus comm.       */


/*******************************************************************************
*
* Exported types, constants and defines
*
*******************************************************************************/

typedef NhmErrorStatus_e (*NhmNsmLcRequestCb)(const guint type, const guint id);
typedef void             (*NhmNsmRequestRestartCb)(NsmErrorStatus_e result,
                                                   gpointer         user_data);


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

gboolean nhm_nsm_connect(NhmNsmLcRequestCb on_lc_request);
void     nhm_nsm_register_app_status(const gchar *name, gboolean status);
void     nhm_nsm_request_restart(NsmRestartReason_e    reason,
                                 guint                 type,
                                 NhmNsmRequestRestartCb cb,
                                 gpointer               user_data);
void     nhm_nsm_disconnect(void);


#endif /* NHM_NSM_H */
