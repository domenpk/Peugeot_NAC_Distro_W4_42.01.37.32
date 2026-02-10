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
 * This header file is used for the nhm-userland unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the test file, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_USERLAND_TEST_H
#define NHM_USERLAND_TEST_H

/* Include stub header files */
#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"


/* Redefine some functions to stubs */
#define dlt_user_log_write_start \
        dlt_user_log_write_start_stub

#define dlt_user_log_write_finish \
        dlt_user_log_write_finish_stub

#define dlt_user_log_write_string \
        dlt_user_log_write_string_stub

#define dlt_user_log_write_uint \
        dlt_user_log_write_uint_stub

#define dlt_user_log_write_int \
        dlt_user_log_write_int_stub

#define g_source_remove \
        g_source_remove_stub

#define g_timeout_add_seconds \
        g_timeout_add_seconds_stub

#define g_spawn_close_pid \
        g_spawn_close_pid_stub

#define g_dbus_connection_new_for_address \
        g_dbus_connection_new_for_address_stub

#define g_dbus_connection_call \
        g_dbus_connection_call_stub

#define g_spawn_async \
        g_spawn_async_stub

#define g_child_watch_add \
        g_child_watch_add_stub

#define g_dir_open \
        g_dir_open_stub

#define g_dir_read_name \
        g_dir_read_name_stub

#define g_file_read_link \
        g_file_read_link_stub

#define g_dir_close \
        g_dir_close_stub

#define g_file_test \
        g_file_test_stub

#define g_dbus_connection_new_for_address_finish \
        g_dbus_connection_new_for_address_finish_stub

#define g_dbus_connection_call_finish \
        g_dbus_connection_call_finish_stub

/* Include the main file. */
#include "../src/nhm-userland.c"

/* Undefine previous redefinitions */
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_uint
#undef dlt_user_log_write_int

#undef g_source_remove
#undef g_timeout_add_seconds
#undef g_spawn_close_pid

#undef g_dbus_connection_new_for_address
#undef g_dbus_connection_call

#undef g_spawn_async
#undef g_child_watch_add

#undef g_dir_open
#undef g_dir_read_name
#undef g_file_read_link
#undef g_dir_close
#undef g_file_test

#undef g_dbus_connection_new_for_address_finish
#undef g_dbus_connection_call_finish

#endif /* NHM_USERLAND_TEST_H */
