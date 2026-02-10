/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/*
 * This header file is only used for the unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the main, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_MAIN_TEST_H
#define NHM_MAIN_TEST_H

/* Include stub header files */
#include "stubs/gen/nhm-dbus-info-stub.h"
#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nhm/nhm-systemd-stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nhm/nhm-data-stub.h"
#include "stubs/nhm/nhm-config-stub.h"
#include "stubs/nhm/nhm-nsm-stub.h"
#include "stubs/nhm/nhm-userland-stub.h"

/* Redefine some functions to stubs */
#define nhm_systemd_connect \
        nhm_systemd_connect_stub

#define nhm_systemd_disconnect \
        nhm_systemd_disconnect_stub

#define dlt_register_app \
        dlt_register_app_stub

#define dlt_check_library_version \
        dlt_check_library_version_stub

#define dlt_register_context \
        dlt_register_context_stub

#define dlt_unregister_context \
        dlt_unregister_context_stub

#define dlt_unregister_app \
        dlt_unregister_app_stub

#define dlt_user_log_write_start \
        dlt_user_log_write_start_stub

#define dlt_user_log_write_finish \
        dlt_user_log_write_finish_stub

#define dlt_user_log_write_string \
        dlt_user_log_write_string_stub

#define dlt_user_log_write_int \
        dlt_user_log_write_int_stub

#define dlt_user_log_write_uint \
        dlt_user_log_write_uint_stub

#define nhm_dbus_info_emit_app_health_status \
        nhm_dbus_info_emit_app_health_status_stub

#define nhm_dbus_info_complete_register_app_status \
        nhm_dbus_info_complete_register_app_status_stub

#define nhm_dbus_info_complete_read_app_statistics \
        nhm_dbus_info_complete_read_app_statistics_stub

#define nhm_dbus_info_complete_read_statistics \
        nhm_dbus_info_complete_read_statistics_stub

#define nhm_dbus_info_complete_request_node_restart \
        nhm_dbus_info_complete_request_node_restart_stub

#define g_main_loop_run \
        g_main_loop_run_stub

#define g_main_loop_quit \
        g_main_loop_quit_stub

#define g_bus_own_name \
        g_bus_own_name_stub

#define g_dbus_interface_skeleton_export \
        g_dbus_interface_skeleton_export_stub

#define g_signal_connect_data \
        g_signal_connect_data_stub

#define g_getenv \
        g_getenv_stub

#define g_timeout_add \
        g_timeout_add_stub

#define sd_notify \
        sd_notify_stub

#define nhm_data_init \
        nhm_data_init_stub

#define nhm_data_deinit \
        nhm_data_deinit_stub

#define nhm_data_read_node \
        nhm_data_read_node_stub

#define nhm_data_write_node \
        nhm_data_write_node_stub

#define nhm_data_read_shutdown_flag \
        nhm_data_read_shutdown_flag_stub

#define nhm_data_write_shutdown_flag \
        nhm_data_write_shutdown_flag_stub

#define nhm_data_free_lc \
        nhm_data_free_lc_stub

#define nhm_nsm_connect \
        nhm_nsm_connect_stub

#define nhm_nsm_register_app_status \
        nhm_nsm_register_app_status_stub

#define nhm_nsm_request_restart \
        nhm_nsm_request_restart_stub

#define nhm_nsm_disconnect \
        nhm_nsm_disconnect_stub

#define nhm_config_load \
        nhm_config_load_stub

#define nhm_config_free \
        nhm_config_free_stub

#define nhm_userland_start \
        nhm_userland_start_stub

#define nhm_userland_stop \
        nhm_userland_stop_stub

#define nhm_data_lock_persistence \
        nhm_data_lock_persistence_stub

/* Redefine main() to use test frames main() */
#define main \
        nhm_main

/* Include the main file. */
#include "../src/nhm-main.c"

/* Undefine main to be able to have a main in the test frame */
#undef main

/* Undefine previous redefinitions */
#undef nhm_systemd_connect
#undef nhm_systemd_disconnect
#undef dlt_check_library_version
#undef dlt_register_context
#undef dlt_unregister_context
#undef dlt_unregister_app
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_int
#undef dlt_user_log_write_uint
#undef nhm_dbus_info_emit_app_health_status
#undef nhm_dbus_info_complete_register_app_status
#undef nhm_dbus_info_complete_read_app_statistics
#undef nhm_dbus_info_complete_read_statistics
#undef nhm_dbus_info_complete_request_node_restart
#undef g_bus_own_name
#undef g_dbus_interface_skeleton_export
#undef g_signal_connect_data
#undef g_getenv
#undef g_timeout_add
#undef sd_notify
#undef nhm_data_init
#undef nhm_data_deinit
#undef nhm_data_read_node
#undef nhm_data_write_node
#undef nhm_data_read_shutdown_flag
#undef nhm_data_write_shutdown_flag
#undef nhm_data_free_lc
#undef nhm_nsm_connect
#undef nhm_nsm_register_app_status
#undef nhm_nsm_request_restart
#undef nhm_nsm_disconnect
#undef nhm_config_load
#undef nhm_config_free
#undef nhm_userland_start
#undef nhm_userland_stop
#undef nhm_data_lock_persistence

#endif /* NHM_MAIN_TEST_H */
