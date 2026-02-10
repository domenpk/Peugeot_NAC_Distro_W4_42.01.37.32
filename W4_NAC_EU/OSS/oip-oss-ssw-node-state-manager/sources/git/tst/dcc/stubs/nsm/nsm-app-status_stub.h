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

#ifndef NSM_APP_STATUS_STUB_H
#define NSM_APP_STATUS_STUB_H

#include "../../../../gen/NodeStateConsumer.h"
#include "../../../../gen/NodeStateLifecycleControl.h"

extern gboolean nsm_app_status_connect_signals_called;

void nsm_app_status_connect_signals_stub(NodeStateLifecycleControl *control,
                                         NodeStateConsumer         *consumer);
void nsm_app_status_deinit_stub(void);

#endif
