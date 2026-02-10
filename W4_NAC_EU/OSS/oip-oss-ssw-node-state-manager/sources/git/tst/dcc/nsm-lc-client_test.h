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

#ifndef NSM_LC_CLIENT_TEST_H
#define NSM_LC_CLIENT_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nsm/nsm-lc-client-old-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus_stub.h"
#include "stubs/nsm/nsm-data_stub.h"
#include "stubs/nsm/nsm-lc-group_stub.h"
#include "stubs/gen/NodeStateConsumer_stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nsm/nsm-session_stub.h"
#include "stubs/nsm/nsm-states_stub.h"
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

#define g_timeout_add                                        g_timeout_add_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)

#define nsm_lc_group_remove_client                              nsm_lc_group_remove_client_stub
#define nsm_lc_group_add_client                                 nsm_lc_group_add_client_stub
#define nsm_lc_group_complete_client                            nsm_lc_group_complete_client_stub
#define nsm_lc_group_remove_client                              nsm_lc_group_remove_client_stub
#define nsm_lc_client_dbus_send_signal                          nsm_lc_client_dbus_send_signal_stub
#define nsm_lc_client_dbus_common_init                          nsm_lc_client_dbus_common_init_stub
#define nsm_lc_client_dbus_init                                 nsm_lc_client_dbus_init_stub
#define nsm_lc_client_dbus_old_init                             nsm_lc_client_dbus_old_init_stub
#define nsm_lc_client_old_dbus_call                             nsm_lc_client_old_dbus_call_stub
#define g_hash_table_destroy                                    g_hash_table_destroy_stub
#define g_hash_table_new_full                                   g_hash_table_new_full_stub
#define g_hash_table_insert                                     g_hash_table_insert_stub
#define g_hash_table_lookup                                     g_hash_table_lookup_stub
#define g_hash_table_remove                                     g_hash_table_remove_stub
#define g_source_remove                                         g_source_remove_stub
#define nsm_lc_group_complete_client                            nsm_lc_group_complete_client_stub
#define g_list_foreach                                          g_list_foreach_stub

#include "../../src/nsm-lc-client.c"

#undef g_list_foreach
#undef nsm_lc_group_complete_client
#undef g_source_remove
#undef g_hash_table_remove
#undef g_hash_table_lookup
#undef g_hash_table_insert
#undef g_hash_table_new_full
#undef nsm_lc_client_old_dbus_call
#undef nsm_lc_client_dbus_old_init
#undef nsm_lc_client_dbus_init
#undef nsm_lc_client_dbus_common_init
#undef nsm_lc_client_dbus_send_signal
#undef nsm_lc_group_remove_client
#undef nsm_lc_group_complete_client
#undef nsm_lc_group_add_client
#undef nsm_lc_group_remove_client
#undef g_timeout_add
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

#endif //CLIENT_
