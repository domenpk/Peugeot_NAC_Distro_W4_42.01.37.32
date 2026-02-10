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

#include "NodeStateLifecycleControl_stub.h"
#include "../../../../gen/NodeStateLifecycleControl.h"
#include <stddef.h> /* NULL */

gint          node_state_lifecycle_control_complete_set_app_health_status_error_code = 0;
gboolean      node_state_lifecycle_control_complete_check_luc_required_luc_wanted    = FALSE;
gint          node_state_lifecycle_control_complete_request_node_restart_error_code = 0;
gint          node_state_lifecycle_control_complete_set_application_mode_error_code = 0;
gint          node_state_lifecycle_control_complete_set_boot_mode_error_code        = 0;
gint          node_state_lifecycle_control_complete_set_node_state_error_code       = 0;



NodeStateLifecycleControl* node_state_lifecycle_control_skeleton_new_stub (void)
{
  return NULL;
}

void node_state_lifecycle_control_complete_set_app_health_status_stub (NodeStateLifecycleControl *object,
                                                                       GDBusMethodInvocation *invocation,
                                                                       gint ErrorCode)
{
  node_state_lifecycle_control_complete_set_app_health_status_error_code = ErrorCode;
}


void node_state_lifecycle_control_complete_check_luc_required_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gboolean LucWanted)
{

  node_state_lifecycle_control_complete_check_luc_required_luc_wanted = LucWanted;
}

void node_state_lifecycle_control_complete_request_node_restart_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_lifecycle_control_complete_request_node_restart_error_code = ErrorCode;
}

void node_state_lifecycle_control_complete_set_node_state_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_lifecycle_control_complete_set_node_state_error_code = ErrorCode;
}

void node_state_lifecycle_control_complete_set_boot_mode_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_lifecycle_control_complete_set_boot_mode_error_code = ErrorCode;
}


void node_state_lifecycle_control_complete_set_application_mode_stub (
    NodeStateLifecycleControl *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_lifecycle_control_complete_set_application_mode_error_code = ErrorCode;
}
