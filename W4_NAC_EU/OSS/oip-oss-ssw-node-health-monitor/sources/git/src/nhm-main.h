#ifndef NHM_MAIN_H
#define NHM_MAIN_H

/* NHM - NodeHealthMonitor
 *
 * Definitions to access NHM main module.
 *
 * Author: Liviu Ciocanta <Liviu.Ciocanta@continental-corporation.com>
 *
 * Copyright (C) 2015 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/**
 * nhm_main_exit_mainloop:
 *
 * @main_ret_val  Used at the end of main function of NHM as exit code.
 *
 * The function will quit the main loop and set the main exit value with
 * the value provided in main_ret_val.
 */
void nhm_main_exit_mainloop(gint main_ret_val);


#endif /* NHM_MAIN_H */
