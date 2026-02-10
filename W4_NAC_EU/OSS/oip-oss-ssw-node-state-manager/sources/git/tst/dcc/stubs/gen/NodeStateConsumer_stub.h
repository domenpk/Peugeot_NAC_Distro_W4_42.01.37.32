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

#ifndef NODE_STATE_CONSUMER_H
#define  NODE_STATE_CONSUMER_H

#include "NodeStateTypes.h"
#include "../../../../gen/NodeStateConsumer.h"
#include <glib.h>

extern gboolean             node_state_consumer_complete_get_interface_version_called;
extern gboolean             node_state_consumer_complete_get_app_health_count_called;
extern gboolean             node_state_consumer_complete_un_register_shutdown_client_called;
extern gint                 node_state_consumer_complete_un_register_shutdown_client_error_code;
extern gboolean             node_state_consumer_complete_lifecycle_request_complete_called;
extern gint                 node_state_consumer_complete_lifecycle_request_complete_error_code;
extern gboolean             node_state_consumer_complete_register_shutdown_client_called;
extern gint                 node_state_consumer_complete_register_shutdown_client_error_code;

extern NodeStateConsumer*   node_state_consumer_get_boot_mode_object;
extern gint                 node_state_consumer_get_boot_mode_return;

extern NodeStateConsumer*   node_state_consumer_get_shutdown_reason_object;
extern gint                 node_state_consumer_get_shutdown_reason_return;

extern NodeStateConsumer*   node_state_consumer_get_restart_reason_object;
extern gint                 node_state_consumer_get_restart_reason_return;

extern NodeStateConsumer*   node_state_consumer_get_wake_up_reason_object;
extern gint                 node_state_consumer_get_wake_up_reason_return;

extern gint                 node_state_consumer_complete_set_session_state_error_code;
extern gint                 node_state_consumer_complete_register_session_error_code;
extern gint                 node_state_consumer_complete_un_register_session_error_code;

extern gboolean             node_state_consumer_emit_session_state_changed_called;

extern gint                 node_state_consumer_complete_get_session_state_state;
extern gint                 node_state_consumer_complete_get_session_state_error_code;

extern gint                 node_state_consumer_complete_get_application_mode_app_mode;
extern gint                 node_state_consumer_complete_get_node_state_id;
extern gint                 node_state_consumer_emit_node_state_node_state;

extern gint                 node_state_consumer_set_shutdown_reason_value;
extern gboolean             node_state_consumer_set_shutdown_reason_called;


void node_state_consumer_complete_get_interface_version_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    guint Version);

NodeStateConsumer * node_state_consumer_skeleton_new_stub (void);
void node_state_consumer_set_boot_mode_stub (NodeStateConsumer *object, gint value);
void node_state_consumer_set_restart_reason_stub (NodeStateConsumer *object, gint value);
void node_state_consumer_set_shutdown_reason_stub (NodeStateConsumer *object, gint value);
void node_state_consumer_set_wake_up_reason_stub (NodeStateConsumer *object, gint value);
void node_state_consumer_complete_get_app_health_count_stub (NodeStateConsumer *object,
                                                             GDBusMethodInvocation *invocation,
                                                             guint Count);
void node_state_consumer_complete_un_register_shutdown_client_stub (NodeStateConsumer *object,
                                                                    GDBusMethodInvocation *invocation,
                                                                    gint ErrorCode);
void node_state_consumer_complete_lifecycle_request_complete_stub (NodeStateConsumer *object,
                                                                   GDBusMethodInvocation *invocation,
                                                                   gint ErrorCode);
void node_state_consumer_complete_register_shutdown_client_stub (NodeStateConsumer *object,
                                                                 GDBusMethodInvocation *invocation,
                                                                 gint ErrorCode);
gint node_state_consumer_get_wake_up_reason_stub (NodeStateConsumer *object);
gint node_state_consumer_get_restart_reason_stub (NodeStateConsumer *object);
gint node_state_consumer_get_shutdown_reason_stub (NodeStateConsumer *object);
gint node_state_consumer_get_boot_mode_stub (NodeStateConsumer *object);
void node_state_consumer_emit_session_state_changed_stub (
    NodeStateConsumer *object,
    const gchar *arg_SessionStateName,
    gint arg_SeatID,
    gint arg_SessionState);
void node_state_consumer_complete_register_session_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);
void node_state_consumer_complete_set_session_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);
void node_state_consumer_complete_get_session_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint SessionState,
    gint ErrorCode);
void node_state_consumer_complete_un_register_session_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);
void node_state_consumer_emit_node_state_stub (
    NodeStateConsumer *object,
    gint arg_NodeState);
void node_state_consumer_complete_get_node_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint NodeStateId,
    gint ErrorCode);
void node_state_consumer_complete_get_application_mode_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ApplicationModeId,
    gint ErrorCode);
void node_state_consumer_emit_node_application_mode_stub (
    NodeStateConsumer *object,
    gint arg_ApplicationModeId);
#endif
