#ifndef NHM_USERLAND_H
#define NHM_USERLAND_H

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

/* Own header files                       */
#include "nhm-config.h" /* Use NHM config */

/* System header files                    */
#include <glib.h>       /* gtypes         */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

/* Definition for the callback invoked when a userland check fails */
typedef void (*NhmUserlandFailedCb)(void);


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

void nhm_userland_start(NhmConfigUserland   *cfg,
                        NhmUserlandFailedCb  failed_cb);
void nhm_userland_stop(void);

#endif /* NHM_USERLAND_H */
