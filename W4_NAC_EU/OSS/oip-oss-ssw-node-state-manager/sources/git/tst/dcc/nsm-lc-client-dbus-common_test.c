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

#include "nsm-lc-client-dbus-common_test.h"
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */
#include <gio/gio.h> /* gdbus      */

#define TEST_ERROR g_quark_from_static_string("test-error")

static gboolean NsmLcClientDBusCommonBusVanishedCb_return = FALSE;

static gboolean NsmLcClientDBusCommonBusVanishedCb_cb(gpointer user_data)
{
  return NsmLcClientDBusCommonBusVanishedCb_return;
}


/**
 * nsm_lc_client_dbus_common_free_bus_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_free_bus() function
 */
static gint nsm_lc_client_dbus_common_free_bus_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcDbusClientCommonBus *bus = g_new0(NsmLcDbusClientCommonBus, 1);

  bus->watch_id = 5;
  g_bus_unwatch_name_called = FALSE;
  nsm_lc_client_dbus_common_free_bus(bus);
  if(g_bus_unwatch_name_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    bus = g_new0(NsmLcDbusClientCommonBus, 1);
    bus->watch_id = 0;
    g_bus_unwatch_name_called = FALSE;
    nsm_lc_client_dbus_common_free_bus(bus);
    if(g_bus_unwatch_name_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_init() function
 */
static gint nsm_lc_client_dbus_common_init_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_dbus_common_watched_names = NULL;
  nsm_lc_client_dbus_common_init();
  if(nsm_lc_client_dbus_common_watched_names == NULL)
  {
    retval = EXIT_FAILURE;
  }
  else
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }


  return retval;
}


/**
 * nsm_lc_dbus_client_common_add_bus_watch_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_dbus_client_common_add_bus_watch() function
 */
static gint nsm_lc_dbus_client_common_add_bus_watch_test()
{
  int retval = EXIT_SUCCESS;
  gpointer watch_id;


  g_bus_watch_name_on_connection_called = FALSE;
  g_bus_watch_name_on_connection_return = 0;
  nsm_lc_client_dbus_common_watched_names = NULL;

  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                  &g_str_equal,
                                                                  &g_free,
                                                                  &nsm_lc_client_dbus_common_free_bus);
  nsm_lc_dbus_client_common_add_bus_watch(NULL, "bus1", NULL, NULL, &watch_id);
  g_free(g_list_prepend_data);
  g_list_prepend_data = NULL;
  if(g_bus_watch_name_on_connection_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    g_bus_watch_name_on_connection_called = FALSE;
    nsm_lc_dbus_client_common_add_bus_watch(NULL, "bus1", NULL, NULL, &watch_id);
    g_free(g_list_prepend_data);
    g_list_prepend_data = NULL;
    if(g_bus_watch_name_on_connection_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_deinit() function
 */
static gint nsm_lc_client_dbus_common_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                  &g_str_equal,
                                                                  &g_free,
                                                                  &nsm_lc_client_dbus_common_free_bus);
  nsm_lc_client_dbus_common_deinit();
  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_dbus_common_watched_names = NULL;
    nsm_lc_client_dbus_common_deinit();
    if(nsm_lc_client_dbus_common_watched_names != NULL)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_get_app_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_get_app() function
 */
static gint nsm_lc_client_dbus_common_get_app_test()
{
  int retval = EXIT_SUCCESS;
  GDbusConnectionCallSyncCall calls[1];
  GError   *error = NULL;
  gchar*    app   = NULL;

  g_dbus_connection_call_sync_stub_control.calls = calls;
  g_dbus_connection_call_sync_stub_control.count = 0;
  calls[0].rval  = NULL;
  calls[0].error = NULL;
  g_set_error(&calls[0].error, TEST_ERROR, 0, NULL);
  app = nsm_lc_client_dbus_common_get_app(NULL, NULL);
  if(g_strcmp0("Unknown", app) != 0)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    calls[0].error = NULL;
    g_dbus_connection_call_sync_stub_control.count = 0;
    g_file_read_link_stub_ctrl.error  = NULL;
    g_file_read_link_stub_ctrl.retval = "test123";
    app = nsm_lc_client_dbus_common_get_app(NULL, NULL);
    if(g_strcmp0("test123", app) != 0)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    calls[0].error = NULL;
    g_dbus_connection_call_sync_stub_control.count = 0;
    g_file_read_link_stub_ctrl.error  = NULL;
    g_set_error(&g_file_read_link_stub_ctrl.error, TEST_ERROR, 0, NULL);
    g_file_read_link_stub_ctrl.retval = "test123";
    app = nsm_lc_client_dbus_common_get_app(NULL, NULL);
    if(g_strcmp0("Unknown", app) != 0)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_name_vanished_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_name_vanished() function
 */
static gint nsm_lc_client_dbus_common_name_vanished_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcDbusClientCommonBus *bus = NULL;
  NsmLcDbusClientCommonBusClient *client = NULL;


  client  = g_new0(NsmLcDbusClientCommonBusClient, 1);
  NsmLcClientDBusCommonBusVanishedCb_return = TRUE;
  client->cb = NsmLcClientDBusCommonBusVanishedCb_cb;
  bus = g_new0(NsmLcDbusClientCommonBus, 1);
  bus->watch_id = 0;
  bus->name = g_strdup("bus1");
  bus->client_list = g_list_prepend(bus->client_list, client);

  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                    &g_str_equal,
                                                                    &g_free,
                                                                    &nsm_lc_client_dbus_common_free_bus);
  g_hash_table_insert(nsm_lc_client_dbus_common_watched_names,
                      g_strdup(bus->name),
                      bus);

  nsm_lc_client_dbus_common_name_vanished(NULL, "", bus);
  if(g_list_length(bus->client_list) == 0)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    NsmLcClientDBusCommonBusVanishedCb_return = FALSE;
    nsm_lc_client_dbus_common_name_vanished(NULL, "", bus);
    if(g_list_length(bus->client_list) != 0)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }

  return retval;
}


