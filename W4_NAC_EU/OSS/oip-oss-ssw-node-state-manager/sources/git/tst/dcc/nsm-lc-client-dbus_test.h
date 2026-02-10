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

#ifndef NSM_LC_CLIENT_DBUS_TEST_H
#define NSM_LC_CLIENT_DBUS_TEST_H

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
#define dlt_log_string                                       dlt_log_string_stub

#define g_dbus_interface_skeleton_export                     g_dbus_interface_skeleton_export_stub
#define g_object_unref                                       g_object_unref_stub
#define g_signal_connect_data                                g_signal_connect_data_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)

#define g_hash_table_destroy                                    g_hash_table_destroy_stub
#define g_hash_table_new_full                                   g_hash_table_new_full_stub
#define g_hash_table_insert                                     g_hash_table_insert_stub
#define g_hash_table_lookup                                     g_hash_table_lookup_stub
#define g_hash_table_remove                                     g_hash_table_remove_stub
#define nsm_lc_client_unregister                                  nsm_lc_client_unregister_stub
#define nsm_lc_client_dbus_common_remove_bus_watch                nsm_lc_client_dbus_common_remove_bus_watch_stub
#define nsm_shutdown_complete_un_register_shutdown_client         nsm_shutdown_complete_un_register_shutdown_client_stub
#define nsm_lc_client_complete                                    nsm_lc_client_complete_stub
#define nsm_shutdown_complete_lifecycle_request_complete          nsm_shutdown_complete_lifecycle_request_complete_stub
#define nsm_lc_client_dbus_common_get_app                         nsm_lc_client_dbus_common_get_app_stub
#define nsm_lc_client_register                                    nsm_lc_client_register_stub
#define nsm_shutdown_complete_register_shutdown_client            nsm_shutdown_complete_register_shutdown_client_stub
#define nsm_lc_dbus_client_common_add_bus_watch                   nsm_lc_dbus_client_common_add_bus_watch_stub
#define nsm_shutdown_skeleton_new                                 nsm_shutdown_skeleton_new_stub
#define nsm_shutdown_emit_lifecycle_request                       nsm_shutdown_emit_lifecycle_request_stub
#define g_dbus_method_invocation_get_sender                       g_dbus_method_invocation_get_sender_stub
#define g_object_ref                                              g_object_ref_stub
#undef  G_DBUS_INTERFACE_SKELETON
#define G_DBUS_INTERFACE_SKELETON(X)                              (GDBusInterfaceSkeleton*)(X)

#include "../../src/nsm-lc-client-dbus.c"

#undef G_DBUS_INTERFACE_SKELETON
#undef g_object_ref
#undef g_dbus_method_invocation_get_sender
#undef nsm_shutdown_emit_lifecycle_request
#undef nsm_shutdown_skeleton_new
#undef nsm_lc_dbus_client_common_add_bus_watch
#undef nsm_shutdown_complete_register_shutdown_client
#undef nsm_lc_client_register
#undef nsm_lc_client_dbus_common_get_app
#undef nsm_shutdown_complete_lifecycle_request_complete
#undef nsm_lc_client_complete
#undef nsm_shutdown_complete_un_register_shutdown_client
#undef nsm_lc_client_dbus_common_remove_bus_watch
#undef nsm_lc_client_unregister
#undef g_hash_table_remove
#undef g_hash_table_lookup
#undef g_hash_table_insert
#undef g_hash_table_new_full
#undef g_hash_table_destroy
#undef g_signal_connect_data
#undef g_object_unref
#undef g_dbus_interface_skeleton_export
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
#undef dlt_log_string

#endif
