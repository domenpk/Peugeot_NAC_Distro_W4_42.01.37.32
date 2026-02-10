/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */


/******************************************************************************
*
* Header includes
*
******************************************************************************/

/* Internal header files                             */
#include "nhm-nsm-stub.h"         /* Own header      */
#include "../../../src/nhm-nsm.h" /* Original header */

/* System header files                               */
#include <glib.h>                  /* gtypes         */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

gboolean nhm_nsm_connect_stub_return         = FALSE;
gboolean nhm_nsm_request_restart_stub_called = FALSE;


/******************************************************************************
*
* Interfaces. Exported functions
*
******************************************************************************/

/**
 * nhm_nsm_connect_stub:
 *
 * Stub for nhm_nsm_connect()
 */
gboolean
nhm_nsm_connect_stub(NhmNsmLcRequestCb on_lc_request)
{
  return nhm_nsm_connect_stub_return;
}


/**
 * nhm_nsm_register_app_status_stub:
 *
 * Stub for nhm_nsm_register_app_status()
 */
void
nhm_nsm_register_app_status_stub(const gchar *name,
                                 gboolean     status)
{

}


/**
 * nhm_nsm_request_restart_stub:
 *
 * Stub for nhm_nsm_request_restart()
 */
void
nhm_nsm_request_restart_stub(NsmRestartReason_e     reason,
                             guint                  type,
                             NhmNsmRequestRestartCb cb,
                             gpointer               user_data)
{
  nhm_nsm_request_restart_stub_called        = TRUE;
}


/**
 * nhm_nsm_disconnect_stub:
 *
 * Stub for nhm_nsm_disconnect()
 */
void
nhm_nsm_disconnect_stub(void)
{

}
