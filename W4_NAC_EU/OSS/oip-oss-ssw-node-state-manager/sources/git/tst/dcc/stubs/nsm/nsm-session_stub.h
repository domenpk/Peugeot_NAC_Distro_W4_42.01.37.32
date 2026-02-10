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

#ifndef NSM_SESSION_STUB_H
#define NSM_SESSION_STUB_H

#include "NodeStateTypes.h"
#include "../../../../gen/NodeStateConsumer.h"

extern gboolean           nsm_session_init_called;
extern GMutex            *nsm_states_set_node_to_shutdown_mutex;
extern GCond             *nsm_states_set_node_to_shutdown_cond;
extern gboolean           nsm_states_set_node_to_shutdown_called;
extern NsmSession_s      *nsm_session_get_state_session;
extern NsmErrorStatus_e   nsm_session_get_state_return;
extern NsmErrorStatus_e   nsm_session_set_state_return;
extern NsmErrorStatus_e   nsm_session_register_return;
extern NsmErrorStatus_e   nsm_session_unregister_return;

void nsm_session_init_stub(void);
void nsm_session_connect_signals_stub(NodeStateConsumer *consumer);
void nsm_session_deinit_stub(void);
void nsm_session_disable_for_app_stub(const gchar *app_name);
void nsm_states_set_node_to_shutdown_stub(void);
NsmErrorStatus_e nsm_session_set_state_stub      (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
NsmErrorStatus_e nsm_session_register_stub       (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
NsmErrorStatus_e nsm_session_unregister_stub     (NsmSession_s *session,
                                             gboolean      inform_bus,
                                             gboolean      inform_machine);
NsmErrorStatus_e nsm_session_get_state_stub      (NsmSession_s *session);
#endif
