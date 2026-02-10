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

#ifndef NSM_NSMC_TEST_H
#define NSM_NSMC_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nsm/nsm-lc-client-old-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus_stub.h"
#include "stubs/nsm/nsm-data_stub.h"
#include "stubs/nsm/nsm-lc-group_stub.h"
#include "stubs/nsm/nsm-lc-client_stub.h"
#include "stubs/gen/NodeStateConsumer_stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nsm/nsm-session_stub.h"
#include "stubs/nsm/nsm-states_stub.h"
#include "stubs/nsm/nsm-lc-client_stub.h"
#include "stubs/gen/NodeStateLifecycleControl_stub.h"
#include "stubs/pcl/persistence_client_library-stub.h"


#define dlt_register_app                                     dlt_register_app_stub
#define dlt_check_library_version                            dlt_check_library_version_stub
#define dlt_register_context                                 dlt_register_context_stub
#define dlt_unregister_context                               dlt_unregister_context_stub
#define dlt_unregister_app                                   dlt_unregister_app_stub
#define dlt_user_log_write_start                             dlt_user_log_write_start_stub
#define dlt_user_log_write_finish                            dlt_user_log_write_finish_stub
#define dlt_user_log_write_string                            dlt_user_log_write_string_stub
#define dlt_user_log_write_int                               dlt_user_log_write_int_stub
#define dlt_user_log_write_uint                              dlt_user_log_write_uint_stub
#define node_state_consumer_set_restart_reason               node_state_consumer_set_restart_reason_stub
#define g_signal_connect_data                                             g_signal_connect_data_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)
DLT_DECLARE_CONTEXT(nsm_nsma_dlt_ctx)

#define node_state_lifecycle_control_complete_check_luc_required                         node_state_lifecycle_control_complete_check_luc_required_stub
#define node_state_lifecycle_control_complete_request_node_restart                       node_state_lifecycle_control_complete_request_node_restart_stub
#define nsm_states_set_application_mode                                                  nsm_states_set_application_mode_stub
#define nsm_states_set_node_state                                                        nsm_states_set_node_state_stub
#define nsm_states_set_shutdown_reason                                                   nsm_states_set_shutdown_reason_stub
#define nsm_states_change_boot_mode                                                      nsm_states_change_boot_mode_stub
#define nsm_session_register                                                             nsm_session_register_stub
#define nsm_session_unregister                                                           nsm_session_unregister_stub
#define nsm_session_set_state                                                            nsm_session_set_state_stub
#define node_state_consumer_get_wake_up_reason                                           node_state_consumer_get_wake_up_reason_stub
#define nsm_states_get_application_mode                                                  nsm_states_get_application_mode_stub
#define nsm_states_get_node_state                                                        nsm_states_get_node_state_stub
#define node_state_consumer_get_restart_reason                                           node_state_consumer_get_restart_reason_stub
#define nsm_session_get_state                                                            nsm_session_get_state_stub
#define node_state_consumer_get_shutdown_reason                                          node_state_consumer_get_shutdown_reason_stub
#define node_state_consumer_get_boot_mode                                                node_state_consumer_get_boot_mode_stub
#define g_module_open                                                                    g_module_open_stub
#define g_module_symbol                                                                  g_module_symbol_stub
#define g_module_close                                                                   g_module_close_stub
#define g_dbus_interface_skeleton_flush                                                  g_dbus_interface_skeleton_flush_stub
#undef  G_DBUS_INTERFACE_SKELETON
#define G_DBUS_INTERFACE_SKELETON(X)                                                     (GDBusInterfaceSkeleton *)(X)
#define g_signal_connect_data                                                            g_signal_connect_data_stub
#define g_object_ref                                                                     g_object_ref_stub

#include "../../src/nsm-nsmc.c"

#undef g_object_ref
#undef g_signal_connect_data
#undef  G_DBUS_INTERFACE_SKELETON
#undef g_dbus_interface_skeleton_flush
#undef g_module_close
#undef g_module_symbol
#undef g_module_open
#undef node_state_consumer_get_boot_mode
#undef node_state_consumer_get_shutdown_reason
#undef nsm_session_get_state
#undef node_state_consumer_get_restart_reason
#undef nsm_states_get_node_state
#undef nsm_states_get_application_mode
#undef node_state_consumer_get_wake_up_reason
#undef nsm_session_set_state
#undef nsm_session_unregister
#undef nsm_session_register
#undef nsm_states_change_boot_mode
#undef nsm_states_set_shutdown_reason
#undef nsm_states_set_node_state
#undef nsm_states_set_application_mode
#undef node_state_lifecycle_control_complete_request_node_restart
#undef node_state_lifecycle_control_complete_check_luc_required
#undef g_signal_connect_data
#undef node_state_consumer_set_restart_reason
#undef dlt_register_app
#undef dlt_check_library_version
#undef dlt_register_context
#undef dlt_unregister_context
#undef dlt_unregister_app
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_int
#undef dlt_user_log_write_uint

#endif //NSM_NSMC_TEST_H
