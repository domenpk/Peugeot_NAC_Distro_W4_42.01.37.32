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

#include "nsm-lc-client-dbus_test.h"
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */


/**
 * nsm_lc_client_dbus_free_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_free() function
 */
static gint nsm_lc_client_dbus_free_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcCLientDbus *client = NULL;

  client = g_new(NsmLcCLientDbus, 1);
  nsm_lc_client_unregister_called = FALSE;
  nsm_lc_client_dbus_common_remove_bus_watch_called = FALSE;
  client->id = NULL;
  client->watch_id = NULL;
  nsm_lc_client_dbus_free(client);
  if((nsm_lc_client_unregister_called != FALSE) || (nsm_lc_client_dbus_common_remove_bus_watch_called != FALSE))
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    client = g_new(NsmLcCLientDbus, 1);
    nsm_lc_client_unregister_called = FALSE;
    nsm_lc_client_dbus_common_remove_bus_watch_called = FALSE;
    client->id = g_strdup("");
    client->watch_id = NULL;
    nsm_lc_client_dbus_free(client);
    if((nsm_lc_client_unregister_called != TRUE) || (nsm_lc_client_dbus_common_remove_bus_watch_called != FALSE))
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    client = g_new(NsmLcCLientDbus, 1);
    nsm_lc_client_unregister_called = FALSE;
    nsm_lc_client_dbus_common_remove_bus_watch_called = FALSE;
    client->id = g_strdup("");
    client->watch_id = "";
    nsm_lc_client_dbus_free(client);
    if((nsm_lc_client_unregister_called != TRUE) || (nsm_lc_client_dbus_common_remove_bus_watch_called != TRUE))
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_dbus_client_request_complete_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_request_complete() function
 */
