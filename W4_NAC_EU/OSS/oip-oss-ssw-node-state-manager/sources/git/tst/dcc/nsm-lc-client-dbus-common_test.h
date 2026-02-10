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

#ifndef NSM_LC_CLIENT_DBUS_COMMON_TEST_H
#define NSM_LC_CLIENT_DBUS_COMMON_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nsm/nsm-lc-client-old-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus-common_stub.h"
#include "stubs/nsm/nsm-lc-client_stub.h"
#include "stubs/nsm/nsm-data_stub.h"
#include "stubs/nsm/nsm-lc-group_stub.h"
#include "stubs/gen/NodeStateConsumer_stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nsm/nsm-session_stub.h"
#include "stubs/nsm/nsm-states_stub.h"
#include "stubs/gen/NodeStateLifecycleControl_stub.h"
#include "stubs/pcl/persistence_client_library-stub.h"
#include "stubs/gen/NsmShutdown_stub.h"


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

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)

#define g_bus_unwatch_name                         g_bus_unwatch_name_stub
#define g_list_free_full                           g_list_free_full_stub
#define g_list_prepend                             g_list_prepend_stub
#define g_bus_watch_name_on_connection             g_bus_watch_name_on_connection_stub
#define g_dbus_connection_call_sync                g_dbus_connection_call_sync_stub
#define g_variant_new                              g_variant_new_stub
#define g_variant_get                              g_variant_get_stub
#define g_snprintf                                 g_snprintf_stub
#define g_file_read_link                           g_file_read_link_stub
#define g_variant_unref                            g_variant_unref_stub

#include "../../src/nsm-lc-client-dbus-common.c"

#undef g_variant_unref
#undef g_file_read_link
#undef g_snprintf
#undef g_variant_get
#undef g_variant_new
#undef g_dbus_connection_call_sync
#undef g_bus_watch_name_on_connection
#undef g_list_prepend
#undef g_list_free_full_stub
#undef g_bus_unwatch_name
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

#endif
