#ifndef NSM_STATES_H
#define NSM_STATES_H

/* NSM - NodeStateManager
 *
 * Definitions for state handling.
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

/* Component header files                                          */
#include "NodeStateTypes.h"            /* NSM types                */

/* System header files                                             */
#include <glib.h>                      /* GLib types               */

/* Generated header files                                          */
#include "NodeStateLifecycleControl.h" /* LifecycleControl  object */
#include "NodeStateConsumer.h"         /* NodeStateConsumer object */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/


void             nsm_states_init                (void);
void             nsm_states_connect_signals     (NodeStateLifecycleControl *control,
                                                 NodeStateConsumer         *consumer);

NsmErrorStatus_e nsm_states_change_boot_mode    (const NsmBootMode_e        boot_mode,
                                                 gboolean                   inform_machine);

NsmErrorStatus_e nsm_states_get_application_mode(NsmApplicationMode_e      *app_mode);


NsmErrorStatus_e nsm_states_set_application_mode(NsmApplicationMode_e       app_mode,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine);
NsmErrorStatus_e nsm_states_get_node_state      (NsmNodeState_e            *node_state);
NsmErrorStatus_e nsm_states_set_node_state      (NsmNodeState_e             node_state,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine);
void             nsm_states_set_node_to_shutdown(void);
NsmErrorStatus_e nsm_states_set_shutdown_reason (NsmShutdownReason_e        shutdown_reason,
                                                 gboolean                   inform_machine);
void             nsm_states_deinit              (void);



#endif /* NSM_STATES_H */

