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

#ifndef NSM_LC_CLIENT_OLD_DBUS_TEST_H
#define NSM_LC_CLIENT_OLD_DBUS_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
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

#define g_timeout_add                                        g_timeout_add_stub
#define g_object_unref                                       g_object_unref_stub
#define g_signal_connect_data                                             g_signal_connect_data_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)

#define g_source_remove                                         g_source_remove_stub
#define nsm_lc_client_unregister                                  nsm_lc_client_unregister_stub
#define nsm_lc_client_dbus_common_remove_bus_watch                nsm_lc_client_dbus_common_remove_bus_watch_stub
#define nsm_lc_client_complete                                    nsm_lc_client_complete_stub
#define nsm_lc_client_dbus_common_get_app                         nsm_lc_client_dbus_common_get_app_stub
#define nsm_lc_client_register                                    nsm_lc_client_register_stub
#define nsm_lc_dbus_client_common_add_bus_watch                   nsm_lc_dbus_client_common_add_bus_watch_stub
#define g_object_ref                                              g_object_ref_stub
#define node_state_consumer_complete_un_register_shutdown_client                        node_state_consumer_complete_un_register_shutdown_client_stub
#define node_state_consumer_complete_register_shutdown_client                           node_state_consumer_complete_register_shutdown_client_stub
#define node_state_consumer_complete_lifecycle_request_complete                         node_state_consumer_complete_lifecycle_request_complete_stub
#define nsm_lc_client_set_mode_and_timeout                                              nsm_lc_client_set_mode_and_timeout_stub
#define g_dbus_connection_call                                                          g_dbus_connection_call_stub
#define g_cancellable_new                                                               g_cancellable_new_stub
#define g_cancellable_cancel                                                            g_cancellable_cancel_stub
#define g_dbus_connection_call_finish                                                   g_dbus_connection_call_finish_stub
#undef  G_GNUC_UNUSED
#define G_GNUC_UNUSED

#include "../../src/nsm-lc-client-old-dbus.c"

#undef G_GNUC_UNUSED
#undef g_dbus_connection_call_finish
#undef g_cancellable_cancel
#undef g_cancellable_new
#undef g_dbus_connection_call
#undef nsm_lc_client_set_mode_and_timeout
#undef node_state_consumer_complete_lifecycle_request_complete
#undef node_state_consumer_complete_register_shutdown_client
#undef node_state_consumer_complete_un_register_shutdown_client
#undef g_object_ref
#undef nsm_lc_dbus_client_common_add_bus_watch
#undef nsm_lc_client_register
#undef nsm_lc_client_dbus_common_get_app
#undef nsm_lc_client_complete
#undef nsm_lc_client_dbus_common_remove_bus_watch
#undef nsm_lc_client_unregister
#undef g_source_remove
#undef g_signal_connect_data
#undef g_object_unref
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

#endif  //NSM_LC_CLIENT_OLD_DBUS_TEST_H
