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
 * This header file is used for the nhm-nsm unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the test file, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_NSM_TEST_H
#define NHM_NSM_TEST_H

/* Include stub header files */
#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/gen/nsm-dbus-lc-control-stub.h"
#include "stubs/gen/nsm-dbus-consumer-stub.h"
#include "stubs/nhm/nhm-nsm-stub.h"


/* Redefine some functions to stubs */
#define dlt_user_log_write_start \
        dlt_user_log_write_start_stub

#define dlt_user_log_write_finish \
        dlt_user_log_write_finish_stub

#define dlt_user_log_write_string \
        dlt_user_log_write_string_stub

#define dlt_user_log_write_int \
        dlt_user_log_write_int_stub

#define g_bus_get_sync \
        g_bus_get_sync_stub

#define nsm_dbus_lc_control_proxy_new_sync \
        nsm_dbus_lc_control_proxy_new_sync_stub

#define nsm_dbus_consumer_proxy_new_sync \
        nsm_dbus_consumer_proxy_new_sync_stub

#define g_dbus_interface_skeleton_export \
        g_dbus_interface_skeleton_export_stub

#define g_dbus_connection_get_unique_name \
        g_dbus_connection_get_unique_name_stub

#define nsm_dbus_consumer_call_register_shutdown_client_sync \
        nsm_dbus_consumer_call_register_shutdown_client_sync_stub

#define nsm_dbus_consumer_call_un_register_shutdown_client_sync \
        nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub

#define nsm_dbus_lc_control_call_set_app_health_status \
        nsm_dbus_lc_control_call_set_app_health_status_stub

#define nsm_dbus_lc_control_call_request_node_restart \
        nsm_dbus_lc_control_call_request_node_restart_stub

#define nsm_dbus_lc_control_call_request_node_restart_finish \
        nsm_dbus_lc_control_call_request_node_restart_finish_stub

#define nsm_dbus_lc_consumer_complete_lifecycle_request \
        nsm_dbus_lc_consumer_complete_lifecycle_request_stub

#define nhm_main_exit_mainloop \
        nhm_main_exit_mainloop_stub

/* Include the main file. */
#include "../src/nhm-nsm.c"

/* Undefine previous redefinitions */
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_int
#undef g_bus_get_sync
#undef nsm_dbus_lc_control_proxy_new_sync
#undef nsm_dbus_consumer_proxy_new_sync
#undef g_dbus_interface_skeleton_export
#undef g_dbus_connection_get_unique_name
#undef nsm_dbus_consumer_call_register_shutdown_client_sync
#undef nsm_dbus_consumer_call_un_register_shutdown_client_sync
#undef nsm_dbus_lc_control_call_set_app_health_status
#undef nsm_dbus_lc_control_call_request_node_restart
#undef nsm_dbus_lc_control_call_request_node_restart_finish
#undef nsm_dbus_lc_consumer_complete_lifecycle_request
#undef nhm_main_exit_mainloop

#endif /* NHM_NSM_TEST_H */