/**
 * nsm_lc_client_dbus_common_remove_bus_watch_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_client_dbus_common_remove_bus_watch() function
 */
static gint nsm_lc_client_dbus_common_remove_bus_watch_test()
{
  int retval = EXIT_SUCCESS;
  NsmLcDbusClientCommonBus *bus = NULL;
  NsmLcDbusClientCommonBusClient *client = NULL;
  NsmLcDbusClientCommonBusClient *client2 = NULL;

  client  = g_new0(NsmLcDbusClientCommonBusClient, 1);
  bus = g_new0(NsmLcDbusClientCommonBus, 1);
  bus->watch_id = 0;
  bus->name = g_strdup("bus1");
  bus->client_list = g_list_prepend(bus->client_list, client);


  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                    &g_str_equal,
                                                                    &g_free,
                                                                    &nsm_lc_client_dbus_common_free_bus);
  g_hash_table_insert(nsm_lc_client_dbus_common_watched_names,
                      g_strdup(bus->name),
                      bus);

  nsm_lc_client_dbus_common_remove_bus_watch(client);


  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }

  //--------------------------------------------------------------
  client  = g_new0(NsmLcDbusClientCommonBusClient, 1);
  bus = g_new0(NsmLcDbusClientCommonBus, 1);
  bus->watch_id = 0;
  bus->name = g_strdup("bus1");
  bus->client_list = g_list_prepend(bus->client_list, client);


  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                    &g_str_equal,
                                                                    &g_free,
                                                                    &nsm_lc_client_dbus_common_free_bus);
  g_hash_table_insert(nsm_lc_client_dbus_common_watched_names,
                      g_strdup(bus->name),
                      bus);


  nsm_lc_client_dbus_common_remove_bus_watch(client2);

  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }

  client  = g_new0(NsmLcDbusClientCommonBusClient, 1);
  client2 = g_new0(NsmLcDbusClientCommonBusClient, 1);
  bus = g_new0(NsmLcDbusClientCommonBus, 1);
  bus->watch_id = 0;
  bus->name = g_strdup("bus1");
  bus->client_list = g_list_prepend(bus->client_list, client);
  bus->client_list = g_list_prepend(bus->client_list, client2);

  nsm_lc_client_dbus_common_watched_names = g_hash_table_new_full(&g_str_hash,
                                                                    &g_str_equal,
                                                                    &g_free,
                                                                    &nsm_lc_client_dbus_common_free_bus);
  g_hash_table_insert(nsm_lc_client_dbus_common_watched_names,
                      g_strdup(bus->name),
                      bus);

  nsm_lc_client_dbus_common_remove_bus_watch(client2);


  if(nsm_lc_client_dbus_common_watched_names != NULL)
  {
    g_hash_table_destroy(nsm_lc_client_dbus_common_watched_names);
    nsm_lc_client_dbus_common_watched_names = NULL;
  }
  g_free(client2);

  return retval;
}


int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_free_bus_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_init_test()                          : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_dbus_client_common_add_bus_watch_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_deinit_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_get_app_test()                       : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_name_vanished_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_client_dbus_common_remove_bus_watch_test()              : EXIT_FAILURE;

  return retval;
}
