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

#include "nsm-data_test.h"

/**
 * nsm_data_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_data_deinit() function
 */
static gint nsm_data_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_data_pers_initialized = TRUE;
  pclDeinitLibrary_called = FALSE;
  pclDeinitLibrary_stub_return = 0;
  nsm_data_deinit();
  if(pclDeinitLibrary_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_data_pers_initialized = TRUE;
    pclDeinitLibrary_called = FALSE;
    pclDeinitLibrary_stub_return = -1;
    nsm_data_deinit();
    if(pclDeinitLibrary_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_data_pers_initialized = FALSE;
    pclDeinitLibrary_called = FALSE;
    nsm_data_deinit();
    if(pclDeinitLibrary_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }


  return retval;
}

/**
 * nsm_data_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_data_init() function
 */
static gint nsm_data_init_test()
{
  int retval = EXIT_SUCCESS;

  /*use an invalid unit name*/
  /*no need to free the string, it will be g_free-d in
   * nsm_data_get_unit_name() */
  sd_pid_get_unit_stub_unit = g_strdup("unit_a");
  sd_pid_get_unit_stub_return = 0;
  pclInitLibrary_called = FALSE;
  nsm_data_init();
  if(pclInitLibrary_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_data_pers_initialized = FALSE;
  /*no need to free the string, it will be g_free-d in
   * nsm_data_get_unit_name() */
    sd_pid_get_unit_stub_unit = g_strdup("unit_a.service");
    sd_pid_get_unit_stub_return = 0;
    pclInitLibrary_called = FALSE;
    nsm_data_init();
    if(pclInitLibrary_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
    sd_pid_get_unit_stub_unit = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_data_pers_initialized = FALSE;
  /*no need to free the string, it will be g_free-d in
   * nsm_data_get_unit_name() */
    sd_pid_get_unit_stub_unit = g_strdup("unit_a.service");
    sd_pid_get_unit_stub_return = 0;
    pclInitLibrary_called = FALSE;
    pclInitLibrary_stub_return = -1;
    nsm_data_init();
    if(pclInitLibrary_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
    sd_pid_get_unit_stub_unit = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_data_pers_initialized = FALSE;
    sd_pid_get_unit_stub_unit = g_strdup("unit_a.service");
    sd_pid_get_unit_stub_return = -1;
    pclInitLibrary_called = FALSE;
    pclInitLibrary_stub_return = -1;
    nsm_data_init();
    if(pclInitLibrary_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
    g_free(sd_pid_get_unit_stub_unit);
    sd_pid_get_unit_stub_unit = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    pclInitLibrary_called = FALSE;
    nsm_data_init();
    if(pclInitLibrary_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_data_init_test()              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_data_deinit_test()            : EXIT_FAILURE;

  return retval;
}
