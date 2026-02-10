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

#include "nsm-nsmc_test.h"

gchar* symbols[]=
{
    "NsmcInit",
    "NsmcLucRequired",
    "NsmcSetData",
    "NsmcRequestNodeRestart",
    "NsmcGetInterfaceVersion"
};

static gint nsmc_return[] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
static unsigned char nsm_nsmc_luc_required_return = 0x00;
static unsigned char nsm_nsmc_request_node_restart_return = 0x00;
static unsigned char nsm_nsmc_init_return = 0x00;

NsmErrorStatus_e nsm_nsmc_set_data_func            (NsmDataType_e       data_type,
                                                    unsigned char      *data,
                                                    unsigned int        data_len)
{
  return NsmErrorStatus_WrongSession;
}

unsigned char nsm_nsmc_luc_required_func        (void)
{
  return nsm_nsmc_luc_required_return;
}

unsigned char nsm_nsmc_request_node_restart_func (NsmRestartReason_e restart_reason, unsigned int restart_type)
{
  return nsm_nsmc_request_node_restart_return;
}

unsigned char nsm_nsmc_init_func(void)
{
  return nsm_nsmc_init_return;
}

/**
 * nsm_nsmc_load_machine_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_nsmc_load_machine() function
 */
static gint nsm_nsmc_load_machine_test()
{
  int retval = EXIT_SUCCESS;
  int symbol_count = sizeof(symbols)/sizeof(symbols[0]);
  int nsmc_return_count = sizeof(nsmc_return)/sizeof(nsmc_return[0]);

  int i = 0;
  int j = 0;
  int k = 0;
  int l = 0;


  nsm_nsmc_machine = NULL;
  g_module_supported_return = FALSE;
  if(nsm_nsmc_load_machine() != FALSE)
  {
    retval = EXIT_FAILURE;
  }
  nsm_nsmc_machine = NULL;

  g_module_supported_return = TRUE;
  if(retval == EXIT_SUCCESS)
  {
    g_module_open_return = NULL;
    if(nsm_nsmc_load_machine() != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {

    for(i=0;i<symbol_count;++i)
    {
      for (j=0;j<2;++j)
      {
        for (k=0;k<2;++k)
        {
          g_module_open_return = (GModule*)(5);
          g_module_symbol_set_return(symbols[i], (gpointer)(j), (gboolean)(k));
          if(l < nsmc_return_count)
          {
            if(nsmc_return[l++] != nsm_nsmc_load_machine())
            {
              retval = EXIT_FAILURE;
              break;
            }
          }
        }
      }
    }
  }

  return retval;
}

/**
 * NsmGetData_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests NsmGetData() function
 */
static gint NsmGetData_test()
{
  int retval = EXIT_SUCCESS;
  unsigned char pData[2048];
  int nsm_get_data_return = 0;

  /*================ start of NodeState test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_node_state_stub_node_state = NsmNodeState_LucRunning;
    nsm_states_get_node_state_return          = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData(NsmDataType_NodeState, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_node_state_stub_node_state = NsmNodeState_LucRunning;
    nsm_states_get_node_state_return          = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData(NsmDataType_NodeState, (unsigned char*)pData, sizeof(NsmNodeState_e));
    if((nsm_get_data_return != sizeof(NsmNodeState_e)) || (*(NsmNodeState_e*)pData != NsmNodeState_LucRunning))
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_node_state_stub_node_state = NsmNodeState_LucRunning;
    nsm_states_get_node_state_return          = NsmErrorStatus_Error;
    nsm_get_data_return = NsmGetData(NsmDataType_NodeState, (unsigned char*)pData, sizeof(NsmNodeState_e));
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of NodeState test ================*/

  /*================ start of AppMode test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_application_mode_app_mode = NsmApplicationMode_Parking;
    nsm_states_get_application_mode_return   = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData(NsmDataType_AppMode, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_application_mode_app_mode = NsmApplicationMode_Parking;
    nsm_states_get_application_mode_return   = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData(NsmDataType_AppMode, (unsigned char*)pData, sizeof(NsmApplicationMode_e));
    if((nsm_get_data_return != sizeof(NsmApplicationMode_e)) || (*(NsmApplicationMode_e*)pData != NsmApplicationMode_Parking))
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_get_application_mode_app_mode = NsmApplicationMode_Parking;
    nsm_states_get_application_mode_return   = NsmErrorStatus_Error;
    nsm_get_data_return = NsmGetData(NsmDataType_AppMode, (unsigned char*)pData, sizeof(NsmApplicationMode_e));
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of AppMode test ================*/

  /*================ start of BootMode test ================*/
  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_boot_mode_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_boot_mode_return = 0x3;
    nsm_get_data_return = NsmGetData(NsmDataType_BootMode, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_boot_mode_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_boot_mode_return   = 0x3;
    nsm_get_data_return = NsmGetData(NsmDataType_BootMode, (unsigned char*)pData, sizeof(gint));
    if((nsm_get_data_return != sizeof(gint)) || (*(gint*)pData != 0x3))
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of BootMode test ================*/

  /*================ start of RunningReason test ================*/
  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_wake_up_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_wake_up_reason_return = NsmRunningReason_StartupFstp;
    nsm_get_data_return = NsmGetData(NsmDataType_RunningReason, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_wake_up_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_wake_up_reason_return   = NsmRunningReason_StartupFstp;
    nsm_get_data_return = NsmGetData(NsmDataType_RunningReason, (unsigned char*)pData, sizeof(NsmRunningReason_e));
    if((nsm_get_data_return != sizeof(NsmRunningReason_e)) || (*(gint*)pData != NsmRunningReason_StartupFstp))
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of RunningReason test ================*/

  /*================ start of ShutdownReason test ================*/
  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_shutdown_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_shutdown_reason_return = NsmShutdownReason_SupplyBad;
    nsm_get_data_return = NsmGetData(NsmDataType_ShutdownReason, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_shutdown_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_shutdown_reason_return   = NsmShutdownReason_SupplyBad;
    nsm_get_data_return = NsmGetData(NsmDataType_ShutdownReason, (unsigned char*)pData, sizeof(NsmShutdownReason_e));
    if((nsm_get_data_return != sizeof(NsmShutdownReason_e)) || (*(gint*)pData != NsmShutdownReason_SupplyBad))
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of ShutdownReason test ================*/

  /*================ start of RestartReason test ================*/
  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_restart_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_restart_reason_return = NsmRestartReason_Swl;
    nsm_get_data_return = NsmGetData(NsmDataType_RestartReason, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_get_restart_reason_object = (NodeStateConsumer*)(1);
    node_state_consumer_get_restart_reason_return   = NsmRestartReason_Swl;
    nsm_get_data_return = NsmGetData(NsmDataType_RestartReason, (unsigned char*)pData, sizeof(NsmRestartReason_e));
    if((nsm_get_data_return != sizeof(NsmRestartReason_e)) || (*(gint*)pData != NsmRestartReason_Swl))
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of RestartReason test ================*/
  /*================ start of SessionState test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_get_state_return   = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData(NsmDataType_SessionState, (unsigned char*)pData, 0);
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_get_state_session = g_new0(NsmSession_s, 1);
    strcpy(nsm_session_get_state_session->sName, "TEST123");
    nsm_session_get_state_return    = NsmErrorStatus_Ok;
    nsm_get_data_return = NsmGetData (NsmDataType_SessionState, (unsigned char*)pData, sizeof(NsmSession_s));
    if((nsm_get_data_return != sizeof(NsmSession_s))||(g_strcmp0(((NsmSession_s*)(pData))->sName, "TEST123") !=0))
    {
      retval = EXIT_FAILURE;
    }
    nsm_session_get_state_session = NULL;
    g_free(nsm_session_get_state_session);
    nsm_session_get_state_session = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_get_state_return   = NsmErrorStatus_Error;
    nsm_get_data_return = NsmGetData(NsmDataType_SessionState, (unsigned char*)pData, sizeof(NsmSession_s));
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of SessionState test ================*/

  /*================ start of default test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_get_data_return = NsmGetData(-1, (unsigned char*)pData, sizeof(NsmSession_s));
    if(nsm_get_data_return != -1)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of default test ================*/
  return retval;
}

/**
 * NsmSetData_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests NsmSetData() function
 */
static gint NsmSetData_test()
{
  int retval = EXIT_SUCCESS;
  unsigned char pData[2048];

  NsmErrorStatus_e nsm_set_data_return = NsmErrorStatus_NotSet;

  /*================ start of NodeState test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_node_state_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_NodeState, pData, sizeof(NsmNodeState_e));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_node_state_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_NodeState, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of NodeState test ================*/

  /*================ start of AppMode test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_application_mode_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_AppMode, pData, sizeof(NsmApplicationMode_e));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_application_mode_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_AppMode, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of AppMode test ================*/

  /*================ start of BootMode test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_change_boot_mode_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_BootMode, pData, sizeof(NsmBootMode_e));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_change_boot_mode_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_BootMode, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of BootMode test ================*/

  /*================ start of ShutdownReason test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_shutdown_reason_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_ShutdownReason, pData, sizeof(NsmShutdownReason_e));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_states_set_shutdown_reason_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_ShutdownReason, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of ShutdownReason test ================*/

  /*================ start of SessionState test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_set_state_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_SessionState, pData, sizeof(NsmSession_s));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_set_state_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_SessionState, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of SessionState test ================*/

  /*================ start of register session test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_register_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_RegisterSession, pData, sizeof(NsmSession_s));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_register_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_RegisterSession, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of register session test ================*/

  /*================ start of register session test ================*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_unregister_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_UnRegisterSession, pData, sizeof(NsmSession_s));
    if(nsm_set_data_return != NsmErrorStatus_ResponsePending)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_unregister_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_UnRegisterSession, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of register session test ================*/

  /*================ start of RestartReason test ================*/

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_unregister_return = NsmErrorStatus_ResponsePending;
    nsm_set_data_return = NsmSetData(NsmDataType_RestartReason, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of RestartReason test ================*/

  /*================ start of RunningReason test ================*/

  if(retval == EXIT_SUCCESS)
  {
    nsm_set_data_return = NsmSetData(NsmDataType_RunningReason, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of RunningReason test ================*/

  /*================ start of default test ================*/

  if(retval == EXIT_SUCCESS)
  {
    nsm_set_data_return = NsmSetData(0xFF, pData, 0);
    if(nsm_set_data_return != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  /*================ end of default test ================*/


  return retval;
}

/**
 * nsm_nsmc_set_data_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_nsmc_set_data() function
 */
static gint nsm_nsmc_set_data_test()
{
  int retval = EXIT_SUCCESS;

  nsm_nsmc_if.set_data = nsm_nsmc_set_data_func;
  if(nsm_nsmc_set_data(NsmDataType_AppMode, NULL, 0) != NsmErrorStatus_WrongSession)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}


/**
 * nsm_nsmc_on_check_luc_required_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_nsmc_on_check_luc_required() function
 */
static gint nsm_nsmc_on_check_luc_required_test()
{
  int retval = EXIT_SUCCESS;

  nsm_nsmc_luc_required_return = 0x01;
  nsm_nsmc_if.luc_required = nsm_nsmc_luc_required_func;
  nsm_nsmc_on_check_luc_required(NULL, NULL, NULL);
  if(node_state_lifecycle_control_complete_check_luc_required_luc_wanted != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_nsmc_luc_required_return = 0x00;
    nsm_nsmc_on_check_luc_required(NULL, NULL, NULL);
    if(node_state_lifecycle_control_complete_check_luc_required_luc_wanted != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}

static gint nsm_nsmc_on_request_node_restart_test()
{
  int retval = EXIT_SUCCESS;

  nsm_nsmc_if.request_node_restart = nsm_nsmc_request_node_restart_func;
  nsm_nsmc_request_node_restart_return = 0x01;
  nsm_nsmc_on_request_node_restart(NULL, NULL, 0, 0, NULL);
  if(node_state_lifecycle_control_complete_request_node_restart_error_code != NsmErrorStatus_Ok)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_nsmc_request_node_restart_return = 0x00;
    nsm_nsmc_on_request_node_restart(NULL, NULL, 0, 0, NULL);
    if(node_state_lifecycle_control_complete_request_node_restart_error_code != NsmErrorStatus_Error)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}

static gint nsm_nsmc_unload_machine_test(void)
{
  int retval = EXIT_SUCCESS;

  nsm_nsmc_machine = NULL;
  if(nsm_nsmc_unload_machine() != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_nsmc_machine = (GModule*)(1);
    if(nsm_nsmc_unload_machine() != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}

static gint nsm_nsmc_connect_signals_test()
{
  int retval = EXIT_SUCCESS;

  g_signal_connect_data_called = FALSE;
  nsm_nsmc_connect_signals(NULL, NULL);
  if(g_signal_connect_data_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_nsmc_init_machine_test()
{
  int retval = EXIT_SUCCESS;

  nsm_nsmc_if.init = nsm_nsmc_init_func;
  nsm_nsmc_init_return = 0x00;
  if(nsm_nsmc_init_machine()!=FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_nsmc_init_return = 0x01;
    if(nsm_nsmc_init_machine()!=TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}

int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_load_machine_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? NsmGetData_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? NsmSetData_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_set_data_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_on_check_luc_required_test()    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_on_request_node_restart_test()  : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_unload_machine_test()           : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_connect_signals_test()          : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_nsmc_init_machine_test()             : EXIT_FAILURE;

  return retval;
}
