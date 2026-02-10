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

#include "nsm-data_stub.h"
#include <glib.h>

gboolean nsm_data_deinit_called = FALSE;
gboolean nsm_data_called        = FALSE;

/**
 * nsm_data_deinit_stub:
 *
 * Stub for nsm_data_deinit().
 */
void nsm_data_deinit_stub(void)
{
  nsm_data_deinit_called = TRUE;
}


/**
 * nsm_data_init_stub:
 *
 * Stub for nsm_data_init().
 */
void nsm_data_init_stub(void)
{
  nsm_data_called = TRUE;
}
