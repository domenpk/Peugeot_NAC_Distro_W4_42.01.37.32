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
#include "nsm-states_test.h"

/**
 * nsm_states_set_node_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_set_node_state() function
 */
static gint nsm_states_set_node_state_test()
{
  gint retval = EXIT_SUCCESS;

  nsm_states_init();

  nsm_states_node_state = NsmNodeState_StartUp;
  nsm_states_set_node_state(NsmNodeState_BaseRunning,   FALSE, FALSE);
  if(nsm_states_node_state != NsmNodeState_BaseRunning)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    NsmNodeState_e state = NsmNodeState_DegradedPower;
    nsm_states_node_state = NsmNodeState_StartUp;
    nsm_nsmc_set_data_data = NULL;
    nsm_states_set_node_state(state, FALSE, TRUE);
    if((nsm_nsmc_set_data_data != NULL) && (*((NsmNodeState_e*)nsm_nsmc_set_data_data) != NsmNodeState_DegradedPower))
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_StartUp;
    nsm_states_set_node_state(NsmNodeState_BaseRunning,   TRUE, FALSE);
    if(node_state_consumer_emit_node_state_node_state != NsmNodeState_BaseRunning)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShuttingDown;
    nsm_states_set_node_state(NsmNodeState_FastShutdown,  TRUE,  TRUE);
    if(nsm_states_node_state != NsmNodeState_ShuttingDown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShuttingDown;
    nsm_states_set_node_state(NsmNodeState_DegradedPower, FALSE, TRUE);
    if(nsm_states_node_state != NsmNodeState_ShuttingDown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShutdownDelay;
    nsm_states_set_node_state(NsmNodeState_DegradedPower, FALSE, TRUE);
    if(nsm_states_node_state != NsmNodeState_ShutdownDelay)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_FastShutdown;
    nsm_states_set_node_state(NsmNodeState_DegradedPower, FALSE, TRUE);
    if(nsm_states_node_state != NsmNodeState_FastShutdown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_Shutdown;
    nsm_states_set_node_state(NsmNodeState_DegradedPower, FALSE, TRUE);
    if(nsm_states_node_state != NsmNodeState_Shutdown)
    {
      retval = EXIT_FAILURE;
    }

  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_Shutdown;
    nsm_states_set_node_state(NsmNodeState_Shutdown, FALSE, TRUE);
    if(nsm_states_node_state != NsmNodeState_Shutdown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    /*cancel shutdown:*/
    nsm_states_node_state = NsmNodeState_Shutdown;
    nsm_states_set_node_state(NsmNodeState_FullyRunning, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_FullyRunning)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShuttingDown;
    nsm_states_set_node_state(NsmNodeState_FullyRunning, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_FullyRunning)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShutdownDelay;
    nsm_states_set_node_state(NsmNodeState_FullyRunning, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_FullyRunning)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_FastShutdown;
    nsm_states_set_node_state(NsmNodeState_FullyRunning, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_FullyRunning)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    /*change shutdown mode:*/
    nsm_states_node_state = NsmNodeState_Shutdown;
    nsm_states_set_node_state(NsmNodeState_ShuttingDown, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_ShuttingDown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShuttingDown;
    nsm_states_set_node_state(NsmNodeState_Shutdown,     FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_Shutdown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_ShutdownDelay;
    nsm_states_set_node_state(NsmNodeState_FastShutdown, FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_FastShutdown)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_node_state = NsmNodeState_FastShutdown;
    nsm_states_set_node_state(NsmNodeState_ShutdownDelay,FALSE, FALSE);
    if(nsm_states_node_state != NsmNodeState_ShutdownDelay)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    /*bad state parameter*/
    if(nsm_states_set_node_state(NsmNodeState_NotSet,   TRUE, FALSE) != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    if(nsm_states_set_node_state(NsmNodeState_Last,   TRUE, FALSE) != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }


  nsm_states_deinit();

  return retval;
}


/**
 * nsm_states_change_boot_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_change_boot_mode() function
 */
static gint nsm_states_change_boot_mode_test()
{
  int retval = EXIT_SUCCESS;
  NsmBootMode_e mode = NsmBootMode_NotSet;
  pclKeyReadDataReturn KeyReadDataReturn[] = {{-1, (unsigned char*)(&mode)}};

  pclKeyReadDataStubControl.counter = 0;
  KeyReadDataReturn[0].retval       = sizeof(mode);
  mode                              = NsmBootMode_Application;
  KeyReadDataReturn[0].data         = (unsigned char*)(&mode);
  pclKeyReadDataStubControl.returns = KeyReadDataReturn;

  nsm_states_init();

  node_state_consumer_get_boot_mode_return = NsmBootMode_Swl;
  nsm_states_change_boot_mode(NsmBootMode_Application, FALSE);

  KeyReadDataReturn[0].retval       = -1;
  mode                              = NsmBootMode_Application;
  KeyReadDataReturn[0].data         = (unsigned char*)(&mode);
  pclKeyReadDataStubControl.returns = KeyReadDataReturn;

  node_state_consumer_get_boot_mode_return = NsmBootMode_Swl;
  pclKeyWriteData_stub_return = -1;
  nsm_states_change_boot_mode(NsmBootMode_Application, FALSE);

  node_state_consumer_get_boot_mode_return = NsmBootMode_Swl;
  pclKeyWriteData_stub_return = sizeof(NsmBootMode_e);
  nsm_states_change_boot_mode(NsmBootMode_Application, FALSE);

  node_state_consumer_get_boot_mode_return = NsmBootMode_Swl;
  pclKeyWriteData_stub_return = sizeof(NsmBootMode_e);
  nsm_states_change_boot_mode(NsmBootMode_Application, TRUE);

  nsm_states_change_boot_mode(NsmBootMode_NotSet, TRUE);
  nsm_states_change_boot_mode(NsmBootMode_Last, TRUE);


  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_set_application_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_set_application_mode() function
 */
static gint nsm_states_set_application_mode_test()
{
  int retval = EXIT_SUCCESS;
  nsm_states_init();

  pclKeyWriteData_stub_return = sizeof(nsm_states_app_mode);
  nsm_states_set_application_mode(NsmApplicationMode_Factory,FALSE,FALSE);
  nsm_states_set_application_mode(NsmApplicationMode_Factory,FALSE,FALSE);

  pclKeyWriteData_stub_return = -1;
  nsm_states_set_application_mode(NsmApplicationMode_Normal,FALSE,FALSE);

  pclKeyWriteData_stub_return = sizeof(nsm_states_app_mode);
  nsm_states_set_application_mode(NsmApplicationMode_Parking,TRUE,FALSE);
  nsm_states_set_application_mode(NsmApplicationMode_Swl,FALSE,TRUE);

  nsm_states_set_application_mode(NsmApplicationMode_NotSet,FALSE,TRUE);
  nsm_states_set_application_mode(NsmApplicationMode_Last,FALSE,TRUE);

  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_get_application_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_get_application_mode() function
 */
static gint nsm_states_get_application_mode_test()
{
  int retval = EXIT_SUCCESS;
  NsmApplicationMode_e mode = NsmApplicationMode_NotSet;
  NsmApplicationMode_e app_mode = NsmApplicationMode_NotSet;
  pclKeyReadDataReturn KeyReadDataReturn[] = {{-1, (unsigned char*)(&mode)}};

  pclKeyReadDataStubControl.counter = 0;
  KeyReadDataReturn[0].retval       = sizeof(mode);
  mode                              = NsmApplicationMode_Parking;
  KeyReadDataReturn[0].data         = (unsigned char*)(&mode);
  pclKeyReadDataStubControl.returns = KeyReadDataReturn;

  nsm_states_init();

  nsm_states_get_application_mode(&app_mode);

  KeyReadDataReturn[0].retval       = -1;
  nsm_states_get_application_mode(&app_mode);

  nsm_states_get_application_mode(NULL);

  nsm_states_deinit();

  return retval;
}


/**
 * nsm_states_connect_signals_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_connect_signals() function
 */
static gint nsm_states_connect_signals_test()
{
  int retval = EXIT_SUCCESS;
  NodeStateLifecycleControl  *control;
  NodeStateConsumer          *consumer;

  nsm_states_connect_signals(control, consumer);
  return retval;
}


/**
 * nsm_states_get_node_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_get_node_state() function
 */
static gint nsm_states_get_node_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmNodeState_e node_state;

  nsm_states_init();

  nsm_states_get_node_state(&node_state);
  nsm_states_get_node_state(NULL);

  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_on_get_application_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_on_get_application_mode() function
 */
static gint nsm_states_on_get_application_mode_test()
{
  int retval = EXIT_SUCCESS;

  NsmApplicationMode_e mode = NsmApplicationMode_NotSet;
  NsmApplicationMode_e app_mode = NsmApplicationMode_NotSet;
  pclKeyReadDataReturn KeyReadDataReturn[] = {{-1, (unsigned char*)(&mode)}};

  pclKeyReadDataStubControl.counter = 0;
  KeyReadDataReturn[0].retval       = sizeof(mode);
  mode                              = NsmApplicationMode_Parking;
  KeyReadDataReturn[0].data         = (unsigned char*)(&mode);
  pclKeyReadDataStubControl.returns = KeyReadDataReturn;

  nsm_states_init();

  node_state_consumer_complete_get_application_mode_app_mode = NsmApplicationMode_NotSet;
  nsm_states_on_get_application_mode(NULL, NULL, NULL);
  if(node_state_consumer_complete_get_application_mode_app_mode != NsmApplicationMode_Parking)
  {
    retval = EXIT_FAILURE;
  }

  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_on_get_node_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_on_get_node_state() function
 */
static gint nsm_states_on_get_node_state_test()
{
  int retval = EXIT_SUCCESS;
  nsm_states_init();

  node_state_consumer_complete_get_node_state_id = NsmNodeState_NotSet;
  nsm_states_node_state = NsmNodeState_LucRunning;
  nsm_states_on_get_node_state(NULL, NULL, NULL);
  if(node_state_consumer_complete_get_node_state_id != NsmNodeState_LucRunning)
  {
    retval = EXIT_FAILURE;
  }

  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_on_set_application_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_on_set_application_mode() function
 */
static gint nsm_states_on_set_application_mode_test()
{
  int retval = EXIT_SUCCESS;
  nsm_states_init();

  nsm_states_on_set_application_mode(NULL, NULL, NsmApplicationMode_Factory, NULL);
  if(nsm_states_app_mode != NsmApplicationMode_Factory)
  {
    retval = EXIT_FAILURE;
  }

  nsm_states_deinit();
  return retval;
}


/**
 * nsm_states_on_set_boot_mode_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_on_set_boot_mode() function
 */
static gint nsm_states_on_set_boot_mode_test()
{
  int retval = EXIT_SUCCESS;

  node_state_lifecycle_control_complete_set_boot_mode_error_code = NsmErrorStatus_NotSet;
  nsm_states_on_set_boot_mode(NULL, NULL, NsmBootMode_Last, NULL);
  if(node_state_lifecycle_control_complete_set_boot_mode_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_states_on_set_node_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_on_set_node_state() function
 */
static gint nsm_states_on_set_node_state_test()
{
  int retval = EXIT_SUCCESS;

  node_state_lifecycle_control_complete_set_node_state_error_code = NsmErrorStatus_NotSet;
  nsm_states_on_set_node_state(NULL, NULL, NsmNodeState_Last, NULL);
  if(node_state_lifecycle_control_complete_set_node_state_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_states_set_node_to_shutdown_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_set_node_to_shutdown() function
 */
static gint nsm_states_set_node_to_shutdown_test()
{
  int retval = EXIT_SUCCESS;

  node_state_consumer_emit_node_state_node_state = NsmNodeState_NotSet;
  nsm_states_set_node_to_shutdown();
  if(node_state_consumer_emit_node_state_node_state != NsmNodeState_Shutdown)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_states_set_shutdown_reason_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_states_set_shutdown_reason() function
 */
static gint nsm_states_set_shutdown_reason_test()
{
  int retval = EXIT_SUCCESS;

  /*call for same current shutdown reason*/
  node_state_consumer_get_shutdown_reason_return = NsmShutdownReason_SupplyPoor;
  node_state_consumer_set_shutdown_reason_value = NsmShutdownReason_NotSet;
  node_state_consumer_set_shutdown_reason_called = FALSE;
  nsm_states_set_shutdown_reason(NsmShutdownReason_SupplyPoor, TRUE);
  if((node_state_consumer_set_shutdown_reason_value != NsmShutdownReason_NotSet) ||
     (node_state_consumer_set_shutdown_reason_called != FALSE))
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_shutdown_reason_return = NsmShutdownReason_SupplyPoor;
    node_state_consumer_set_shutdown_reason_called = FALSE;
    nsm_states_set_shutdown_reason(NsmShutdownReason_Normal, FALSE);

    if((node_state_consumer_set_shutdown_reason_value != NsmShutdownReason_Normal) ||
        (node_state_consumer_set_shutdown_reason_called != TRUE))
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_shutdown_reason_return = NsmShutdownReason_SupplyPoor;
    node_state_consumer_set_shutdown_reason_called = FALSE;
    nsm_nsmc_set_data_called = FALSE;
    nsm_states_set_shutdown_reason(NsmShutdownReason_Normal, TRUE);

    if((node_state_consumer_set_shutdown_reason_value != NsmShutdownReason_Normal) ||
        (node_state_consumer_set_shutdown_reason_called != TRUE) ||
        (nsm_nsmc_set_data_called != TRUE))
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    if(nsm_states_set_shutdown_reason(NsmShutdownReason_NotSet, TRUE) != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    if(nsm_states_set_shutdown_reason(NsmShutdownReason_Last, TRUE) != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

#if !GLIB_CHECK_VERSION(2,32,0)
  g_thread_init(NULL);
  g_type_init();
#endif

  retval = (retval == EXIT_SUCCESS) ? nsm_states_set_node_state_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_change_boot_mode_test()           : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_set_application_mode_test()       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_get_application_mode_test()       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_connect_signals_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_get_node_state_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_on_get_application_mode_test()    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_on_get_node_state_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_on_set_application_mode_test()      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_on_set_boot_mode_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_on_set_node_state_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_set_node_to_shutdown_test()         : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_states_set_shutdown_reason_test()          : EXIT_FAILURE;

  return retval;
}
