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

#include "nsm-states_stub.h"

NsmApplicationMode_e                nsm_states_get_application_mode_app_mode   = NsmApplicationMode_NotSet;
NsmErrorStatus_e                    nsm_states_get_application_mode_return     = NsmErrorStatus_NotSet;

NsmNodeState_e                      nsm_states_get_node_state_stub_node_state  = NsmNodeState_NotSet;
NsmErrorStatus_e                    nsm_states_get_node_state_return           = NsmErrorStatus_NotSet;

NsmErrorStatus_e                    nsm_states_set_node_state_return           = NsmErrorStatus_NotSet;
NsmErrorStatus_e                    nsm_states_set_application_mode_return     = NsmErrorStatus_NotSet;
NsmErrorStatus_e                    nsm_states_change_boot_mode_return         = NsmErrorStatus_NotSet;
NsmErrorStatus_e                    nsm_states_set_shutdown_reason_return      = NsmErrorStatus_NotSet;

/**
 * nsm_states_init_stub:
 *
 * Stub for nsm_states_init().
 */
void nsm_states_init_stub(void)
{
}


/**
 * nsm_states_connect_signals_stub:
 *
 * Stub for nsm_states_connect_signals().
 */
void nsm_states_connect_signals_stub(NodeStateLifecycleControl *control,
                                     NodeStateConsumer         *consumer)
{
}


/**
 * nsm_states_deinit_stub:
 *
 * Stub for nsm_states_deinit().
 */
void nsm_states_deinit_stub (void)
{
}


/**
 * nsm_states_set_application_mode_stub:
 *
 * Stub for nsm_states_set_application_mode().
 */
NsmErrorStatus_e nsm_states_set_application_mode_stub(NsmApplicationMode_e       app_mode,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine)
{
  return nsm_states_set_application_mode_return;
}


/**
 * nsm_states_set_node_state_stub:
 *
 * Stub for nsm_states_set_node_state().
 */
NsmErrorStatus_e nsm_states_set_node_state_stub (NsmNodeState_e             node_state,
                                                 gboolean                   inform_bus,
                                                 gboolean                   inform_machine)
{
  return nsm_states_set_node_state_return;
}


/**
 * nsm_states_set_shutdown_reason_stub:
 *
 * Stub for nsm_states_set_shutdown_reason().
 */
NsmErrorStatus_e nsm_states_set_shutdown_reason_stub (NsmShutdownReason_e        shutdown_reason,
                                                      gboolean                   inform_machine)
{
  return nsm_states_set_shutdown_reason_return;
}


/**
 * nsm_states_change_boot_mode_stub:
 *
 * Stub for nsm_states_change_boot_mode().
 */
NsmErrorStatus_e nsm_states_change_boot_mode_stub    (const NsmBootMode_e        boot_mode,
                                                 gboolean                   inform_machine)
{
  return nsm_states_change_boot_mode_return;
}


/**
 * nsm_states_get_application_mode_stub:
 *
 * Stub for nsm_states_get_application_mode().
 */
NsmErrorStatus_e nsm_states_get_application_mode_stub(NsmApplicationMode_e      *app_mode)
{
  if(app_mode!=NULL)
  {
    *app_mode = nsm_states_get_application_mode_app_mode;
  }
  return nsm_states_get_application_mode_return;
}


/**
 * nsm_states_get_node_state_stub:
 *
 * Stub for nsm_states_get_node_state().
 */
NsmErrorStatus_e nsm_states_get_node_state_stub      (NsmNodeState_e            *node_state)
{
  if(node_state!=NULL)
  {
    *node_state = nsm_states_get_node_state_stub_node_state;
  }
  return nsm_states_get_node_state_return;
}
