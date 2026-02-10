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
 * This header file is used for the nhm-config unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the test file, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_CONFIG_TEST_H
#define NHM_CONFIG_TEST_H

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

#define g_key_file_load_from_file \
        g_key_file_load_from_file_stub

#define g_key_file_get_integer \
        g_key_file_get_integer_stub

#define g_key_file_get_string_list \
        g_key_file_get_string_list_stub

/* Include the main file. */
#include "../src/nhm-config.c"

/* Undefine previous redefinitions */
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_uint

#undef g_key_file_load_from_file
#undef g_key_file_get_integer
#undef g_key_file_get_string_list

#endif /* NHM_CONFIG_TEST_H */
