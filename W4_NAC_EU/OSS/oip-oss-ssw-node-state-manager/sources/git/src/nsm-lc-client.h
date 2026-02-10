#ifndef NSM_LC_CLIENT_H
#define NSM_LC_CLIENT_H

/* NSM- NodeStateManager
 *
 * Functions to manage Lifecycle (shutdown) clients
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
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

/* System header files          */
#include <glib.h> /* Use gtypes */

/* Own header files */
#include "NodeStateTypes.h" /* Error values from NSM */
#include "nsm-lc-types.h"   /* Know lc groups        */
#include "nsm-lc.h"         /* Shutdown states       */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/


/**
 * NsmLcClient:
 * @id: ID of the client. Used as first parameter in dbus signal to start
 * specific client.
 * @group: Group to which the client belongs
 * @state: State in which the client currently is.
 * @mode:  Shutdown mode for which the client registered.
 * @timeout:   Timeout with which the client registered.
 * @tm_source: Timeout source for a pending LifecycleRequest.
 *
 * The structure represents a Lifecycle client with all registers settings and
 * runtime variables.
 */
struct _NsmLcClient
{
  gchar      *id;
  NsmLcGroup *group;
  guint       mode_registered;
  guint       mode_requested;
  guint       mode_confirmed;
  guint       timeout;
  gchar      *app;
  guint       tm_source;
};


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NsmErrorStatus_e nsm_lc_client_init                (void);
NsmErrorStatus_e nsm_lc_client_register            (const gchar            *group_name,
                                                    const guint             timeout,
                                                    const guint             mode,
                                                    const gchar            *app_name,
                                                    gchar                 **client_id);
NsmErrorStatus_e nsm_lc_client_set_mode_and_timeout(const gchar            *client_id,
                                                    const guint             add_modes,
                                                    const guint             timeout,
                                                    guint                  *new_modes);
NsmErrorStatus_e nsm_lc_client_complete            (const gchar            *client_id,
                                                    const NsmErrorStatus_e  status);
NsmErrorStatus_e nsm_lc_client_broadcast           (const NsmLcGroup*       group,
                                                    const guint             mode);
NsmErrorStatus_e nsm_lc_client_send                (NsmLcClient            *client,
                                                    const guint             mode);
NsmErrorStatus_e nsm_lc_client_unregister          (const gchar            *client_id,
                                                    const guint             modes,
                                                    guint                  *new_modes);
NsmErrorStatus_e nsm_lc_client_deinit              (void);

#endif /* NSM_LC_CLIENT_H */

