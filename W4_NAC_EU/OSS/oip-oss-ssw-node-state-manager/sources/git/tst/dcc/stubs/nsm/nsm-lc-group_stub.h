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

#ifndef NSM_LC_GROUP_STUB_H
#define NSM_LC_GROUP_STUB_H

#include "NodeStateTypes.h"
#include "../../../../src/nsm-lc-types.h"
#include <glib.h>

extern gboolean          nsm_lc_group_init_called;
extern gboolean          nsm_lc_group_deinit_called;
extern NsmErrorStatus_e  nsm_lc_group_load_all_return;
extern gboolean          nsm_lc_group_load_all_called;
extern NsmErrorStatus_e  nsm_lc_group_remove_client_return;
extern gboolean          nsm_lc_group_remove_client_called;
extern NsmErrorStatus_e  nsm_lc_group_add_client_return;
extern gboolean          nsm_lc_group_add_client_called;
extern NsmLcClient*      nsm_lc_group_add_client_client;
extern NsmErrorStatus_e  nsm_lc_group_complete_client_return;
extern gboolean          nsm_lc_group_complete_client_called;
extern NsmErrorStatus_e  nsm_lc_group_set_mode_return;
extern gboolean          nsm_lc_group_set_mode_called;


void nsm_lc_group_init_stub  (void);
void nsm_lc_group_deinit_stub(void);
NsmErrorStatus_e nsm_lc_group_remove_client_stub(NsmLcClient* client);
NsmErrorStatus_e nsm_lc_group_add_client_stub(const gchar *group_name, NsmLcClient *client);
NsmErrorStatus_e nsm_lc_group_complete_client_stub(NsmLcClient* client);
NsmErrorStatus_e nsm_lc_group_set_mode_stub(const guint mode);

#endif
