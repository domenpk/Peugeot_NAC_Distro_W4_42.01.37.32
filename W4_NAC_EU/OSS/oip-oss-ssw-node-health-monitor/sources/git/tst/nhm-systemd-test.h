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
 * This header file is used for the NHM systemd unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the test file, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_SYSTEMD_TEST_H
#define NHM_SYSTEMD_TEST_H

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

#define dlt_user_log_write_int \
        dlt_user_log_write_int_stub

#define dlt_user_log_write_uint \
        dlt_user_log_write_uint_stub

#define g_bus_get \
        g_bus_get_stub

#define g_bus_get_finish \
        g_bus_get_finish_stub

#define g_dbus_connection_call_sync \
        g_dbus_connection_call_sync_stub

#define g_dbus_connection_call \
        g_dbus_connection_call_stub

#define g_dbus_connection_call_finish \
        g_dbus_connection_call_finish_stub

#define g_dbus_connection_signal_subscribe \
        g_dbus_connection_signal_subscribe_stub

#define g_dbus_connection_signal_unsubscribe \
        g_dbus_connection_signal_unsubscribe_stub

/* Include the main file. */
#include "../src/nhm-systemd.c"

/* Undefine previous redefinitions */
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_int
#undef dlt_user_log_write_uint

#undef g_bus_get
#undef g_bus_get_finish
#undef g_dbus_connection_call_sync
#undef g_dbus_connection_call
#undef g_dbus_connection_call_finish
#undef g_dbus_connection_signal_subscribe
#undef g_dbus_connection_signal_unsubscribe

#endif /* NHM_SYSTEMD_TEST_H */
