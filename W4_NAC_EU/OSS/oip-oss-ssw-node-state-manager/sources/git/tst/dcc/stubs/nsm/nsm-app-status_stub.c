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

#include "nsm-app-status_stub.h"

gboolean nsm_app_status_connect_signals_called = FALSE;

/**
 * nsm_app_status_connect_signals_stub:
 *
 * Stub for nsm_app_status_connect_signals().
 */
void nsm_app_status_connect_signals_stub(NodeStateLifecycleControl *control,
                                         NodeStateConsumer         *consumer)
{
  nsm_app_status_connect_signals_called = TRUE;
}


/**
 * nsm_app_status_deinit_stub:
 *
 * Stub for nsm_app_status_deinit().
 */
void nsm_app_status_deinit_stub(void)
{
}
