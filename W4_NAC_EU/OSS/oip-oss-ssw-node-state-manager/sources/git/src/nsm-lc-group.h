#ifndef NSM_LC_GROUP_H
#define NSM_LC_GROUP_H

/* nsm-lc-group.h - NodeStateManager shutdown group management.
 *
 * Functions to manage groups of Lifecycle clients
 *
 * Author: Liviu Ciocanta <Liviu.Ciocanta@continental-corporation.com>
 *
 * Copyright (C) 2016 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files           */
#include <glib.h> /* Use gtypes */

/* Own header files */
#include "nsm-lc.h"
#include "nsm-lc-types.h"
#include "NodeStateTypes.h"


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

typedef enum
{
  NSM_SHUTDOWNGROUP_PARALLEL,
  NSM_SHUTDOWNGROUP_SEQUENTIAL
} NsmLcGroupOrder;

struct _NsmLcGroup
{
    gchar            *name;
    GList            *before;
    GList            *after;
    NsmLcGroupOrder   order;
    guint             shutdown_timeout;
    guint             fast_shutdown_timeout;
    guint             max_client_timeout_value;

    GThread          *thread;
    GMutex           *mutex_group;
    GCond            *cond_group;
    gboolean          job_done;

    GList            *clients;
    GMutex           *mutex_clients;
    GCond            *cond_clients;

    GSource          *src_timeout;
    gboolean          timeout_expired;
    gboolean          reprocess_clients;
};


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/
NsmErrorStatus_e   nsm_lc_group_add_client(const gchar *group_name, NsmLcClient *client);

NsmErrorStatus_e   nsm_lc_group_remove_client(NsmLcClient* client);
NsmErrorStatus_e   nsm_lc_group_complete_client(NsmLcClient* client);

void               nsm_lc_group_init(void);
void               nsm_lc_group_deinit(void);

NsmErrorStatus_e   nsm_lc_group_load_all(void);
NsmErrorStatus_e   nsm_lc_group_set_mode(const guint mode);

#endif /* NSM_LC_GROUP_H */
