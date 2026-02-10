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

#include "nsm-lc-client-old-dbus_test.h"
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */
#include <gio/gio.h> /* gdbus      */

#define TEST_ERROR g_quark_from_static_string("test-error")



/**
 * nsm_lc_client_dbus_old_init_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_old_init()   and
 *       nsm_lc_client_old_dbus_deinit() functions
 */
static gint nsm_lc_client_dbus_old_init_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_dbus_old_init();
  g_object_unref_called = FALSE;
  nsm_lc_client_old_dbus_deinit();
  if(nsm_lc_client_old_dbus_clients != NULL)
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    nsm_lc_client_old_dbus_conn = (GDBusConnection*)(1);
    nsm_lc_client_old_dbus_deinit();
    if(g_object_unref_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
    nsm_lc_client_old_dbus_conn = NULL;
  }
  return retval;
}


/**
 * nsm_lc_client_old_dbus_setup_callbacks_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_old_dbus_setup_callbacks() function
 */
static gint nsm_lc_client_old_dbus_setup_callbacks_test()
{
  int retval = EXIT_SUCCESS;

  g_signal_connect_data_called = FALSE;
  nsm_lc_client_old_dbus_setup_callbacks(NULL, NULL);
  if(g_signal_connect_data_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}


/**
 * nsm_lc_client_old_dbus_name_vanished_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_old_dbus_name_vanished() function
 */
static gint nsm_lc_client_old_dbus_name_vanished_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);

  nsm_lc_client_old_dbus_conn = NULL;
  client->id = g_strdup("");
  nsm_lc_client_dbus_old_init();
  nsm_lc_client_unregister_called = FALSE;

  nsm_lc_client_old_dbus_name_vanished(client);

  if(nsm_lc_client_unregister_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }
  nsm_lc_client_old_dbus_deinit();
  return retval;
}


/**
 * nsm_lc_client_dbus_old_pending_timeout_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_old_pending_timeout() function
 */
static gint nsm_lc_client_dbus_old_pending_timeout_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);

  client->id = g_strdup("abc123");

  nsm_lc_client_dbus_old_pending_timeout(client);

  if(g_strcmp0(nsm_lc_client_complete_id, "abc123") != 0)
  {
    retval = EXIT_FAILURE;
  }

  g_free(client->id);
  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_dbus_old_clients_equal_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_old_clients_equal() function
 */
static gint nsm_lc_client_dbus_old_clients_equal_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);
  guint x = 5;

  client->req_id = 5;
  if(nsm_lc_client_dbus_old_clients_equal(NULL, client, &x) != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  g_free(client);

  return retval;
}


/**
 * nsm_lc_client_old_dbus_call_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_old_dbus_call() function
 */
static gint nsm_lc_client_old_dbus_call_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);
  guint x = 5;

  client->id = g_strdup("abc123");
  client->req_id = 5;

  nsm_lc_client_dbus_old_init();
  g_hash_table_insert(nsm_lc_client_old_dbus_clients, g_strdup(client->id), client);

  g_dbus_connection_call_stub_called = FALSE;
  nsm_lc_client_old_dbus_call("abc123", 0, 1);
  if(g_dbus_connection_call_stub_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    g_dbus_connection_call_stub_called = FALSE;
    nsm_lc_client_old_dbus_call("def456", 0, 1);
    if(g_dbus_connection_call_stub_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_lc_client_old_dbus_deinit();

  return retval;
}


/**
 * nsm_lc_dbus_client_on_complete_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_on_complete() function
 */
static gint nsm_lc_dbus_client_on_complete_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);
  guint x = 5;

  client->id = g_strdup("abc123");
  client->req_id = 5;
  client->pending_source = 0;

  nsm_lc_client_dbus_old_init();
  g_hash_table_insert(nsm_lc_client_old_dbus_clients, g_strdup(client->id), client);
  nsm_lc_client_complete_called = FALSE;

  nsm_lc_dbus_client_on_complete(NULL, NULL, 5, 0, NULL);
  if(nsm_lc_client_complete_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_complete_called = FALSE;
    client->pending_source = 1;

    nsm_lc_dbus_client_on_complete(NULL, NULL, 5, 0, NULL);
    if(nsm_lc_client_complete_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    node_state_consumer_complete_lifecycle_request_complete_error_code = 0;
    nsm_lc_dbus_client_on_complete(NULL, NULL, 3, 0, NULL);
    if(node_state_consumer_complete_lifecycle_request_complete_error_code != NsmErrorStatus_Error)
    {
      retval = EXIT_FAILURE;
    }
  }


  nsm_lc_client_old_dbus_deinit();
  return retval;
}


/**
 * nsm_lc_client_old_dbus_free_client_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_old_dbus_free_client() function
 */
