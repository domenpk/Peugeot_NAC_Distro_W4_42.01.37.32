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

#ifndef NSM_STATES_TEST_H
#define NSM_STATES_TEST_H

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
#include "stubs/nsm/nsm-lc-client_stub.h"
#include "stubs/nsm/nsm-nsmc_stub.h"
#include "stubs/gen/NodeStateLifecycleControl_stub.h"
#include "stubs/pcl/persistence_client_library-stub.h"
#include "../../gen/NodeStateLifecycleConsumer.h"
#include "../../gen/NodeStateLifecycleControl.h"
#include "NodeStateTypes.h"

#define dlt_register_app                                              dlt_register_app_stub
#define dlt_check_library_version                                     dlt_check_library_version_stub
#define dlt_register_context                                          dlt_register_context_stub
#define dlt_unregister_context                                        dlt_unregister_context_stub
#define dlt_unregister_app                                            dlt_unregister_app_stub
#define dlt_user_log_write_start                                      dlt_user_log_write_start_stub
#define dlt_user_log_write_finish                                     dlt_user_log_write_finish_stub
#define dlt_user_log_write_string                                     dlt_user_log_write_string_stub
#define dlt_user_log_write_int                                        dlt_user_log_write_int_stub
#define dlt_user_log_write_uint                                       dlt_user_log_write_uint_stub
#define node_state_consumer_set_boot_mode                             node_state_consumer_set_boot_mode_stub
#define node_state_consumer_set_shutdown_reason                       node_state_consumer_set_shutdown_reason_stub
#define g_signal_connect_data                                         g_signal_connect_data_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)
DLT_DECLARE_CONTEXT(nsm_nsma_dlt_ctx)

#define node_state_consumer_get_shutdown_reason                       node_state_consumer_get_shutdown_reason_stub
#define node_state_consumer_get_boot_mode                             node_state_consumer_get_boot_mode_stub
#define g_object_ref                                                  g_object_ref_stub
#define nsm_nsmc_set_data                                             nsm_nsmc_set_data_stub
#define pclLifecycleSet                                               pclLifecycleSet_stub
#define nsm_lc_group_set_mode                                         nsm_lc_group_set_mode_stub
#define node_state_consumer_emit_node_state                           node_state_consumer_emit_node_state_stub
#define node_state_lifecycle_control_complete_set_node_state          node_state_lifecycle_control_complete_set_node_state_stub
#define pclKeyReadData                                                pclKeyReadData_stub
#define pclKeyWriteData                                               pclKeyWriteData_stub
#define node_state_consumer_complete_get_node_state                   node_state_consumer_complete_get_node_state_stub
#define nsm_data_init                                                 nsm_data_init_stub
#define node_state_lifecycle_control_complete_set_boot_mode           node_state_lifecycle_control_complete_set_boot_mode_stub
#define node_state_consumer_complete_get_application_mode             node_state_consumer_complete_get_application_mode_stub
#define node_state_consumer_emit_node_application_mode                node_state_consumer_emit_node_application_mode_stub
#define node_state_lifecycle_control_complete_set_application_mode    node_state_lifecycle_control_complete_set_application_mode_stub

#include "../../src/nsm-states.c"

#undef node_state_lifecycle_control_complete_set_application_mode
#undef node_state_consumer_emit_node_application_mode
#undef node_state_consumer_complete_get_application_mode
#undef node_state_lifecycle_control_complete_set_boot_mode
#undef nsm_data_init
#undef node_state_consumer_complete_get_node_state
#undef pclKeyWriteData
#undef pclKeyReadData
#undef node_state_lifecycle_control_complete_set_node_state
#undef node_state_consumer_emit_node_state
#undef nsm_lc_group_set_mode
#undef pclLifecycleSet
#undef nsm_nsmc_set_data
#undef g_object_ref
#undef node_state_consumer_get_boot_mode
#undef node_state_consumer_get_shutdown_reason
#undef g_signal_connect_data
#undef node_state_consumer_set_boot_mode
#undef node_state_consumer_set_shutdown_reason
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

#endif //NSM_STATES_TEST_H
