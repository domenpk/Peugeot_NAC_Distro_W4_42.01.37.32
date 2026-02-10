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

#include "nsm-app-status_test.h"

/**
 * nsm_app_status_application_compare_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_application_compare() function.
 */
static gint nsm_app_status_application_compare_test()
{
  int retval = EXIT_SUCCESS;
  NsmAppStatusFailedApp app1, app2;

  strcpy(app1.name, "a");
  strcpy(app2.name, "a");
  if(nsm_app_status_application_compare(&app1, &app2) != 0)
  {
    retval = EXIT_FAILURE;
  }
  if(retval == EXIT_SUCCESS)
  {
    strcpy(app2.name, "b");
    if(nsm_app_status_application_compare(&app1, &app2) != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_app_status_on_get_app_health_count_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_on_get_app_health_count() function.
 */
static gint nsm_app_status_on_get_app_health_count_test()
{
  int retval = EXIT_SUCCESS;

  nsm_app_status_failed_apps = NULL;
  node_state_consumer_complete_get_app_health_count_called = FALSE;
  nsm_app_status_on_get_app_health_count(NULL, NULL, NULL);
  if(node_state_consumer_complete_get_app_health_count_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_app_status_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_deinit() function.
 */
static gint nsm_app_status_deinit_test()
{
  int retval = EXIT_SUCCESS;

  g_slist_free_full_called = FALSE;
  nsm_app_status_deinit();
  if(g_slist_free_full_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_app_status_connect_signals_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_connect_signals() function.
 */
static gint nsm_app_status_connect_signals_test()
{
  int retval = EXIT_SUCCESS;

  g_signal_connect_data_called = FALSE;
  nsm_app_status_connect_signals(NULL, NULL);
  if(g_signal_connect_data_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_app_status_set_app_state_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_set_app_state_valid() and
 *      nsm_app_status_set_app_state_failed()
 *      functions.
 */
static gint nsm_app_status_set_app_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmAppStatusFailedApp app1, app2;

  strcpy(app1.name, "app1");
  strcpy(app2.name, "app2");
  nsm_app_status_failed_apps = NULL;

  if(nsm_app_status_set_app_state_failed(&app1) != NsmErrorStatus_Ok)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    /*set twice*/
    if(nsm_app_status_set_app_state_failed(&app1) != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    /*search for a not registered app*/
    if(nsm_app_status_set_app_state_valid(&app2) != NsmErrorStatus_Error)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    /*search for a not registered app*/
    if(nsm_app_status_set_app_state_valid(&app1) != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_app_status_deinit();
  nsm_app_status_failed_apps = NULL;

  return retval;
}


/**
 * nsm_app_status_connect_signals_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_app_status_on_set_app_health_status() function.
 */
static gint nsm_app_status_on_set_app_health_status_test()
{
  int retval = EXIT_SUCCESS;
  char* str;

  str = malloc(sizeof(char) * (NSM_MAX_SESSION_OWNER_LENGTH+1));
  memset(str, 'x', NSM_MAX_SESSION_OWNER_LENGTH);
  str[NSM_MAX_SESSION_OWNER_LENGTH] = '\0';

  node_state_lifecycle_control_complete_set_app_health_status_error_code = NsmErrorStatus_NotSet;
  nsm_app_status_on_set_app_health_status(NULL, NULL, str, FALSE, NULL);
  if(node_state_lifecycle_control_complete_set_app_health_status_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }
  free(str);

  if(retval == EXIT_SUCCESS)
  {
    str = "a";
    node_state_lifecycle_control_complete_set_app_health_status_error_code = NsmErrorStatus_NotSet;
    nsm_app_status_on_set_app_health_status(NULL, NULL, str, FALSE, NULL);
    if(node_state_lifecycle_control_complete_set_app_health_status_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_lifecycle_control_complete_set_app_health_status_error_code = NsmErrorStatus_NotSet;
    nsm_app_status_on_set_app_health_status(NULL, NULL, str, TRUE, NULL);
    if(node_state_lifecycle_control_complete_set_app_health_status_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }




  return retval;
}

int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_application_compare_test()        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_on_get_app_health_count_test()    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_deinit_test()                     : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_connect_signals_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_set_app_state_test()              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_app_status_on_set_app_health_status_test()   : EXIT_FAILURE;

  return retval;
}
