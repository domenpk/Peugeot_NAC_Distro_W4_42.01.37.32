/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/*
 * This header file is used for the NHM data unit test. It:
 *   - Includes headers with stubbed function definitions
 *   - Redefines the name of real functions to the stub names
 *   - Includes the test file, which will be patched to use the stubs
 *   - Undefine stubs, to allow usage of the real functions for the tests
 */

#ifndef NHM_DATA_TEST_H
#define NHM_DATA_TEST_H

/* Include stub header files */
#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/pcl/persistence_client_library-stub.h"
#include "stubs/systemd/sd-daemon-stub.h"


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

#define pclInitLibrary \
        pclInitLibrary_stub

#define pclKeyWriteData \
        pclKeyWriteData_stub

#define pclKeyReadData \
        pclKeyReadData_stub

#define pclFileOpen \
        pclFileOpen_stub

#define pclFileWriteData \
        pclFileWriteData_stub

#define pclFileReadData \
        pclFileReadData_stub

#define pclFileRemove \
        pclFileRemove_stub

#define pclFileClose \
        pclFileClose_stub

#define pclDeinitLibrary \
        pclDeinitLibrary_stub

#define sd_pid_get_unit \
        sd_pid_get_unit_stub

#define pclLifecycleSet \
        pclLifecycleSet_stub

/* Include the main file. */
#include "../src/nhm-data.c"

/* Undefine previous redefinitions */
#undef dlt_user_log_write_start
#undef dlt_user_log_write_finish
#undef dlt_user_log_write_string
#undef dlt_user_log_write_int
#undef dlt_user_log_write_uint

#undef pclInitLibrary
#undef pclKeyWriteData
#undef pclKeyReadData
#undef pclFileOpen
#undef pclFileWriteData
#undef pclFileReadData
#undef pclFileRemove
#undef pclFileClose
#undef pclDeinitLibrary

#undef sd_pid_get_unit

#undef pclLifecycleSet

#endif /* NHM_DATA_TEST_H */
