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

#include "NodeStateConsumer_stub.h"
#include "NodeStateTypes.h"
#include <glib.h>

gboolean              node_state_consumer_complete_get_interface_version_called           = FALSE;
gboolean              node_state_consumer_complete_get_app_health_count_called            = FALSE;
gboolean              node_state_consumer_complete_un_register_shutdown_client_called     = FALSE;
gint                  node_state_consumer_complete_un_register_shutdown_client_error_code = 0;
gboolean              node_state_consumer_complete_lifecycle_request_complete_called      = FALSE;
gint                  node_state_consumer_complete_lifecycle_request_complete_error_code  = 0;
gboolean              node_state_consumer_complete_register_shutdown_client_called        = FALSE;
gint                  node_state_consumer_complete_register_shutdown_client_error_code    = 0;

NodeStateConsumer*    node_state_consumer_get_boot_mode_object                            = NULL;
gint                  node_state_consumer_get_boot_mode_return                            = 0;

NodeStateConsumer*    node_state_consumer_get_shutdown_reason_object                      = NULL;
gint                  node_state_consumer_get_shutdown_reason_return                      = 0;

NodeStateConsumer*    node_state_consumer_get_restart_reason_object                       = NULL;
gint                  node_state_consumer_get_restart_reason_return                       = 0;

NodeStateConsumer*    node_state_consumer_get_wake_up_reason_object                       = NULL;
gint                  node_state_consumer_get_wake_up_reason_return                       = 0;

gint                  node_state_consumer_complete_set_session_state_error_code           = 0;
gint                  node_state_consumer_complete_register_session_error_code            = 0;
gint                  node_state_consumer_complete_un_register_session_error_code         = 0;

gint                  node_state_consumer_complete_get_session_state_state                = 0;
gint                  node_state_consumer_complete_get_session_state_error_code           = 0;


gboolean              node_state_consumer_emit_session_state_changed_called               = FALSE;

gint                  node_state_consumer_complete_get_application_mode_app_mode          = 0;
gint                  node_state_consumer_complete_get_node_state_id                      = 0;
gint                  node_state_consumer_emit_node_state_node_state                      = 0;

gint                  node_state_consumer_set_shutdown_reason_value                       = 0;
gboolean              node_state_consumer_set_shutdown_reason_called                      = FALSE;


/**
 * node_state_consumer_complete_get_interface_version_stub:
 *
 * Stub for node_state_consumer_complete_get_interface_version().
 */
void
node_state_consumer_complete_get_interface_version_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    guint Version)
{
  node_state_consumer_complete_get_interface_version_called = TRUE;
}


/**
 * node_state_consumer_skeleton_new_stub:
 *
 * Stub for node_state_consumer_skeleton_new().
 */
NodeStateConsumer * node_state_consumer_skeleton_new_stub (void)
{
  return NULL;
}


/**
 * node_state_consumer_set_boot_mode_stub:
 *
 * Stub for node_state_consumer_set_boot_mode().
 */
void node_state_consumer_set_boot_mode_stub (NodeStateConsumer *object, gint value)
{
}


/**
 * node_state_consumer_set_restart_reason_stub:
 *
 * Stub for node_state_consumer_set_restart_reason().
 */
void node_state_consumer_set_restart_reason_stub (NodeStateConsumer *object, gint value)
{
}


/**
 * node_state_consumer_set_shutdown_reason_stub:
 *
 * Stub for node_state_consumer_set_shutdown_reason_stub().
 */
void node_state_consumer_set_shutdown_reason_stub (NodeStateConsumer *object, gint value)
{
  node_state_consumer_set_shutdown_reason_value = value;
  node_state_consumer_set_shutdown_reason_called = TRUE;
}


/**
 * node_state_consumer_set_wake_up_reason_stub:
 *
 * Stub for node_state_consumer_set_wake_up_reason_stub().
 */
void node_state_consumer_set_wake_up_reason_stub (NodeStateConsumer *object, gint value)
{
}


/**
 * node_state_consumer_complete_get_app_health_count_stub:
 *
 * Stub for node_state_consumer_complete_get_app_health_count().
 */
void node_state_consumer_complete_get_app_health_count_stub (NodeStateConsumer *object,
                                                             GDBusMethodInvocation *invocation,
                                                             guint Count)
{
  node_state_consumer_complete_get_app_health_count_called = TRUE;
}


/**
 * node_state_consumer_complete_un_register_shutdown_client_stub:
 *
 * Stub for node_state_consumer_complete_un_register_shutdown_client().
 */
void node_state_consumer_complete_un_register_shutdown_client_stub (NodeStateConsumer *object,
                                                                    GDBusMethodInvocation *invocation,
                                                                    gint ErrorCode)
{
  node_state_consumer_complete_un_register_shutdown_client_error_code = ErrorCode;
  node_state_consumer_complete_un_register_shutdown_client_called = TRUE;
}


/**
 * node_state_consumer_complete_lifecycle_request_complete_stub:
 *
 * Stub for node_state_consumer_complete_lifecycle_request_complete().
 */
void node_state_consumer_complete_lifecycle_request_complete_stub (NodeStateConsumer *object,
                                                                   GDBusMethodInvocation *invocation,
                                                                   gint ErrorCode)
{
  node_state_consumer_complete_lifecycle_request_complete_error_code = ErrorCode;
  node_state_consumer_complete_lifecycle_request_complete_called = TRUE;
}


