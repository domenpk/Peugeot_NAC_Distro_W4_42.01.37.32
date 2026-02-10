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

#include "nsm-session_stub.h"
#include <glib.h>
#include <gio/gio.h>
#include <string.h>

gboolean          nsm_session_init_called                = FALSE;
GMutex           *nsm_states_set_node_to_shutdown_mutex  = NULL;
GCond            *nsm_states_set_node_to_shutdown_cond   = NULL;
gboolean          nsm_states_set_node_to_shutdown_called = FALSE;
NsmSession_s     *nsm_session_get_state_session          = NULL;
NsmErrorStatus_e  nsm_session_get_state_return           = NsmErrorStatus_NotSet;
NsmErrorStatus_e  nsm_session_set_state_return           = NsmErrorStatus_NotSet;
NsmErrorStatus_e  nsm_session_register_return            = NsmErrorStatus_NotSet;
NsmErrorStatus_e  nsm_session_unregister_return          = NsmErrorStatus_NotSet;

/**
 * nsm_session_init_stub:
 *
 * Stub for nsm_session_init().
 */
void nsm_session_init_stub(void)
{
  nsm_session_init_called = TRUE;
}


/**
 * nsm_session_connect_signals_stub:
 *
 * Stub for nsm_session_connect_signals().
 */
void nsm_session_connect_signals_stub(NodeStateConsumer *consumer)
{
}


/**
 * nsm_session_deinit_stub:
 *
 * Stub for nsm_session_deinit().
 */
void nsm_session_deinit_stub(void)
{
}


/**
 * nsm_session_disable_for_app_stub:
 *
 * Stub for nsm_session_disable_for_app().
 */
void nsm_session_disable_for_app_stub(const gchar *app_name)
{
}


/**
 * nsm_states_set_node_to_shutdown_stub:
 *
 * Stub for nsm_states_set_node_to_shutdown().
 */
void nsm_states_set_node_to_shutdown_stub(void)
{
  g_mutex_lock(nsm_states_set_node_to_shutdown_mutex);
  nsm_states_set_node_to_shutdown_called = TRUE;
  g_cond_signal(nsm_states_set_node_to_shutdown_cond);
  g_mutex_unlock(nsm_states_set_node_to_shutdown_mutex);
}


/**
 * nsm_session_set_state_stub:
 *
 * Stub for nsm_session_set_state().
 */
NsmErrorStatus_e nsm_session_set_state_stub      (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine)
{
  return nsm_session_set_state_return;
}


/**
 * nsm_session_register_stub:
 *
 * Stub for nsm_session_register().
 */
NsmErrorStatus_e nsm_session_register_stub       (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine)
{
  return nsm_session_register_return;
}


/**
 * nsm_session_unregister_stub:
 *
 * Stub for nsm_session_unregister().
 */
NsmErrorStatus_e nsm_session_unregister_stub     (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine)
{
  return nsm_session_unregister_return;
}


/**
 * nsm_session_get_state_stub:
 *
 * Stub for nsm_session_get_state().
 */
NsmErrorStatus_e nsm_session_get_state_stub      (NsmSession_s *session)
{
  if((session != NULL) && (nsm_session_get_state_session != NULL))
  {
    memcpy(session, nsm_session_get_state_session, sizeof(NsmSession_s));
  }
  return nsm_session_get_state_return;
}
