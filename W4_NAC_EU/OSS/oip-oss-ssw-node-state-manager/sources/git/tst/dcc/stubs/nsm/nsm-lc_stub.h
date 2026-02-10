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

#ifndef NSM_LC_STUB_H
#define NSM_LC_STUB_H

#include "NodeStateTypes.h"
#include <glib.h>

extern gboolean nsm_lc_init_called;
extern NsmErrorStatus_e nsm_lc_init_return;

NsmErrorStatus_e nsm_lc_init_stub(void);

#endif
