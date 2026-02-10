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

#include "nsm-nsmc_stub.h"
#include <glib.h>

gboolean            nsm_nsmc_load_machine_return = FALSE;
gboolean            nsm_nsmc_load_machine_called = FALSE;
gboolean            nsm_nsmc_init_machine_called = FALSE;
gboolean            nsm_nsmc_init_machine_return = FALSE;
gpointer            nsm_nsmc_set_data_data       = NULL;
gboolean            nsm_nsmc_set_data_called     = FALSE;
NsmErrorStatus_e    nsm_nsmc_set_data_return     = NsmErrorStatus_NotSet;

/**
 * nsm_nsmc_load_machine_stub:
 *
 * Stub for nsm_nsmc_load_machine().
 */
gboolean nsm_nsmc_load_machine_stub(void)
{
  nsm_nsmc_load_machine_called = TRUE;
  return nsm_nsmc_load_machine_return;
}


/**
 * nsm_nsmc_connect_signals_stub:
 *
 * Stub for nsm_nsmc_connect_signals().
 */
void nsm_nsmc_connect_signals_stub(NodeStateLifecycleControl *control,
                                   NodeStateConsumer         *consumer)
{
}


/**
 * nsm_nsmc_init_machine_stub:
 *
 * Stub for nsm_nsmc_init_machine().
 */
gboolean nsm_nsmc_init_machine_stub(void)
{
  nsm_nsmc_init_machine_called = TRUE;
  return nsm_nsmc_init_machine_return;
}


/**
 * nsm_nsmc_unload_machine_stub:
 *
 * Stub for nsm_nsmc_unload_machine().
 */
gboolean nsm_nsmc_unload_machine_stub(void)
{
  return TRUE;
}

/**
 * nsm_nsmc_set_data_stub:
 *
 * Stub for nsm_nsmc_set_data().
 */
NsmErrorStatus_e nsm_nsmc_set_data_stub(NsmDataType_e data_type, gpointer data, guint data_len)
{
  nsm_nsmc_set_data_data = data;
  nsm_nsmc_set_data_called = TRUE;
  return nsm_nsmc_set_data_return;
}