/**
 * node_state_consumer_complete_register_shutdown_client_stub:
 *
 * Stub for node_state_consumer_complete_register_shutdown_client().
 */
void node_state_consumer_complete_register_shutdown_client_stub (NodeStateConsumer *object,
                                                                 GDBusMethodInvocation *invocation,
                                                                 gint ErrorCode)
{
  node_state_consumer_complete_register_shutdown_client_called = TRUE;
  node_state_consumer_complete_register_shutdown_client_error_code= ErrorCode;
}


/**
 * node_state_consumer_get_wake_up_reason_stub:
 *
 * Stub for node_state_consumer_get_wake_up_reason().
 */
gint node_state_consumer_get_wake_up_reason_stub (NodeStateConsumer *object)
{
  object = node_state_consumer_get_wake_up_reason_object;
  return node_state_consumer_get_wake_up_reason_return;
}


/**
 * node_state_consumer_get_restart_reason_stub:
 *
 * Stub for node_state_consumer_get_restart_reason().
 */
gint node_state_consumer_get_restart_reason_stub (NodeStateConsumer *object)
{
  object = node_state_consumer_get_restart_reason_object;
  return node_state_consumer_get_restart_reason_return;
}


/**
 * node_state_consumer_get_shutdown_reason_stub:
 *
 * Stub for node_state_consumer_get_shutdown_reason().
 */
gint node_state_consumer_get_shutdown_reason_stub (NodeStateConsumer *object)
{
  object = node_state_consumer_get_shutdown_reason_object;
  return node_state_consumer_get_shutdown_reason_return;
}


/**
 * node_state_consumer_get_boot_mode_stub:
 *
 * Stub for node_state_consumer_get_boot_mode().
 */
gint node_state_consumer_get_boot_mode_stub (NodeStateConsumer *object)
{
  object = node_state_consumer_get_boot_mode_object;
  return node_state_consumer_get_boot_mode_return;
}


/**
 * node_state_consumer_emit_session_state_changed_stub:
 *
 * Stub for node_state_consumer_emit_session_state_changed().
 */
void node_state_consumer_emit_session_state_changed_stub (
    NodeStateConsumer *object,
    const gchar *arg_SessionStateName,
    gint arg_SeatID,
    gint arg_SessionState)
{
  node_state_consumer_emit_session_state_changed_called = TRUE;
//  strcpy(node_state_consumer_emit_session_state_changed_state_name, arg_SessionStateName);
//  node_state_consumer_emit_session_state_changed_seat_id = arg_SeatID;
//  node_state_consumer_emit_session_state_changed_session_state = arg_SessionState;
}


/**
 * node_state_consumer_complete_register_session_stub:
 *
 * Stub for node_state_consumer_complete_register_session().
 */
void node_state_consumer_complete_register_session_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_consumer_complete_register_session_error_code = ErrorCode;
}


/**
 * node_state_consumer_complete_set_session_state_stub:
 *
 * Stub for node_state_consumer_complete_set_session_state().
 */
void node_state_consumer_complete_set_session_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_consumer_complete_set_session_state_error_code = ErrorCode;
}


/**
 * node_state_consumer_complete_get_session_state_stub:
 *
 * Stub for node_state_consumer_complete_get_session_state().
 */
void node_state_consumer_complete_get_session_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint SessionState,
    gint ErrorCode)
{
  node_state_consumer_complete_get_session_state_state = SessionState;
  node_state_consumer_complete_get_session_state_error_code = ErrorCode;
}


/**
 * node_state_consumer_complete_un_register_session_stub:
 *
 * Stub for node_state_consumer_complete_un_register_session().
 */
void node_state_consumer_complete_un_register_session_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  node_state_consumer_complete_un_register_session_error_code = ErrorCode;
}

/**
 * node_state_consumer_emit_node_state_stub:
 *
 * Stub for node_state_consumer_emit_node_state().
 */
void node_state_consumer_emit_node_state_stub (
    NodeStateConsumer *object,
    gint arg_NodeState)
{
  node_state_consumer_emit_node_state_node_state = arg_NodeState;
}


/**
 * node_state_consumer_complete_get_node_state_stub:
 *
 * Stub for node_state_consumer_complete_get_node_state().
 */
void node_state_consumer_complete_get_node_state_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint NodeStateId,
    gint ErrorCode)
{
  node_state_consumer_complete_get_node_state_id = NodeStateId;
}


/**
 * node_state_consumer_complete_get_application_mode_stub:
 *
 * Stub for node_state_consumer_complete_get_application_mode().
 */
void node_state_consumer_complete_get_application_mode_stub (
    NodeStateConsumer *object,
    GDBusMethodInvocation *invocation,
    gint ApplicationModeId,
    gint ErrorCode)
{
  node_state_consumer_complete_get_application_mode_app_mode = ApplicationModeId;
}


/**
 * node_state_consumer_emit_node_application_mode_stub:
 *
 * Stub for node_state_consumer_emit_node_application_mode().
 */
void node_state_consumer_emit_node_application_mode_stub (
    NodeStateConsumer *object,
    gint arg_ApplicationModeId)
{
}
