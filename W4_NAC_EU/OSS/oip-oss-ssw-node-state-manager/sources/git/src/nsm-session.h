#ifndef NSM_SESSION_H
#define NSM_SESSION_H

/* NSM - NodeStateManager
 *
 * Definitions for session handling.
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

/* Component header files                                  */
#include "NodeStateTypes.h"    /* NSM types                */

/* System header files                                     */
#include <glib.h>              /* GLib lists               */

/* Generated header files                                  */
#include "NodeStateConsumer.h" /* NodeStateConsumer object */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

void             nsm_session_init           (void);
void             nsm_session_connect_signals(NodeStateConsumer *consumer);
NsmErrorStatus_e nsm_session_register       (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
NsmErrorStatus_e nsm_session_set_state      (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
NsmErrorStatus_e nsm_session_get_state      (NsmSession_s *session);
NsmErrorStatus_e nsm_session_unregister     (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
void             nsm_session_disable_for_app(const gchar *app_name);
void             nsm_session_deinit         (void);

#endif /* NSM_SESSION_H */
