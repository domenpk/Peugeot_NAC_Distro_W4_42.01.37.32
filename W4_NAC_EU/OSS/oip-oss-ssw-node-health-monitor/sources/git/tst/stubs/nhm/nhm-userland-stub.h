#ifndef NHM_USERLAND_STUB_H
#define NHM_USERLAND_STUB_H

/* NHM - NodeHealthMonitor
 *
 * Definitions to control userland observation
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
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

/* Component header files                                 */
#include "../../../src/nhm-userland.h" /* Original header */
#include "../../../src/nhm-config.h"  /* Use NHM config   */


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

void nhm_userland_start_stub(NhmConfigUserland   *cfg,
                             NhmUserlandFailedCb  failed_cb);
void nhm_userland_stop_stub (void);


#endif /* NHM_USERLAND_STUB_H */
