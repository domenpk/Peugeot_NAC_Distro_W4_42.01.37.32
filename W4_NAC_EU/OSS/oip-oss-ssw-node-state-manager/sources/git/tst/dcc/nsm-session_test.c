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
#include "nsm-session_test.h"

/**
 * nsm_session_is_platform_session_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_is_platform_session() function
 */
static gint nsm_session_is_platform_session_test()
{
  gint retval = EXIT_SUCCESS;
  NsmSession_s *session = g_new0(NsmSession_s, 1);

  strcpy(session->sName, "DiagnosisSession");
  if(nsm_session_is_platform_session(session) != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    strcpy(session->sName, "BestProductSession :)");
    if(nsm_session_is_platform_session(session) != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  g_free(session);
  return retval;
}

/**
 * nsm_session_reg_set_unreg_session_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests registration, change and unregistration of session states
 */
static gint nsm_session_reg_set_unreg_session_state_test()
{
  int retval = EXIT_SUCCESS;
  gchar* buf = NULL;

  nsm_session_init();

  node_state_consumer_complete_set_session_state_error_code = 0;

  nsm_session_on_set_session_state(NULL,
      NULL,
      "DiagnosisSession",
      "Owner",
      NsmSeat_Driver,
      NsmSessionState_Active,
      NULL);

  if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Ok)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        "NoOwner",
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_WrongSession)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    gchar* session_name = g_strnfill(NSM_MAX_SESSION_NAME_LENGTH+1,'a');
    nsm_session_on_set_session_state(NULL,
        NULL,
        session_name,
        "NoOwner",
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
    g_free(session_name);
  }

  if(retval == EXIT_SUCCESS)
  {
    gchar* session_name  = g_strnfill(NSM_MAX_SESSION_NAME_LENGTH  +1, 'a');
    gchar* owner_name    = g_strnfill(NSM_MAX_SESSION_OWNER_LENGTH +1, 'a');

    nsm_session_on_set_session_state(NULL,
        NULL,
        session_name,
        owner_name,
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);

    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
    g_free(session_name);
    g_free(owner_name);
  }

  if(retval == EXIT_SUCCESS)
  {
    gchar* owner_name    = g_strnfill(NSM_MAX_SESSION_OWNER_LENGTH +1, 'a');

    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        owner_name,
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
    g_free(owner_name);
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        "NoOwner",
        NsmSeat_Last,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        "NoOwner",
        NsmSeat_NotSet,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        "NoOwner",
        NsmSeat_NotSet,
        NsmSessionState_Unregistered,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "GoodOldSession",
        NSM_DEFAULT_SESSION_OWNER,
        NsmSeat_NotSet,
        NsmSessionState_Unregistered,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  /*register a product session, then change the state*/

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_register_session(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Inactive,
        NULL);

    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  /*set it again with the same value*/
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_set_session_state(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Active,
        NULL);


    if(node_state_consumer_complete_set_session_state_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_unregister_session(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NULL);

    if(node_state_consumer_complete_un_register_session_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_session_deinit();

  return retval;
}


/**
 * nsm_session_set_default_session_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_set_default_session_state() function
 */
static gint nsm_session_set_default_session_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmSession_s *session = g_new0(NsmSession_s, 1);

  nsm_session_init();

  strcpy(session->sName,  "DiagnosisSession");
  strcpy(session->sOwner, NSM_DEFAULT_SESSION_OWNER);
  session->enSeat = NsmSeat_Driver;
  session->enState = NsmSessionState_Inactive;

  node_state_consumer_emit_session_state_changed_called = FALSE;
  nsm_session_set_default_session_state(session, FALSE, FALSE);

  if(node_state_consumer_emit_session_state_changed_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    session->enState = NsmSessionState_Active;
    node_state_consumer_emit_session_state_changed_called = FALSE;
    nsm_session_set_default_session_state(session, FALSE, FALSE);

    if(node_state_consumer_emit_session_state_changed_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    session->enState = NsmSessionState_Inactive;
    node_state_consumer_emit_session_state_changed_called = FALSE;
    nsm_session_set_default_session_state(session, TRUE, FALSE);

    if(node_state_consumer_emit_session_state_changed_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    session->enSeat  = NsmSeat_NotSet;
    session->enState = NsmSessionState_Inactive;
    node_state_consumer_emit_session_state_changed_called = FALSE;
    nsm_session_set_default_session_state(session, TRUE, FALSE);

    if(node_state_consumer_emit_session_state_changed_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_session_deinit();

  g_free(session);

  return retval;
}

/**
 * nsm_session_disable_for_app_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_disable_for_app() function
 */
static gint nsm_session_disable_for_app_test()
{
  int retval = EXIT_SUCCESS;
  nsm_session_init();

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_register_session(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Inactive,
        NULL);

    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_emit_session_state_changed_called = FALSE;
    nsm_session_disable_for_app("Dancer");
    if(node_state_consumer_emit_session_state_changed_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_emit_session_state_changed_called = FALSE;
    nsm_session_disable_for_app("UnknownOwner");
    if(node_state_consumer_emit_session_state_changed_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_session_deinit();
  return retval;
}


/**
 * nsm_session_register_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_register() function
 */
static gint nsm_session_register_test()
{
  int retval = EXIT_SUCCESS;
  NsmSession_s *session = g_new0(NsmSession_s, 1);

  nsm_session_init();

  strcpy(session->sOwner, "owner");
  session->enState = NsmSessionState_Unregistered;
  if(nsm_session_register(session,FALSE,FALSE) != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    strcpy(session->sOwner, NSM_DEFAULT_SESSION_OWNER);
    session->enState = NsmSessionState_Unregistered;
    if(nsm_session_register(session,FALSE,FALSE) != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_session_deinit();
  g_free(session);
  return retval;
}


/**
 * nsm_session_get_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_get_state() function
 */
static gint nsm_session_get_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmSession_s *session = g_new0(NsmSession_s, 1);

  nsm_session_init();
  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_register_session(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Inactive,
        NULL);

    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    session->enState = NsmSessionState_Unregistered;
    strcpy(session->sName, "Dancing Session");
    session->enSeat = NsmSeat_Driver;
    nsm_session_get_state(session);

    if(session->enState != NsmSessionState_Inactive)
    {
      retval = EXIT_FAILURE;
    }

  }

  if(retval == EXIT_SUCCESS)
  {
    session->enState = NsmSessionState_Unregistered;
    strcpy(session->sName, "Unknown Session");
    session->enSeat = NsmSeat_Driver;
    nsm_session_get_state(session);

    if(session->enState != NsmSessionState_Unregistered)
    {
      retval = EXIT_FAILURE;
    }

  }

  nsm_session_deinit();
  g_free(session);
  return retval;
}


/**
 * nsm_session_on_register_session_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_on_register_session() function
 */
static gint nsm_session_on_register_session_test()
{
  int retval = EXIT_SUCCESS;
  gchar* big_name  = g_strnfill(NSM_MAX_SESSION_NAME_LENGTH  +1, 'n');
  gchar* big_owner = g_strnfill(NSM_MAX_SESSION_OWNER_LENGTH +1, 'o');

//  NsmErrorStatus_Parameter
  node_state_consumer_complete_register_session_error_code = NsmErrorStatus_NotSet;
  nsm_session_on_register_session(NULL, NULL, "name",    "owner",   NsmSeat_Last,   NsmSessionState_Unregistered, NULL);
  if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_complete_register_session_error_code = NsmErrorStatus_NotSet;
    nsm_session_on_register_session(NULL, NULL, "name",    "owner",   NsmSeat_NotSet, NsmSessionState_Unregistered, NULL);
    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_complete_register_session_error_code = NsmErrorStatus_NotSet;
    nsm_session_on_register_session(NULL, NULL, "name",    big_owner, NsmSeat_NotSet, NsmSessionState_Unregistered, NULL);
    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_complete_register_session_error_code = NsmErrorStatus_NotSet;
    nsm_session_on_register_session(NULL, NULL, big_name,  big_owner, NsmSeat_NotSet, NsmSessionState_Unregistered, NULL);
    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  node_state_consumer_complete_register_session_error_code = NsmErrorStatus_NotSet;

  g_free(big_name);
  g_free(big_owner);
  return retval;
}


/**
 * nsm_session_on_get_session_state_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_session_on_get_session_state() function
 */
static gint nsm_session_on_get_session_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmSession_s *session = g_new0(NsmSession_s, 1);
  gchar* big_name  = g_strnfill(NSM_MAX_SESSION_NAME_LENGTH  +1, 'n');

  nsm_session_init();

  if(retval == EXIT_SUCCESS)
  {
    nsm_session_on_register_session(NULL,
        NULL,
        "Dancing Session",
        "Dancer",
        NsmSeat_Driver,
        NsmSessionState_Inactive,
        NULL);

    if(node_state_consumer_complete_register_session_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  node_state_consumer_complete_get_session_state_state = NsmSessionState_Inactive;
  node_state_consumer_complete_get_session_state_error_code = NsmErrorStatus_NotSet;
  nsm_session_on_get_session_state(NULL, NULL, big_name, NsmSeat_Driver, NULL);

  if(node_state_consumer_complete_get_session_state_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_complete_get_session_state_state = NsmSessionState_Active;
    node_state_consumer_complete_get_session_state_error_code = NsmErrorStatus_NotSet;
    nsm_session_on_get_session_state(NULL, NULL, "Dancing Session", NsmSeat_Driver, NULL);

    if((node_state_consumer_complete_get_session_state_error_code != NsmErrorStatus_Ok) ||
       (node_state_consumer_complete_get_session_state_state != NsmSessionState_Inactive))
    {
      retval = EXIT_FAILURE;
    }

  }

  nsm_session_deinit();
  g_free(big_name);
  return retval;
}

static gint nsm_session_connect_signals_test()
{
  int retval = EXIT_SUCCESS;

  g_signal_connect_data_called = FALSE;
  nsm_session_connect_signals(NULL);
  if(g_signal_connect_data_called != TRUE)
  {
    retval = EXIT_FAILURE;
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

  retval = (retval == EXIT_SUCCESS) ? nsm_session_is_platform_session_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_reg_set_unreg_session_state_test()     : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_set_default_session_state_test()       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_disable_for_app_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_register_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_get_state_test()                       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_on_register_session_test()             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_on_get_session_state_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_session_connect_signals_test()                 : EXIT_FAILURE;

  return retval;
}
