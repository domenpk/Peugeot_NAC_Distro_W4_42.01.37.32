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

/* Component header files                               */
#include "nhm-config-stub.h"         /* Own header      */
#include "../../../src/nhm-config.h" /* Original header */

/* System header files                                  */
#include <stddef.h>                  /* NULL            */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

NhmConfigCommon *nhm_config_load_stub_return = NULL;


/******************************************************************************
*
* Interfaces. Exported functions
*
******************************************************************************/

/**
 * nhm_config_load_stub:
 *
 * Stub for nhm_config_load().
 */
NhmConfigCommon*
nhm_config_load_stub(void)
{
  return nhm_config_load_stub_return;
}


/**
 * nhm_config_free_stub:
 *
 * Stub for nhm_config_free().
 */
void
nhm_config_free_stub(NhmConfigCommon *cfg)
{

}
