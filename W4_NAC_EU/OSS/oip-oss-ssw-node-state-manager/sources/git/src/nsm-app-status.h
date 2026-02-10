#ifndef NSM_APP_STATUS_H
#define NSM_APP_STATUS_H

/* NSM - NodeStateManager
 *
 * Definitions to handle the status of system applications
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (c) 2016 Continental Automotive Systems, Inc.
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

/* Own header files                                                */
#include "NodeStateTypes.h"              /* Error status           */

/* System header files                                             */
#include <glib.h>                        /* GLib lists             */
#include <gio/gio.h>                     /* GDBus                  */

/* Generated header files                                          */
#include "NodeStateLifecycleControl.h" /* LifecycleControl  object */
#include "NodeStateConsumer.h"         /* NodeStateConsumer object */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

void nsm_app_status_connect_signals(NodeStateLifecycleControl *control,
                                    NodeStateConsumer         *consumer);
void nsm_app_status_deinit(void);

#endif /* NSM_APP_STATUS_H */
