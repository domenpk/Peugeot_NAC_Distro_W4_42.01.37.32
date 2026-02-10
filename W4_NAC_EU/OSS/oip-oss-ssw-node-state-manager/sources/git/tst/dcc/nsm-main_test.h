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

#ifndef NSM_MAIN_TEST_H
#define NSM_MAIN_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nsm/nsm-lc-client-old-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus_stub.h"
#include "stubs/nsm/nsm-lc_stub.h"
#include "stubs/gen/NodeStateConsumer_stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nsm/nsm-session_stub.h"
#include "stubs/nsm/nsm-states_stub.h"
#include "stubs/gen/NodeStateLifecycleControl_stub.h"
#include "stubs/nsm/nsm-app-status_stub.h"
#include "stubs/nsm/nsm-data_stub.h"
#include "stubs/nsm/nsm-nsmc_stub.h"


#define g_timeout_add                                        g_timeout_add_stub
#define main                                                 main_nsm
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
#define nsm_lc_client_old_dbus_setup_callbacks               nsm_lc_client_old_dbus_setup_callbacks_stub
#define nsm_lc_client_dbus_export_if                         nsm_lc_client_dbus_export_if_stub
#define node_state_consumer_complete_get_interface_version   node_state_consumer_complete_get_interface_version_stub
#define sd_notify                                            sd_notify_stub
#define nsm_lc_init                                          nsm_lc_init_stub
#define nsm_nsmc_load_machine                                nsm_nsmc_load_machine_stub
#define nsm_session_init                                     nsm_session_init_stub
#define nsm_states_init                                      nsm_states_init_stub
#define node_state_consumer_skeleton_new                     node_state_consumer_skeleton_new_stub
#define node_state_lifecycle_control_skeleton_new            node_state_lifecycle_control_skeleton_new_stub
#define node_state_consumer_set_boot_mode                    node_state_consumer_set_boot_mode_stub
#define node_state_consumer_set_restart_reason               node_state_consumer_set_restart_reason_stub
#define node_state_consumer_set_shutdown_reason              node_state_consumer_set_shutdown_reason_stub
#define node_state_consumer_set_wake_up_reason               node_state_consumer_set_wake_up_reason_stub
#define nsm_states_connect_signals                           nsm_states_connect_signals_stub
#define nsm_nsmc_connect_signals                             nsm_nsmc_connect_signals_stub
#define nsm_session_connect_signals                          nsm_session_connect_signals_stub
#define nsm_app_status_connect_signals                       nsm_app_status_connect_signals_stub
#define nsm_nsmc_init_machine                                nsm_nsmc_init_machine_stub
#define nsm_states_deinit                                    nsm_states_deinit_stub
#define nsm_session_deinit                                   nsm_session_deinit_stub
#define nsm_app_status_deinit                                nsm_app_status_deinit_stub
#define nsm_data_deinit                                      nsm_data_deinit_stub
#define nsm_nsmc_unload_machine                              nsm_nsmc_unload_machine_stub
#define g_main_loop_quit                                     g_main_loop_quit_stub
#define g_signal_connect_data                                g_signal_connect_data_stub
#define g_dbus_connection_set_exit_on_close                  g_dbus_connection_set_exit_on_close_stub
#define g_dbus_interface_skeleton_export                     g_dbus_interface_skeleton_export_stub
#undef  G_DBUS_INTERFACE_SKELETON
#define G_DBUS_INTERFACE_SKELETON(X)                         (GDBusInterfaceSkeleton *)(X)
#define g_bus_unown_name                                     g_bus_unown_name_stub
#define g_object_unref                                       g_object_unref_stub
#define g_main_loop_unref                                    g_main_loop_unref_stub
#define g_type_init                                          g_type_init_stub
#define g_bus_own_name                                       g_bus_own_name_stub
#define g_unix_signal_add                                    g_unix_signal_add_stub
#define g_main_loop_run                                      g_main_loop_run_stub

#include "../../src/nsm-main.c"

#undef g_main_loop_run
#undef g_unix_signal_add
#undef g_bus_own_name
#undef g_type_init
#undef g_main_loop_unref
#undef g_object_unref
#undef g_bus_unown_name
#undef G_DBUS_INTERFACE_SKELETON
#undef g_dbus_interface_skeleton_export
#undef g_dbus_connection_set_exit_on_close
#undef g_signal_connect_data
#undef g_signal_connect
#undef g_main_loop_quit
#undef nsm_nsmc_unload_machine
#undef nsm_data_deinit
#undef nsm_app_status_deinit
#undef nsm_session_deinit
#undef nsm_states_deinit
#undef nsm_nsmc_init_machine
#undef nsm_app_status_connect_signals
#undef nsm_session_connect_signals
#undef nsm_nsmc_connect_signals
#undef nsm_states_connect_signals
#undef node_state_consumer_set_boot_mode
#undef node_state_consumer_set_restart_reason
#undef node_state_consumer_set_shutdown_reason
#undef node_state_consumer_set_wake_up_reason
#undef node_state_lifecycle_control_skeleton_new
#undef node_state_consumer_skeleton_new
#undef nsm_states_init
#undef nsm_session_init_stub
#undef nsm_nsmc_load_machine
#undef nsm_lc_init
#undef sd_notify
#undef node_state_consumer_complete_get_interface_version
#undef nsm_lc_client_dbus_export_if_stub
#undef nsm_lc_client_old_dbus_setup_callbacks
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
#undef main
#undef g_timeout_add

#endif //NSM_TEST_H
