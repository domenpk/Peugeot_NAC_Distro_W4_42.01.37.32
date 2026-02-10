#ifndef NHM_NSM_STUB_H
#define NHM_NSM_STUB_H

/* NHM - NodeHealthMonitor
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

/* Component header files                            */
#include "../../../src/nhm-nsm.h" /* Original header */

/* System header files                               */
#include <glib.h>                 /* gtypes          */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

extern gboolean nhm_nsm_connect_stub_return;
extern gboolean nhm_nsm_request_restart_stub_called;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/


gboolean nhm_nsm_connect_stub            (NhmNsmLcRequestCb       on_lc_request);
void     nhm_nsm_register_app_status_stub(const gchar            *name,
                                          gboolean                status);
void     nhm_nsm_request_restart_stub    (NsmRestartReason_e      reason,
                                          guint                   type,
                                          NhmNsmRequestRestartCb  cb,
                                          gpointer                user_data);
void     nhm_nsm_disconnect_stub         (void);


#endif /* NHM_NSM_STUB_H */
