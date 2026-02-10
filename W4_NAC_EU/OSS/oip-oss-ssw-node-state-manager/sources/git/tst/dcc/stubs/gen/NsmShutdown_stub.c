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

#include "NsmShutdown_stub.h"
#include <glib.h>

gboolean      nsm_shutdown_complete_un_register_shutdown_client_called     = FALSE;
gint          nsm_shutdown_complete_un_register_shutdown_client_error_code = 0;
gboolean      nsm_shutdown_complete_lifecycle_request_complete_called      = FALSE;
gboolean      nsm_shutdown_complete_register_shutdown_client_called        = FALSE;
gboolean      nsm_shutdown_emit_lifecycle_request_called                   = FALSE;
NsmShutdown*  nsm_shutdown_skeleton_new_return                             = NULL;
gboolean      nsm_shutdown_skeleton_new_called                             = FALSE;


void nsm_shutdown_complete_un_register_shutdown_client_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  nsm_shutdown_complete_un_register_shutdown_client_called = TRUE;
  nsm_shutdown_complete_un_register_shutdown_client_error_code = ErrorCode;
}


void nsm_shutdown_complete_lifecycle_request_complete_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    gint ErrorCode)
{
  nsm_shutdown_complete_lifecycle_request_complete_called = TRUE;
}


void nsm_shutdown_complete_register_shutdown_client_stub (
    NsmShutdown *object,
    GDBusMethodInvocation *invocation,
    const gchar *ClientId,
    gint ErrorCode)
{
  nsm_shutdown_complete_register_shutdown_client_called = TRUE;
}


void nsm_shutdown_emit_lifecycle_request_stub (
    NsmShutdown *object,
    const gchar *arg_ClientPath,
    guint arg_ShutdownMode)
{
  nsm_shutdown_emit_lifecycle_request_called = TRUE;
}


NsmShutdown *nsm_shutdown_skeleton_new_stub (void)
{
  nsm_shutdown_skeleton_new_called = TRUE;
  return nsm_shutdown_skeleton_new_return;
}
