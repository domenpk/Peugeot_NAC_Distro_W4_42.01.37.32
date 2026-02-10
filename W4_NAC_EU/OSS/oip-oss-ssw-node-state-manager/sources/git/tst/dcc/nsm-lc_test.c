/*******************************************************************************
 *
 * Copyright (C) 2017 Continental Automotive Systems, Inc.
 *
 * Author: Liviu.Ciocanta@continental-corporation.com
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 *******************************************************************************/

#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */

#include "nsm-lc_test.h"

/**
 * nsm_lc_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_init() function
 */
static gint nsm_lc_init_test()
{
  int retval = EXIT_SUCCESS;
  nsm_lc_group_load_all_called = FALSE;
  nsm_lc_group_init_called = FALSE;
  nsm_lc_client_init_called = FALSE;

  nsm_lc_init();

  if(nsm_lc_group_load_all_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(nsm_lc_group_init_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(nsm_lc_client_init_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

/**
 * nsm_lc_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_deinit() function
 */
static gint nsm_lc_deinit_test()
{
  int retval = EXIT_SUCCESS;
  nsm_lc_group_deinit_called = FALSE;
  nsm_lc_client_deinit_called = FALSE;

  nsm_lc_deinit();

  if(nsm_lc_group_deinit_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(nsm_lc_client_deinit_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_init_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_deinit_test()          : EXIT_FAILURE;

  return retval;
}
