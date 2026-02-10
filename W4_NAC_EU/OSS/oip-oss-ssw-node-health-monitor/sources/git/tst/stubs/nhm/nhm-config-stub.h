#ifndef NHM_CONFIG_STUB_H
#define NHM_CONFIG_STUB_H

/* NHM - NodeHealthMonitor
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

/* Component header files                               */
#include "../../../src/nhm-config.h" /* Original header */


/*******************************************************************************
*
* Exported variables
*
*******************************************************************************/

extern NhmConfigCommon *nhm_config_load_stub_return;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

NhmConfigCommon* nhm_config_load_stub(void);
void             nhm_config_free_stub(NhmConfigCommon *cfg);

#endif /* NHM_CONFIG_STUB_H */
