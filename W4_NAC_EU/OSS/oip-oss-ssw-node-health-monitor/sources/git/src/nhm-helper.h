#ifndef NHM_HELPER_H
#define NHM_HELPER_H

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

/* System header files          */
#include <dlt.h>  /* DLT traces */
#include <glib.h> /* Use GTypes */


/*******************************************************************************
*
* Exported variables
*
*******************************************************************************/

/* Export a global trace context that can be used everywhere in NHM */
DLT_IMPORT_CONTEXT(nhm_helper_trace_ctx)


/*******************************************************************************
*
* Exported types, constants and defines
*
*******************************************************************************/

/* Prototype for callback used in nhm_helper_strv_foreach() */
typedef void (*NhmHelperStrvForEachCb)(gchar    *str,
                                       gpointer  user_data);


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

gboolean nhm_helper_str_in_strv (const gchar            *str,
                                 gchar                  *strv[]);

void     nhm_helper_strv_foreach(gchar                  *strv[],
                                 NhmHelperStrvForEachCb cb,
                                 gpointer               user_data);

#endif /* NHM_HELPER_H */
