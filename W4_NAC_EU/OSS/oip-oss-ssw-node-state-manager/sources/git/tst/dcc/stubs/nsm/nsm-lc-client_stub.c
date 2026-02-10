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

#include "nsm-lc-client_stub.h"
#include <stdio.h>
#include "NodeStateTypes.h"
#include <glib.h>
#include "../../../../src/nsm-lc-group.h"
#include "../../../../src/nsm-lc-client.h"
#include "../../../../src/nsm-lc-types.h"


gboolean            nsm_lc_client_init_called                      = FALSE;
NsmErrorStatus_e    nsm_lc_client_init_return                      = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_deinit_called                    = FALSE;
NsmErrorStatus_e    nsm_lc_client_deinit_return                    = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_unregister_called                = FALSE;
NsmErrorStatus_e    nsm_lc_client_unregister_return                = NsmErrorStatus_NotSet;
guint               nsm_lc_client_unregister_new_modes             = 0;
gboolean            nsm_lc_client_complete_called                  = FALSE;
gchar*              nsm_lc_client_complete_id                      = NULL;
NsmErrorStatus_e    nsm_lc_client_complete_return                  = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_register_called                  = FALSE;
NsmErrorStatus_e    nsm_lc_client_register_return                  = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_set_mode_and_timeout_called      = FALSE;
NsmErrorStatus_e    nsm_lc_client_set_mode_and_timeout_return      = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_broadcast_called                 = FALSE;
NsmErrorStatus_e    nsm_lc_client_broadcast_return                 = NsmErrorStatus_NotSet;
gboolean            nsm_lc_client_send_called                      = FALSE;
NsmErrorStatus_e    nsm_lc_client_send_return                      = NsmErrorStatus_NotSet;
GThreadFunc         nsm_lc_client_send_thread_func                 = NULL;

/**
 * nsm_lc_client_init_stub:
 *
 * Stub for nsm_lc_client_init().
 */
NsmErrorStatus_e nsm_lc_client_init_stub(void)
{
  nsm_lc_client_init_called = TRUE;
  return nsm_lc_client_init_return;
}


/**
 * nsm_lc_client_deinit_stub:
 *
 * Stub for nsm_lc_client_deinit().
 */
NsmErrorStatus_e nsm_lc_client_deinit_stub(void)
{
  nsm_lc_client_deinit_called = TRUE;
  return nsm_lc_client_deinit_return;
}


/**
 * nsm_lc_client_unregister_stub:
 *
 * Stub for nsm_lc_client_unregister().
 */
NsmErrorStatus_e nsm_lc_client_unregister_stub(const gchar *client_id, const guint modes, guint *new_modes)
{
  nsm_lc_client_unregister_called = TRUE;
  if(new_modes != NULL)
  {
  *new_modes = nsm_lc_client_unregister_new_modes;
  }
  return nsm_lc_client_unregister_return;
}


/**
 * nsm_lc_client_complete_stub:
 *
 * Stub for nsm_lc_client_complete().
 */
NsmErrorStatus_e nsm_lc_client_complete_stub(const gchar *client_id, const NsmErrorStatus_e  status)
{
  nsm_lc_client_complete_id = (gchar*)client_id;
  nsm_lc_client_complete_called = TRUE;
  return nsm_lc_client_complete_return;
}


/**
 * nsm_lc_client_register_stub:
 *
 * Stub for nsm_lc_client_register().
 */
NsmErrorStatus_e nsm_lc_client_register_stub  (const gchar            *group_name,
                                               const guint             timeout,
                                               const guint             mode,
                                               const gchar            *app_name,
                                               gchar                 **client_id)
{
  nsm_lc_client_register_called = TRUE;
  return nsm_lc_client_register_return;
}


/**
 * nsm_lc_client_set_mode_and_timeout_stub:
 *
 * Stub for nsm_lc_client_set_mode_and_timeout().
 */
NsmErrorStatus_e nsm_lc_client_set_mode_and_timeout_stub(const gchar            *client_id,
                                                         const guint             add_modes,
                                                         const guint             timeout,
                                                         guint                  *new_modes)
{
  nsm_lc_client_set_mode_and_timeout_called = TRUE;
  return nsm_lc_client_set_mode_and_timeout_return;
}


/**
 * nsm_lc_client_broadcast_stub:
 *
 * Stub for nsm_lc_client_broadcast().
 */
NsmErrorStatus_e nsm_lc_client_broadcast_stub(const NsmLcGroup* group, const guint       mode)
{
  nsm_lc_client_broadcast_called = TRUE;
  return nsm_lc_client_broadcast_return;
}


/**
 * nsm_lc_client_send_stub:
 *
 * Stub for nsm_lc_client_send().
 */
NsmErrorStatus_e nsm_lc_client_send_stub(NsmLcClient *client, const guint  mode)
{
  client->mode_requested = mode;
  client->mode_confirmed &= ~mode;
  g_thread_create(nsm_lc_client_send_thread_func, client, FALSE, NULL);
  nsm_lc_client_send_called = TRUE;
  return nsm_lc_client_send_return;
}
