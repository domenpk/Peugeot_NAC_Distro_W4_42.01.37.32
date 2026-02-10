#ifndef NHM_TEST_H
#define NHM_TEST_H

/* NHM - NodeHealthMonitor
 *
 * Definitions to access NodeStateManager (NSM).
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

/* System header files      */
#include <glib.h> /* gtypes */


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

void     nhm_test_start     (const gchar    *desc);
void     nhm_test_case_start(const gchar    *desc);
void     nhm_test_step_start(const gchar    *desc);
gboolean nhm_test_step_end  (const gboolean  success);
guint    nhm_test_case_end  (void);
guint    nhm_test_end       (void);


#endif /* NHM_TEST_H */

