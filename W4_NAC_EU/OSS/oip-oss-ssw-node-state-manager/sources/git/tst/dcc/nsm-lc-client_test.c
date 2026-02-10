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

#include "nsm-lc-client_test.h"


/**
 * nsm_lc_client_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_init() function
 */
static gint nsm_lc_client_init_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_init();
  nsm_lc_client_deinit();
  if(nsm_lc_clients_table != NULL)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_client_start_call_for_state_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_start_call_for_state() function
 */
static gint nsm_lc_client_start_call_for_state_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClient *client      = g_new(NsmLcClient, 1);
  guint       mode         = 1;

  nsm_lc_client_dbus_send_signal_called = FALSE;
  nsm_lc_client_start_call_for_state(client, &mode);
  if(nsm_lc_client_dbus_send_signal_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_set_mode_and_timeout_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_set_mode_and_timeout() function
 */
static gint nsm_lc_client_set_mode_and_timeout_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClient* client = NULL;
  guint new_modes = 0;

  client  = (gpointer)g_new(NsmLcClient, 1);
  client->mode_registered = 0;
  g_hash_table_lookup_return  = (gpointer)client;
  nsm_lc_client_set_mode_and_timeout(NULL, 3, 0, &new_modes);
  if(new_modes != 3)
  {
    retval = EXIT_FAILURE;
  }

  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_set_mode_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_set_mode() function
 */
static gint nsm_lc_client_set_mode_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClient* client = NULL;
  guint mode = 0;

  client  = (gpointer)g_new(NsmLcClient, 1);
  client->mode_registered = 0;
  g_hash_table_lookup_return  = (gpointer)client;
  nsm_lc_client_set_mode(NULL, 3);
  if(client->mode_registered != 3)
  {
    retval = EXIT_FAILURE;
  }

  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_confirm_timeout_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_confirm_timeout() function
 */
static gint nsm_lc_client_confirm_timeout_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClient* client = NULL;
  guint mode = 0;

  client  = (gpointer)g_new(NsmLcClient, 1);
  g_hash_table_lookup_return  = NULL;
  g_hash_table_lookup_called  = FALSE;
  nsm_lc_client_confirm_timeout(client);
  if(g_hash_table_lookup_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_complete_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_complete() function
 */
static gint nsm_lc_client_complete_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClient* client = NULL;
  guint mode = 0;

  client  = (gpointer)g_new(NsmLcClient, 1);
  g_hash_table_lookup_return  = client;
  client->mode_requested = NSM_SHUTDOWNTYPE_NOT;
  if(nsm_lc_client_complete(NULL, NsmErrorStatus_Ok) != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_requested = NSM_SHUTDOWNTYPE_NORMAL;

    nsm_lc_group_complete_client_called = FALSE;
    nsm_lc_group_complete_client_return = NsmErrorStatus_Ok;
    nsm_lc_client_complete(NULL, NsmErrorStatus_Ok);
    if(nsm_lc_group_complete_client_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_requested = NSM_SHUTDOWNTYPE_NORMAL;
    client->tm_source = 0;

    nsm_lc_group_complete_client_called = FALSE;
    nsm_lc_group_complete_client_return = NsmErrorStatus_Error;
    nsm_lc_client_complete(NULL, NsmErrorStatus_Error);
    if(nsm_lc_group_complete_client_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_requested = NSM_SHUTDOWNTYPE_NORMAL;
    client->tm_source = 1;

    nsm_lc_group_complete_client_called = FALSE;
    nsm_lc_group_complete_client_return = NsmErrorStatus_Error;
    nsm_lc_client_complete(NULL, NsmErrorStatus_Error);
    if(nsm_lc_group_complete_client_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  g_free(client);
  return retval;
}


/**
 * nsm_lc_client_broadcast_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_broadcast() function
 */
static gint nsm_lc_client_broadcast_test()
{
  int retval = EXIT_SUCCESS;
  guint mode = 3;
  NsmLcGroup* group = (gpointer)g_new(NsmLcGroup, 1);
  group->clients = NULL;

  g_list_foreach_user_data = 0;
  nsm_lc_client_broadcast(group, mode);
  if(g_list_foreach_user_data != 3)
  {
    retval = EXIT_FAILURE;
  }

  g_free(group);

  return retval;
}


/**
 * nsm_lc_client_send_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_send() function
 */
static gint nsm_lc_client_send_test()
{
  int retval = EXIT_SUCCESS;

  NsmLcClient* client = (gpointer)g_new(NsmLcClient, 1);
  guint mode = 5;

  client->group = (gpointer)g_new(NsmLcGroup,  1);
  client->group->name = g_strdup("default");
  nsm_lc_client_old_dbus_call_called = FALSE;
  nsm_lc_client_send(client, mode);
  if(nsm_lc_client_old_dbus_call_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  g_free(client->group->name);

  client->group->name = g_strdup("other");
  nsm_lc_client_dbus_send_signal_called = FALSE;
  nsm_lc_client_send(client, mode);
  if(nsm_lc_client_dbus_send_signal_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  g_free(client->group->name);

  g_free(client->group);
  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_register_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_register() function
 */
static gint nsm_lc_client_register_test()
{
  int retval = EXIT_SUCCESS;
  guint mode = 3;
  gchar* id;

  nsm_lc_group_add_client_client = NULL;
  g_list_foreach_user_data = 0;
  nsm_lc_group_add_client_return = NsmErrorStatus_Ok;
  nsm_lc_client_register("default",0,5,"app1",&id);
  if((nsm_lc_group_add_client_client !=NULL) && (nsm_lc_group_add_client_client->mode_registered != 5))
  {
    retval = EXIT_FAILURE;
  }
  if(nsm_lc_group_add_client_client !=NULL)
  {
    nsm_lc_client_free((gpointer) nsm_lc_group_add_client_client);
    nsm_lc_group_add_client_client = NULL;
  }

  g_list_foreach_user_data = 0;
  nsm_lc_group_add_client_return = NsmErrorStatus_Error;
  nsm_lc_client_register("default",0,5,"app1",&id);
  if((nsm_lc_group_add_client_client !=NULL) && (nsm_lc_group_add_client_client->mode_registered != 5))
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_client_unregister_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_unregister() function
 */
static gint nsm_lc_client_unregister_test()
{
  int retval = EXIT_SUCCESS;
  guint mode = 3;
  guint new_modes = 0;
  gchar* id;
  NsmLcClient* client = (gpointer)g_new(NsmLcClient, 1);

  client->mode_registered = 3;
  nsm_lc_group_add_client_client = NULL;
  g_list_foreach_user_data = 0;
  nsm_lc_group_add_client_return = NsmErrorStatus_Ok;
  g_hash_table_lookup_return = NULL;
  nsm_lc_client_unregister("id", 3, &new_modes);

  if(client->mode_registered != 3)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_registered = NSM_SHUTDOWNTYPE_FAST;
    g_hash_table_lookup_return = client;
    nsm_lc_client_unregister("id", 1, &new_modes);
    if(new_modes != 2)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_registered = 3;
    client->mode_registered = NSM_SHUTDOWNTYPE_FAST;
    g_hash_table_lookup_return = client;
    nsm_lc_client_unregister("id", 1, NULL);
    if(client->mode_registered != 2)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    client->mode_registered = 3;
    client->mode_registered = NSM_SHUTDOWNTYPE_NOT;
    g_hash_table_lookup_return = client;
    nsm_lc_group_remove_client_called = FALSE;
    nsm_lc_client_unregister("id", 1, NULL);
    if(nsm_lc_group_remove_client_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_init_deinit_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_start_call_for_state_test()   : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_set_mode_and_timeout_test()   : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_set_mode_test()               : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_confirm_timeout_test()        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_complete_test()               : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_broadcast_test()              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_send_test()                   : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_register_test()               : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_unregister_test()             : EXIT_FAILURE;

  return retval;
}
