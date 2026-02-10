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

/* Component header files                                 */
#include "nhm-userland-stub.h"         /* Own header      */
#include "../../../src/nhm-userland.h" /* Original header */
#include "../../../src/nhm-config.h"   /* Use NHM config  */

/* System header files                                    */
#include <glib.h>                      /* gtypes          */


/******************************************************************************
*
* Interfaces. Exported functions
*
******************************************************************************/


/**
 * nhm_userland_start_stub:
 *
 * Stub for nhm_userland_start().
 */
void
nhm_userland_start_stub(NhmConfigUserland   *cfg,
                        NhmUserlandFailedCb  failed_cb)
{

}


/**
 * nhm_userland_stop_stub:
 *
 * Stub for nhm_userland_stop().
 */
void
nhm_userland_stop_stub(void)
{

}
