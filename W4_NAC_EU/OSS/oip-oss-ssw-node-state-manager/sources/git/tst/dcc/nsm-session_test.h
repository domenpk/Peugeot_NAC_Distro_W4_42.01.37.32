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

#ifndef NSM_SESSION_TEST_H
#define NSM_SESSION_TEST_H

#include "stubs/gio/gio-stub.h"
#include "stubs/dlt/dlt-stub.h"
#include "stubs/nsm/nsm-lc-client-old-dbus_stub.h"
#include "stubs/nsm/nsm-lc-client-dbus_stub.h"
#include "stubs/nsm/nsm-data_stub.h"
#include "stubs/nsm/nsm-lc-group_stub.h"
#include "stubs/nsm/nsm-lc-client_stub.h"
#include "stubs/gen/NodeStateConsumer_stub.h"
#include "stubs/systemd/sd-daemon-stub.h"
#include "stubs/nsm/nsm-session_stub.h"
#include "stubs/nsm/nsm-states_stub.h"
#include "stubs/nsm/nsm-lc-client_stub.h"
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

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)
DLT_DECLARE_CONTEXT(nsm_nsma_dlt_ctx)

#define g_signal_connect_data                                                  g_signal_connect_data_stub
#define nsm_nsmc_set_data                                                      nsm_nsmc_set_data_stub
#define node_state_consumer_emit_session_state_changed                         node_state_consumer_emit_session_state_changed_stub
#define node_state_consumer_complete_register_session                          node_state_consumer_complete_register_session_stub
#define node_state_consumer_complete_set_session_state                         node_state_consumer_complete_set_session_state_stub
#define node_state_consumer_complete_get_session_state                         node_state_consumer_complete_get_session_state_stub
#define node_state_consumer_complete_un_register_session                       node_state_consumer_complete_un_register_session_stub
//#undef  G_CALLBACK
//#define G_CALLBACK(X)                                                          ((*GCallback)(X))

#include "../../src/nsm-session.c"

#undef node_state_consumer_complete_un_register_session
#undef node_state_consumer_complete_get_session_state
#undef node_state_consumer_complete_set_session_state
#undef node_state_consumer_complete_register_session
#undef node_state_consumer_emit_session_state_changed
#undef nsm_nsmc_set_data
#undef g_signal_connect_data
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

#endif //NSM_SESSION_TEST_H
