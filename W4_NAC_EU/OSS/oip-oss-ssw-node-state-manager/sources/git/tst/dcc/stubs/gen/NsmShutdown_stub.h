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

#ifndef NSM_SHUTDOWN_STUB_H
#define NSM_SHUTDOWN_STUB_H

#include "../../../../gen/NsmShutdown.h"
#include <glib.h>

extern gboolean      nsm_shutdown_complete_un_register_shutdown_client_called;
extern gint          nsm_shutdown_complete_un_register_shutdown_client_error_code;
extern gboolean      nsm_shutdown_complete_lifecycle_request_complete_called;
extern gboolean      nsm_shutdown_complete_register_shutdown_client_called;
extern gboolean      nsm_shutdown_emit_lifecycle_request_called;
extern NsmShutdown*  nsm_shutdown_skeleton_new_return;
extern gboolean      nsm_shutdown_skeleton_new_called;


void nsm_shutdown_complete_un_register_shutdown_client_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);


void nsm_shutdown_complete_lifecycle_request_complete_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode);


void nsm_shutdown_complete_register_shutdown_client_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    const gchar *ClientId,
    gint ErrorCode);


void nsm_shutdown_emit_lifecycle_request_stub (
    NsmShutdown *object,
    const gchar *arg_ClientPath,
    guint arg_ShutdownMode);


NsmShutdown *nsm_shutdown_skeleton_new_stub (void);

#endif /* NSM_SHUTDOWN_STUB_H */
