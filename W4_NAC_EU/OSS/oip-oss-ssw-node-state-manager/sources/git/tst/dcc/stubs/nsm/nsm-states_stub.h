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

#ifndef NSM_STATES_STUB_H
#define NSM_STATES_STUB_H

#include "NodeStateTypes.h"
#include "../../../../gen/NodeStateLifecycleControl.h"
#include "../../../../gen/NodeStateConsumer.h"


extern NsmApplicationMode_e                     nsm_states_get_application_mode_app_mode;
extern NsmErrorStatus_e                         nsm_states_get_application_mode_return;

extern NsmNodeState_e                           nsm_states_get_node_state_stub_node_state;
extern NsmErrorStatus_e                         nsm_states_get_node_state_return;

extern NsmErrorStatus_e                         nsm_states_set_node_state_return;
extern NsmErrorStatus_e                         nsm_states_set_application_mode_return;
extern NsmErrorStatus_e                         nsm_states_change_boot_mode_return;
extern NsmErrorStatus_e                         nsm_states_set_shutdown_reason_return;


void nsm_states_init_stub(void);

void nsm_states_connect_signals_stub(NodeStateLifecycleControl *control,
                                     NodeStateConsumer         *consumer);

void nsm_states_deinit_stub (void);
NsmErrorStatus_e nsm_states_set_application_mode_stub(NsmApplicationMode_e       app_mode,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine);
NsmErrorStatus_e nsm_states_set_node_state_stub      (NsmNodeState_e             node_state,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine);
NsmErrorStatus_e nsm_states_set_shutdown_reason_stub (NsmShutdownReason_e        shutdown_reason,
                                                 gboolean                   inform_machine);
NsmErrorStatus_e nsm_states_change_boot_mode_stub    (const NsmBootMode_e        boot_mode,
                                                 gboolean                   inform_machine);
NsmErrorStatus_e nsm_states_get_application_mode_stub(NsmApplicationMode_e      *app_mode);
NsmErrorStatus_e nsm_states_get_node_state_stub      (NsmNodeState_e            *node_state);
#endif
