#ifndef NSM_NSMC_H
#define NSM_NSMC_H

/* NSM - NodeStateManager
 *
 * Definitions to communicate with NSMC.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (c) 2016 Continental Automotive Systems, Inc.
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

/* Own header files                                                */
#include "NodeStateTypes.h"              /* Error status           */

/* System header files                                             */
#include <glib.h>                        /* glib types             */

/* Generated header files                                          */
#include "NodeStateLifecycleControl.h" /* LifecycleControl  object */
#include "NodeStateConsumer.h"         /* NodeStateConsumer object */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

gboolean         nsm_nsmc_load_machine   (void);
gboolean         nsm_nsmc_init_machine   (void);
void             nsm_nsmc_connect_signals(NodeStateLifecycleControl *control,
                                          NodeStateConsumer         *consumer);
NsmErrorStatus_e nsm_nsmc_set_data       (NsmDataType_e              data_type,
                                          gpointer                   data,
                                          guint                      data_len);
gboolean         nsm_nsmc_unload_machine (void);

#endif /* NSM_NSMC_H */
