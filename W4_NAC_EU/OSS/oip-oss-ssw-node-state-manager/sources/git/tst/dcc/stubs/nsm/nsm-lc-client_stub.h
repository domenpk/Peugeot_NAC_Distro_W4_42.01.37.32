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

#ifndef NSM_LC_CLIENT_STUB_H
#define NSM_LC_CLIENT_STUB_H

#include "NodeStateTypes.h"
#include <glib.h>
#include "../../../../src/nsm-lc-group.h"

typedef struct
{
  NsmLcClient *client;
  guint  mode;
}NsmLcClientSendDataStruct;


extern gboolean          nsm_lc_client_init_called;
extern NsmErrorStatus_e  nsm_lc_client_init_return;
extern gboolean          nsm_lc_client_deinit_called;
extern NsmErrorStatus_e  nsm_lc_client_deinit_return;
extern gboolean          nsm_lc_client_unregister_called;
extern NsmErrorStatus_e  nsm_lc_client_unregister_return;
extern guint             nsm_lc_client_unregister_new_modes;
extern gboolean          nsm_lc_client_complete_called;
extern gchar*            nsm_lc_client_complete_id;
extern NsmErrorStatus_e  nsm_lc_client_complete_return;
extern gboolean          nsm_lc_client_register_called;
extern NsmErrorStatus_e  nsm_lc_client_register_return;
extern gboolean          nsm_lc_client_set_mode_and_timeout_called;
extern NsmErrorStatus_e  nsm_lc_client_set_mode_and_timeout_return;
extern gboolean          nsm_lc_client_broadcast_called;
extern NsmErrorStatus_e  nsm_lc_client_broadcast_return;
extern gboolean          nsm_lc_client_send_called;
extern NsmErrorStatus_e  nsm_lc_client_send_return;
extern GThreadFunc       nsm_lc_client_send_thread_func;


NsmErrorStatus_e nsm_lc_client_init_stub(void);
NsmErrorStatus_e nsm_lc_client_deinit_stub(void);
NsmErrorStatus_e nsm_lc_client_unregister_stub(const gchar *client_id, const guint modes, guint *new_modes);
NsmErrorStatus_e nsm_lc_client_complete_stub(const gchar *client_id, const NsmErrorStatus_e  status);
NsmErrorStatus_e nsm_lc_client_register_stub  (const gchar            *group_name,
                                               const guint             timeout,
                                               const guint             mode,
                                               const gchar            *app_name,
                                               gchar                 **client_id);
NsmErrorStatus_e nsm_lc_client_set_mode_and_timeout_stub(const gchar            *client_id,
                                                         const guint             add_modes,
                                                         const guint             timeout,
                                                         guint                  *new_modes);
NsmErrorStatus_e nsm_lc_client_broadcast_stub(const NsmLcGroup* group, const guint       mode);
NsmErrorStatus_e nsm_lc_client_send_stub(NsmLcClient *client, const guint  mode);

#endif
