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

#ifndef NODE_STATE_LIFECYCLE_CONTROL_H
#define NODE_STATE_LIFECYCLE_CONTROL_H

#include "../../../../gen/NodeStateLifecycleControl.h"

extern gint       node_state_lifecycle_control_complete_set_app_health_status_error_code;
extern gboolean   node_state_lifecycle_control_complete_check_luc_required_luc_wanted;
extern gint       node_state_lifecycle_control_complete_request_node_restart_error_code;
extern gint       node_state_lifecycle_control_complete_set_application_mode_error_code;
extern gint       node_state_lifecycle_control_complete_set_boot_mode_error_code;
extern gint       node_state_lifecycle_control_complete_set_node_state_error_code;


NodeStateLifecycleControl* node_state_lifecycle_control_skeleton_new_stub (void);
void node_state_lifecycle_control_complete_set_app_health_status_stub (NodeStateLifecycleControl *object,
                                                                       GDBusMethodInvocation *invocation,
                                                                       gint ErrorCode);
void node_state_lifecycle_control_complete_check_luc_required_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gboolean LucWanted);

void node_state_lifecycle_control_complete_request_node_restart_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);

void node_state_lifecycle_control_complete_set_node_state_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);

void node_state_lifecycle_control_complete_set_boot_mode_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);

void node_state_lifecycle_control_complete_set_application_mode_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);
#endif
