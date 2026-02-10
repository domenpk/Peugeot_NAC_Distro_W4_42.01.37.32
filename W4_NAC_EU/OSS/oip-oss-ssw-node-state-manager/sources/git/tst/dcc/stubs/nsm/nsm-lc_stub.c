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

#include "nsm-lc_stub.h"

#include "NodeStateTypes.h"
#include <glib.h>

gboolean nsm_lc_init_called = FALSE;
NsmErrorStatus_e nsm_lc_init_return = NsmErrorStatus_NotSet;

/**
 * nsm_lc_init_stub:
 *
 * Stub for nsm_lc_init().
 */
NsmErrorStatus_e nsm_lc_init_stub(void)
{
  nsm_lc_init_called = TRUE;
  return nsm_lc_init_return;
}