static gint nsm_lc_client_old_dbus_free_client_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);

  client->id = NULL;
  nsm_lc_client_unregister_called = FALSE;
  nsm_lc_client_old_dbus_free_client(client);
  if(nsm_lc_client_unregister_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    client = g_new0(NsmLcClientDbusOld, 1);
    client->pending_source = 1;
    client->cancellable = (GCancellable*)(1);
    client->watch_id = (gpointer)(1);
    g_source_remove_called = FALSE;
    g_cancellable_cancel_called = FALSE;
    nsm_lc_client_dbus_common_remove_bus_watch_called = FALSE;
    nsm_lc_client_old_dbus_free_client(client);
    if((g_source_remove_called != TRUE) || (g_cancellable_cancel_called != TRUE) || (nsm_lc_client_dbus_common_remove_bus_watch_called != TRUE) )
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_dbus_client_on_un_register_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_on_un_register() function
 */
static gint nsm_lc_dbus_client_on_un_register_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client1 = g_new0(NsmLcClientDbusOld, 1);

  client1->id       = g_strdup("client1");
  client1->bus_name = g_strdup("bus1");
  client1->obj_path = g_strdup("path1");

  nsm_lc_client_dbus_old_init();
  g_hash_table_insert(nsm_lc_client_old_dbus_clients, g_strdup(client1->id), client1);

  nsm_lc_client_unregister_return = NsmErrorStatus_Error;
  node_state_consumer_complete_un_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
  nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus1", "path1", 1, NULL);
  if(node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Error)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus2", "path1", 1, NULL);
    if(node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus1", "path2", 1, NULL);
    if(node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus2", "path2", 1, NULL);
    if(node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_unregister_return = NsmErrorStatus_Ok;
    nsm_lc_client_unregister_new_modes = NSM_SHUTDOWNTYPE_NORMAL;
    node_state_consumer_complete_un_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
    nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus1", "path1", 1, NULL);
    if(node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Ok)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_unregister_return = NsmErrorStatus_Ok;
    nsm_lc_client_unregister_new_modes = NSM_SHUTDOWNTYPE_NOT;
    node_state_consumer_complete_un_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
    nsm_lc_dbus_client_on_un_register(NULL, NULL, "bus1", "path1", 1, NULL);
    if((node_state_consumer_complete_un_register_shutdown_client_error_code != NsmErrorStatus_Ok) || g_hash_table_size(nsm_lc_client_old_dbus_clients) != 0)
    {
      retval = EXIT_FAILURE;
    }
  }

  nsm_lc_client_old_dbus_deinit();

  return retval;
}


/**
 * nsm_lc_client_dbus_lc_request_finish_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_lc_request_finish() function
 */
static gint nsm_lc_client_dbus_lc_request_finish_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcClientDbusOld* client = g_new0(NsmLcClientDbusOld, 1);
  GDbusConnectionCallFinishCall call[1];
  //
  //  /* Initialize g_dbus_connection_call_finish returns */
  g_dbus_connection_call_finish_stub_ctrl.calls = call;
  g_dbus_connection_call_finish_stub_ctrl.count = 0;
  call[0].retval    = NULL;
  call[0].out_error = NULL;
  g_set_error(&call[0].out_error, TEST_ERROR, 0, NULL);
  nsm_lc_client_complete_called = FALSE;
  nsm_lc_client_dbus_lc_request_finish(NULL, NULL, client);
  if(nsm_lc_client_complete_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    g_dbus_connection_call_finish_stub_ctrl.count = 0;
    call[0].retval    = NULL;
    call[0].out_error = NULL;
    g_set_error(&call[0].out_error, G_IO_ERROR, G_IO_ERROR_CANCELLED, NULL);
    nsm_lc_client_complete_called = FALSE;
    nsm_lc_client_dbus_lc_request_finish(NULL, NULL, client);
    if(nsm_lc_client_complete_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    call[0].out_error = NULL;
    g_dbus_connection_call_finish_stub_ctrl.count = 0;
    call[0].retval = g_variant_new("(i)", NsmErrorStatus_Error);
    nsm_lc_client_complete_called = FALSE;
    nsm_lc_client_dbus_lc_request_finish(NULL, NULL, client);
    if(nsm_lc_client_complete_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    call[0].out_error = NULL;
    g_dbus_connection_call_finish_stub_ctrl.count = 0;
    call[0].retval = g_variant_new("(i)", NsmErrorStatus_ResponsePending);
    g_timeout_add_stub_called = FALSE;
    nsm_lc_client_dbus_lc_request_finish(NULL, NULL, client);
    if(g_timeout_add_stub_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  g_free(client);
  return retval;
}
/**
 * nsm_lc_client_old_on_register_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_old_on_register() function
 */
static gint nsm_lc_client_old_on_register_test()
{
  int retval = EXIT_SUCCESS;

  node_state_consumer_complete_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
  /*invalid bus name, invalid path name*/
  nsm_lc_client_old_on_register(NULL, NULL, "bus1", "path1", 3, 100, NULL);
  if(node_state_consumer_complete_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }

  if (retval == EXIT_SUCCESS)
  {
    /*invalid bus name, valid path name*/
    node_state_consumer_complete_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
    nsm_lc_client_old_on_register(NULL, NULL, "bus1", "/path1", 3, 100, NULL);
    if(node_state_consumer_complete_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if (retval == EXIT_SUCCESS)
  {
    /*valid bus name, invalid path name*/
    node_state_consumer_complete_register_shutdown_client_error_code = NsmErrorStatus_NotSet;
    nsm_lc_client_old_on_register(NULL, NULL, "bus1.com", "path1", 3, 100, NULL);
    if(node_state_consumer_complete_register_shutdown_client_error_code != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_old_init_deinit_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_old_dbus_setup_callbacks_test()                  : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_old_dbus_name_vanished_test()                    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_old_pending_timeout_test()                  : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_old_clients_equal_test()                    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_old_dbus_call_test()                             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_on_complete_test()                          : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_old_dbus_free_client_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_on_un_register_test()                       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_lc_request_finish_test()                    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_old_on_register_test()                           : EXIT_FAILURE;

  return retval;
}
