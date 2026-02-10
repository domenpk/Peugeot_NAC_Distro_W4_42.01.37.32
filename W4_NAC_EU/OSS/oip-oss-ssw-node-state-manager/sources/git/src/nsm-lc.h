#ifndef NSM_LC_H
#define NSM_LC_H

/* NSM - NodeStateManager
 *
 * Defintions to manage the Lifecycle (shutdown/run up of clients)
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

/* Component header files                   */
#include "NodeStateTypes.h" /* Error status */

/* System header files                      */
#include <glib.h>           /* Use gtypes   */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NsmErrorStatus_e  nsm_lc_init    (void);
void              nsm_lc_deinit  (void);

#endif /* NSM_LC_H */ 
