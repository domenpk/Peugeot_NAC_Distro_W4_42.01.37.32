/* NSM - NodeStateManager
 *
 * Definitions to manage the Lifecycle (shutdown/run up of clients)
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

/* Component header files                     */
#include "nsm-lc.h"          /* Own header    */
#include "NodeStateTypes.h"  /* Error status  */
#include "nsm-lc-client.h"   /* LC clients    */
#include "nsm-lc-group.h"    /* LC groups     */

/* System header files                        */
#include <dlt.h>             /* Log and trace */
#include <glib.h>            /* glib types    */


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/

/**
 * nsm_lc_init:
 * @return: %NsmErrorStatus_Ok if shutdown groups could be loaded. Otherwise an
 * error occured.
 *
 * The function will initialize the LC client subsystem and the shutdown groups.
 */
NsmErrorStatus_e
nsm_lc_init(void)
{
  NsmErrorStatus_e ret = NsmErrorStatus_Ok;

#if !GLIB_CHECK_VERSION(2,32,0)
  g_thread_init(NULL);
#endif

  /* Init sub modules */
  nsm_lc_client_init();
  nsm_lc_group_init();

  /* Load shutdown groups */
  ret = nsm_lc_group_load_all();

  return ret;
}


/**
 * nsm_lc_deinit:
 *
 * The function destroys all registreed clients and frees the loaded group
 * configuration.
 */
void
nsm_lc_deinit(void)
{
  (void) nsm_lc_client_deinit();
  nsm_lc_group_deinit();
}