static gint nsm_lc_dbus_client_request_complete_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_complete_called = FALSE;
  nsm_lc_dbus_client_request_complete(NULL, NULL, NULL, 0, NULL);
  if(nsm_lc_client_complete_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_client_dbus_send_signal_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_send_signal() function
 */
static gint nsm_lc_client_dbus_send_signal_test()
{
  int retval = EXIT_SUCCESS;

  nsm_shutdown_emit_lifecycle_request_called = FALSE;
  nsm_lc_client_dbus_send_signal("", 0);
  if(nsm_shutdown_emit_lifecycle_request_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_client_dbus_name_vanished_test
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_name_vanished() function
 */
static gint nsm_lc_client_dbus_name_vanished_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcCLientDbus *client = NULL;

  client = g_new(NsmLcCLientDbus, 1);
  client->id = g_strdup("");
  nsm_lc_client_unregister_called = FALSE;
  nsm_lc_client_dbus_name_vanished(client);
  if(nsm_lc_client_unregister_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  g_free(client);
  return retval;
}


/**
 * nsm_lc_client_dbus_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_init() function
 */
static gint nsm_lc_client_dbus_init_test()
{
  int retval = EXIT_SUCCESS;

  g_hash_table_new_full_called = FALSE;
  nsm_lc_client_dbus_init();
  if(g_hash_table_new_full_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_dbus_client_register_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_register() function
 */
static gint nsm_lc_dbus_client_register_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_register_return = NsmErrorStatus_Error;
  nsm_lc_dbus_client_common_add_bus_watch_called = FALSE;
  nsm_lc_client_dbus_common_get_app_return = g_strdup("app1");
  nsm_lc_dbus_client_register(NULL, NULL, "test", 0, 0, NULL);
  if(nsm_lc_dbus_client_common_add_bus_watch_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    nsm_lc_client_register_return = NsmErrorStatus_Ok;
    nsm_lc_dbus_client_common_add_bus_watch_called = FALSE;
    nsm_lc_client_dbus_common_get_app_return = g_strdup("app1");
    nsm_lc_dbus_client_register(NULL, NULL, "test", 0, 0, NULL);
    if(nsm_lc_dbus_client_common_add_bus_watch_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    nsm_lc_client_register_return = NsmErrorStatus_Ok;
    nsm_lc_dbus_client_common_add_bus_watch_called = FALSE;
    nsm_lc_client_dbus_common_get_app_return = g_strdup("app1");
    nsm_lc_dbus_client_register(NULL, NULL, "default", 0, 0, NULL);
    if(nsm_lc_dbus_client_common_add_bus_watch_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_export_if_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_export_if() function
 */
static gint nsm_lc_client_dbus_export_if_test()
{
  int retval = EXIT_SUCCESS;

  g_dbus_interface_skeleton_export_stub_set_error = FALSE;
  if(nsm_lc_client_dbus_export_if(NULL) != NsmErrorStatus_Ok)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    g_dbus_interface_skeleton_export_stub_set_error = TRUE;
    if(nsm_lc_client_dbus_export_if(NULL) != NsmErrorStatus_Dbus)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_dbus_client_un_register_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_un_register() function
 */
static gint nsm_lc_dbus_client_un_register_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcCLientDbus *client = NULL;

  g_hash_table_lookup_return = NULL;
  nsm_shutdown_complete_un_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
  nsm_lc_dbus_client_un_register(NULL, NULL, NULL, 0, NULL);
  if(nsm_shutdown_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Error)
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    client = g_new(NsmLcCLientDbus, 1);
    client->id = g_strdup("");
    nsm_lc_client_unregister_return = NsmErrorStatus_Error;
    g_hash_table_lookup_return = client;
    g_hash_table_remove_called = FALSE;
    nsm_lc_dbus_client_un_register(NULL, NULL, NULL, 0, NULL);
    if(g_hash_table_remove_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
    if(client->id != NULL)
    {
      g_free(client->id);
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    client = g_new(NsmLcCLientDbus, 1);
    client->id = g_strdup("");
    nsm_lc_client_unregister_return = NsmErrorStatus_Ok;

    g_hash_table_lookup_return = client;
    g_hash_table_remove_called = FALSE;
    nsm_lc_client_unregister_new_modes = NSM_SHUTDOWNTYPE_NORMAL;
    nsm_lc_dbus_client_un_register(NULL, NULL, NULL, 0, NULL);
    if(g_hash_table_remove_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
    if(client->id != NULL)
    {
      g_free(client->id);
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    client = g_new(NsmLcCLientDbus, 1);
    client->id = g_strdup("");
    nsm_lc_client_unregister_return = NsmErrorStatus_Ok;

    g_hash_table_lookup_return = client;
    g_hash_table_remove_called = FALSE;
    nsm_lc_client_unregister_new_modes = NSM_SHUTDOWNTYPE_NOT;
    nsm_lc_dbus_client_un_register(NULL, NULL, NULL, 0, NULL);
    if(g_hash_table_remove_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
    if(client->id != NULL)
    {
      g_free(client->id);
    }
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_deinit() function
 */
static gint nsm_lc_client_dbus_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_dbus_skeleton = NULL;
  nsm_lc_client_dbus_conn = NULL;
  nsm_lc_client_dbus_watch_map = NULL;
  g_object_unref_called = FALSE;
  g_hash_table_destroy_called = FALSE;
  nsm_lc_client_dbus_deinit();
  if((g_object_unref_called == TRUE) || (g_hash_table_destroy_called == TRUE))
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_dbus_skeleton = (NsmShutdown*)1;
    nsm_lc_client_dbus_conn = (GDBusConnection*)1;
    nsm_lc_client_dbus_watch_map = (GHashTable*)1;
    nsm_lc_client_dbus_deinit();
    if((nsm_lc_client_dbus_skeleton  != NULL) ||
       (nsm_lc_client_dbus_conn      != NULL) ||
       (nsm_lc_client_dbus_watch_map != NULL))
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_free_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_request_complete_test()            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_send_signal_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_name_vanished_test()               : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_init_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_register_test()                    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_export_if_test()                   : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_un_register_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_deinit_test()                      : EXIT_FAILURE;

  return retval;
}
