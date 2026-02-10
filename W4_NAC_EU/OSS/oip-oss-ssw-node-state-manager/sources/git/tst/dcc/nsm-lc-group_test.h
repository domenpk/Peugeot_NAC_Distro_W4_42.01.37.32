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

#ifndef NSM_LC_GROUP_TEST_H
#define NSM_LC_GROUP_TEST_H

#include <glib.h>    /* use gtypes   */
#include <gio/gio.h> /* gdbus      */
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
#define dlt_user_log_write_bool                              dlt_user_log_write_bool_stub
#define dlt_log_string                                       dlt_log_string_stub
#define dlt_user_log_write_raw_formated                      dlt_user_log_write_raw_formated_stub

DLT_DECLARE_CONTEXT(nsm_main_dlt_ctx)

#define G_GNUC_UNUSED
#define CONFDIR
#define nsm_states_set_node_to_shutdown                     nsm_states_set_node_to_shutdown_stub
#define nsm_lc_client_broadcast                             nsm_lc_client_broadcast_stub
#define nsm_lc_client_send                                  nsm_lc_client_send_stub

#include "../../src/nsm-lc-group.c"

#undef nsm_lc_client_send_stub
#undef nsm_lc_client_broadcast
#undef nsm_states_set_node_to_shutdown
#undef G_GNUC_UNUSED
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
#undef dlt_user_log_write_bool
#undef dlt_log_string
#undef dlt_user_log_write_raw_formated

#endif  //NSM_LC_GROUP_TEST_H
