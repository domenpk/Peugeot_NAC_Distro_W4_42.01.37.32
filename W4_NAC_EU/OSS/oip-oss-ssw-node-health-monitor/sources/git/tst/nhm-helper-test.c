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

/**
 * SECTION:nhm-helper-test
 * @title: NodeHealthMonitor (NHM) unit test for helper functions.
 * @short_description: Unit test for an auto. check of helper handling.
 *
 * The unit test will check the NHM helper functions.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component headers                                   */
#include "nhm-helper-test.h"
#include "helper/nhm-test.h"   /* Helper for tracing   */

/* System header files                                 */
#include <stddef.h>            /* NULL                 */
#include <stdlib.h>            /* EXIT_SUCCESS         */
#include <glib.h>              /* use gtypes           */


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static void nhm_helper_strv_foreach_test(void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nhm_helper_test_strv_cb:
 *
 * To be used in nhm_helper_strv_foreach call.
 */
static void nhm_helper_test_strv_cb(gchar    *str,  gpointer  user_data)
{
}


/**
 * nhm_helper_strv_foreach_test:
 *
 * Test nhm_helper_strv_foreach().
 */
static void
nhm_helper_strv_foreach_test(void)
{
  gchar** strv = NULL;

  nhm_test_case_start("Test nhm_helper_strv_foreach");

  nhm_test_step_start("Test step 1");

  strv = g_strsplit("a,b,c,d", ",", 0);
  nhm_helper_strv_foreach(strv, &nhm_helper_test_strv_cb, NULL);
  g_strfreev(strv);

  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}





/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * main:
 *
 * Main function of the unit test.
 *
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 */
int
main(void)
{
  nhm_test_start("nhm-helper unit test");

  nhm_helper_strv_foreach_test();

  return (nhm_test_end() == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
