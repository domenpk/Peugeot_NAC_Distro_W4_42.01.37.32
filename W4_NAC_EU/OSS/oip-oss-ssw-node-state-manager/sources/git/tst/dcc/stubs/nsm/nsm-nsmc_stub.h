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

#ifndef NSM_NSMC_STUB_H
#define NSM_NSMC_STUB_H

#include <glib.h>
#include "../../../../gen/NodeStateLifecycleControl.h"
#include "../../../../gen/NodeStateConsumer.h"
#include "NodeStateTypes.h"

extern gboolean           nsm_nsmc_load_machine_return;
extern gboolean           nsm_nsmc_load_machine_called;
extern gboolean           nsm_nsmc_init_machine_called;
extern gboolean           nsm_nsmc_init_machine_return;
extern gpointer           nsm_nsmc_set_data_data;
extern gboolean           nsm_nsmc_set_data_called;
extern NsmErrorStatus_e   nsm_nsmc_set_data_return;

gboolean nsm_nsmc_load_machine_stub(void);
void nsm_nsmc_connect_signals_stub(NodeStateLifecycleControl *control,
                                   NodeStateConsumer         *consumer);
gboolean nsm_nsmc_init_machine_stub(void);
gboolean nsm_nsmc_unload_machine_stub(void);

NsmErrorStatus_e nsm_nsmc_set_data_stub(NsmDataType_e data_type, gpointer data, guint data_len);

#endif
