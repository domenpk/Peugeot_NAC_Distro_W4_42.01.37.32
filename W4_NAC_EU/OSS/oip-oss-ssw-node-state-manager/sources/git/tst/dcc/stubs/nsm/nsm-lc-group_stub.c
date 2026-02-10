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

#include "nsm-lc-group_stub.h"

#include "NodeStateTypes.h"
#include <glib.h>

gboolean          nsm_lc_group_init_called            = FALSE;
gboolean          nsm_lc_group_deinit_called          = FALSE;
NsmErrorStatus_e  nsm_lc_group_load_all_return        = NsmErrorStatus_NotSet;
gboolean          nsm_lc_group_load_all_called        = FALSE;
NsmErrorStatus_e  nsm_lc_group_remove_client_return   = NsmErrorStatus_NotSet;
gboolean          nsm_lc_group_remove_client_called   = FALSE;
NsmErrorStatus_e  nsm_lc_group_add_client_return      = NsmErrorStatus_NotSet;
gboolean          nsm_lc_group_add_client_called      = FALSE;
NsmLcClient*      nsm_lc_group_add_client_client      = NULL;
NsmErrorStatus_e  nsm_lc_group_complete_client_return = NsmErrorStatus_NotSet;
gboolean          nsm_lc_group_complete_client_called = FALSE;
NsmErrorStatus_e  nsm_lc_group_set_mode_return        = NsmErrorStatus_NotSet;
gboolean          nsm_lc_group_set_mode_called        = TRUE;

/**
 * nsm_lc_group_init_stub:
 *
 * Stub for nsm_lc_group_init().
 */
void nsm_lc_group_init_stub(void)
{
  nsm_lc_group_init_called = TRUE;
}


/**
 * nsm_lc_group_deinit_stub:
 *
 * Stub for nsm_lc_group_deinit().
 */
void nsm_lc_group_deinit_stub(void)
{
  nsm_lc_group_deinit_called = TRUE;
}


/**
 * nsm_lc_group_load_all_stub:
 *
 * Stub for nsm_lc_group_load_all().
 */
NsmErrorStatus_e nsm_lc_group_load_all_stub(void)
{
  nsm_lc_group_load_all_called = TRUE;
  return nsm_lc_group_load_all_return;
}


/**
 * nsm_lc_group_remove_client_stub:
 *
 * Stub for nsm_lc_group_remove_client().
 */
NsmErrorStatus_e nsm_lc_group_remove_client_stub(NsmLcClient* client)
{
  nsm_lc_group_remove_client_called = TRUE;
  return nsm_lc_group_remove_client_return;
}

/**
 * nsm_lc_group_add_client_stub:
 *
 * Stub for nsm_lc_group_add_client().
 */
NsmErrorStatus_e nsm_lc_group_add_client_stub(const gchar *group_name, NsmLcClient *client)
{
  nsm_lc_group_add_client_client = client;
  nsm_lc_group_add_client_called = TRUE;
  return nsm_lc_group_add_client_return;
}


/**
 * nsm_lc_group_complete_client_stub:
 *
 * Stub for nsm_lc_group_complete_client().
 */
NsmErrorStatus_e nsm_lc_group_complete_client_stub(NsmLcClient* client)
{
  nsm_lc_group_complete_client_called = TRUE;
  return nsm_lc_group_complete_client_return;
}


/**
 * nsm_lc_group_set_mode_stub:
 *
 * Stub for nsm_lc_group_set_mode().
 */
NsmErrorStatus_e nsm_lc_group_set_mode_stub(const guint mode)
{
  nsm_lc_group_set_mode_called = TRUE;
  return nsm_lc_group_set_mode_return;
}
