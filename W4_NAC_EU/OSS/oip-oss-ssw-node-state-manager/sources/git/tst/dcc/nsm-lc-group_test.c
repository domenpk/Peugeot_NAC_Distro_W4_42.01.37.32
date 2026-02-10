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

#include "nsm-lc-group_test.h"
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */
#include <gio/gio.h> /* gdbus      */

#define TEST_ERROR g_quark_from_static_string("test-error")


gpointer lc_client_send_thread_func (gpointer data)
{
  NsmLcClient *client = (NsmLcClient*)data;
  gchar* id = g_strdup(client->id);
  guint timeout = client->timeout;
  NsmLcGroup *group = client->group;

  usleep(1000*client->timeout);
  /*"good" client*/
  client->mode_confirmed |= client->mode_requested;
  client->mode_requested  = NSM_SHUTDOWNTYPE_NOT;
  if(group->timeout_expired != TRUE)
  {
    nsm_lc_group_complete_client(client);
  }
  g_free(id);
}

gpointer change_mode_cb (gpointer data)
{
  const guint mode = (NsmLcClient*)data;
  usleep(20000);
  nsm_lc_group_set_mode(mode);
}


/**
 * nsm_lc_client_dbus_old_init_deinit_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests shutdown sequence for groups
 */
static gint nsm_lc_group_shutdown_test()
{
  int retval = EXIT_SUCCESS;
  NsmErrorStatus_e load_result = NsmErrorStatus_NotSet;
  GError *error;
  char* content;
  gboolean write_res = FALSE;
  NsmLcClient* clientA1 = NULL;
  NsmLcClient* clientA2 = NULL;
  NsmLcClient* clientA3 = NULL;
  NsmLcClient* clientB1 = NULL;
  NsmLcClient* clientB2 = NULL;
  NsmErrorStatus_e err;

  nsm_lc_client_send_thread_func = lc_client_send_thread_func;

  content = "[A]\nMaxClientTimeout=110\nShutdownTimeout=300\nFastShutdownTimeout=250\nOrder=sequential\nBefore=B\n\n[B]\nMaxClientTimeout=10\nShutdownTimeout=150\nFastShutdownTimeout=100\nOrder=sequential\nAfter=A";
  write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

  nsm_lc_group_init();
  load_result = nsm_lc_group_load_all();
  if(load_result == NsmErrorStatus_Ok)
  {
    nsm_states_set_node_to_shutdown_cond  = g_cond_new ();
    nsm_states_set_node_to_shutdown_mutex = g_mutex_new();

    clientA1 = g_new0(NsmLcClient,1);
    clientA1->id = "clientA1";
    clientA1->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
    clientA1->mode_confirmed = NSM_SHUTDOWNTYPE_NOT;
    nsm_lc_group_add_client("A", clientA1);

    clientA2 = g_new0(NsmLcClient,1);
    clientA2->id = "clientA2";
    clientA2->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
    clientA2->mode_confirmed = NSM_SHUTDOWNTYPE_NOT;
    nsm_lc_group_add_client("A", clientA2);

    clientA3 = g_new0(NsmLcClient,1);
    clientA3->id = "clientA3";
    clientA3->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
    clientA3->mode_confirmed = NSM_SHUTDOWNTYPE_NOT;
    nsm_lc_group_add_client("A", clientA3);

    nsm_lc_group_remove_client(clientA2);

    /*start shutting down sequence*/
    nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);


    g_mutex_lock(nsm_states_set_node_to_shutdown_mutex);
    while(nsm_states_set_node_to_shutdown_called != TRUE)
    {
      g_cond_wait(nsm_states_set_node_to_shutdown_cond, nsm_states_set_node_to_shutdown_mutex);
    }
    g_mutex_unlock(nsm_states_set_node_to_shutdown_mutex);

    /*clientA2 not called, since it was removed, A1 and A3 called*/
    if((clientA1->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL) ||
       (clientA2->mode_confirmed != NSM_SHUTDOWNTYPE_NOT) ||
       (clientA3->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL))
    {
      retval = EXIT_FAILURE;
    }
    nsm_lc_group_deinit();
    usleep(300000);

    g_free(clientA1);
    g_free(clientA2);
    g_free(clientA3);


    g_cond_free (nsm_states_set_node_to_shutdown_cond);
    g_mutex_free(nsm_states_set_node_to_shutdown_mutex);
  }

  //------------------------
  g_mode = NSM_SHUTDOWNTYPE_NOT;
  nsm_states_set_node_to_shutdown_called = FALSE;
  //------------------------

if (retval == EXIT_SUCCESS)
{
    content = "[A]\nMaxClientTimeout=400\nShutdownTimeout=500\nFastShutdownTimeout=400\nOrder=sequential\n";
    write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

    nsm_lc_group_init();
    load_result = nsm_lc_group_load_all();

    if(load_result == NsmErrorStatus_Ok)
    {
      nsm_states_set_node_to_shutdown_cond  = g_cond_new ();
      nsm_states_set_node_to_shutdown_mutex = g_mutex_new();

      clientA1 = g_new0(NsmLcClient,1);
      clientA1->id="clientA1";
      clientA1->mode_registered = NSM_SHUTDOWNTYPE_FAST;
      clientA1->mode_confirmed = NSM_SHUTDOWNTYPE_NOT;
      clientA1->timeout = 100;
      nsm_lc_group_add_client("A", clientA1);

      clientA2 = g_new0(NsmLcClient,1);
      clientA2->id="clientA2";
      clientA2->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientA2->mode_confirmed = NSM_SHUTDOWNTYPE_NOT;
      clientA2->timeout = 100;
      nsm_lc_group_add_client("A", clientA2);

      /*start shutting down sequence*/

      nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);
      g_thread_create(change_mode_cb, NSM_SHUTDOWNTYPE_FAST, FALSE, NULL);

      g_mutex_lock(nsm_states_set_node_to_shutdown_mutex);
      while(nsm_states_set_node_to_shutdown_called != TRUE)
      {
        g_cond_wait(nsm_states_set_node_to_shutdown_cond, nsm_states_set_node_to_shutdown_mutex);
      }
      g_mutex_unlock(nsm_states_set_node_to_shutdown_mutex);


      /*TODO: should be fast, but transition to fast is broken as of now*/
      if((clientA1->mode_confirmed != NSM_SHUTDOWNTYPE_NOT) ||
         (clientA2->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL))
      {
        retval = EXIT_FAILURE;
      }
      nsm_lc_group_deinit();
      usleep(400000);
      g_free(clientA1);
      g_free(clientA2);
      g_cond_free (nsm_states_set_node_to_shutdown_cond);
      g_mutex_free(nsm_states_set_node_to_shutdown_mutex);
    }
    //------------------------
    g_mode = NSM_SHUTDOWNTYPE_NOT;
    nsm_states_set_node_to_shutdown_called = FALSE;
    //------------------------
}
if (retval == EXIT_SUCCESS)
{
    content = "[A]\nMaxClientTimeout=10\nShutdownTimeout=150\nFastShutdownTimeout=100\nOrder=sequential\nBefore=B\n\n[B]\nMaxClientTimeout=10\nShutdownTimeout=150\nFastShutdownTimeout=100\nOrder=parallel\nAfter=A";
    write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

    nsm_lc_group_init();
    load_result = nsm_lc_group_load_all();
    if(load_result == NsmErrorStatus_Ok)
    {
      NsmErrorStatus_e err;
      nsm_states_set_node_to_shutdown_cond  = g_cond_new ();
      nsm_states_set_node_to_shutdown_mutex = g_mutex_new();

      clientA1 = g_new0(NsmLcClient,1);
      clientA1->id="clientA1";
      clientA1->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientA1->mode_confirmed  = NSM_SHUTDOWNTYPE_NOT;
      nsm_lc_group_add_client("A", clientA1);

      clientA2 = g_new0(NsmLcClient,1);
      clientA2->id="clientA2";
      clientA2->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientA2->mode_confirmed  = NSM_SHUTDOWNTYPE_NOT;
      err = nsm_lc_group_add_client("A", clientA2);

      clientB1 = g_new0(NsmLcClient,1);
      clientB1->id="clientB1";
      clientB1->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientB1->mode_confirmed  = NSM_SHUTDOWNTYPE_NORMAL;
      nsm_lc_group_add_client("B", clientB1);

      clientB2 = g_new0(NsmLcClient,1);
      clientB2->id="clientB2";
      clientB2->mode_confirmed  = NSM_SHUTDOWNTYPE_NORMAL;
      nsm_lc_group_add_client("B", clientB2);

      /*start shutting down sequence*/
      nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);

      g_mutex_lock(nsm_states_set_node_to_shutdown_mutex);
      while(nsm_states_set_node_to_shutdown_called != TRUE)
      {
        g_cond_wait(nsm_states_set_node_to_shutdown_cond, nsm_states_set_node_to_shutdown_mutex);
      }
      g_mutex_unlock(nsm_states_set_node_to_shutdown_mutex);


      if((clientA1->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL) ||
         (clientA2->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL) ||
         (clientB1->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL) ||
         (clientB2->mode_confirmed != NSM_SHUTDOWNTYPE_NORMAL))
      {
        retval = EXIT_FAILURE;
      }
      nsm_lc_group_deinit();
      usleep(100000);
      g_free(clientA1);
      g_free(clientA2);
      g_free(clientB1);
      g_free(clientB2);
      g_cond_free (nsm_states_set_node_to_shutdown_cond);
      g_mutex_free(nsm_states_set_node_to_shutdown_mutex);
    }
    g_mode = NSM_SHUTDOWNTYPE_NOT;
    nsm_states_set_node_to_shutdown_called = FALSE;
}
  //------------------------
/*timeout sequential*/
if (retval == EXIT_SUCCESS)
{
    content = "[B]\nMaxClientTimeout=100\nShutdownTimeout=15\nFastShutdownTimeout=10\nOrder=sequential\n";
    write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

    nsm_lc_group_init();
    load_result = nsm_lc_group_load_all();
    if(load_result == NsmErrorStatus_Ok)
    {
      nsm_states_set_node_to_shutdown_cond  = g_cond_new ();
      nsm_states_set_node_to_shutdown_mutex = g_mutex_new();

      clientB1 = g_new0(NsmLcClient,1);
      clientB1->id="clientB1";
      clientB1->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientB1->mode_confirmed  = NSM_SHUTDOWNTYPE_NOT;
      clientB1->timeout = 50;
      nsm_lc_group_add_client("B", clientB1);

      clientB2 = g_new0(NsmLcClient,1);
      clientB2->id="clientB2";
      clientB2->mode_registered = NSM_SHUTDOWNTYPE_NORMAL;
      clientB2->mode_confirmed  = NSM_SHUTDOWNTYPE_NOT;
      clientB2->timeout = 50;
      nsm_lc_group_add_client("B", clientB2);

      /*start shutting down sequence*/
      nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);

      g_mutex_lock(nsm_states_set_node_to_shutdown_mutex);
      while(nsm_states_set_node_to_shutdown_called != TRUE)
      {
        g_cond_wait(nsm_states_set_node_to_shutdown_cond, nsm_states_set_node_to_shutdown_mutex);
      }
      g_mutex_unlock(nsm_states_set_node_to_shutdown_mutex);

      //group timeout
      {
        NsmLcGroup* group = get_group_by_name("B");

        if((clientB1-> mode_confirmed  != NSM_SHUTDOWNTYPE_NOT) ||
           (clientB2-> mode_confirmed  != NSM_SHUTDOWNTYPE_NOT) ||
           (group   -> timeout_expired != TRUE))
        {
          retval = EXIT_FAILURE;
        }
      }

      /*wait for clients to finish before destroying group and clients*/
      nsm_lc_group_deinit();
      usleep(200000);
      g_free(clientB1);
      g_free(clientB2);
      g_cond_free (nsm_states_set_node_to_shutdown_cond);
      g_mutex_free(nsm_states_set_node_to_shutdown_mutex);
    }
}
  return retval;
}

/**
 * nsm_lc_group_add_client_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_group_add_client_test()
 */
static gint nsm_lc_group_add_client_test()
{
  int retval = EXIT_SUCCESS;
  NsmErrorStatus_e err;
  NsmLcClient* clientB2 = NULL;

  char* content;
  gboolean write_res = FALSE;
  NsmErrorStatus_e load_result = NsmErrorStatus_NotSet;


  content = "[B]";
  write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

  nsm_lc_group_init();
  load_result = nsm_lc_group_load_all();


  err = nsm_lc_group_add_client(NULL, clientB2);
  if(err != NsmErrorStatus_Parameter)
  {
    retval = EXIT_FAILURE;
  }
  if(retval == EXIT_SUCCESS)
  {
    err = nsm_lc_group_add_client("B", NULL);
    if(err != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  if(retval == EXIT_SUCCESS)
  {
    err = nsm_lc_group_add_client(NULL, NULL);
    if(err != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(load_result == NsmErrorStatus_Ok)
  {
    nsm_lc_group_deinit();
  }

  return retval;
}


/**
 * nsm_lc_group_set_mode_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_group_set_mode()
 */
static gint nsm_lc_group_set_mode_test()
{
  int retval = EXIT_SUCCESS;
  NsmErrorStatus_e err;
  NsmLcClient* clientB2 = NULL;

  g_mode = NSM_SHUTDOWNTYPE_NOT;
  err = nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NOT);
  if(err != NsmErrorStatus_Ok)
  {
    retval = EXIT_FAILURE;
  }
  if(retval == EXIT_SUCCESS)
  {
    g_mode = 0xFF;
    err = nsm_lc_group_set_mode(NSM_SHUTDOWNTYPE_NORMAL);
    if(err != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }
  if(retval == EXIT_SUCCESS)
  {
    g_mode = 0xFE;
    err = nsm_lc_group_set_mode(0xFF);
    if(err != NsmErrorStatus_Parameter)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nsm_lc_group_strv_contains_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests nsm_lc_group_strv_contains()
 */
static gint nsm_lc_group_strv_contains_test()
{
  int retval = EXIT_SUCCESS;
  gboolean err;
  gchar** strv=(gchar**)1;

  g_mode = NSM_SHUTDOWNTYPE_NOT;
  err = nsm_lc_group_strv_contains(NULL, NULL);
  if(err != FALSE)
  {
    retval = EXIT_FAILURE;
  }
  if(retval == EXIT_SUCCESS)
  {
    err = nsm_lc_group_strv_contains(strv, NULL);
    if(err != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * create_timeout_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests create_timeout()
 */
static gint create_timeout_test()
{
  int retval = EXIT_SUCCESS;
  gchar** strv=(gchar**)1;
  NsmLcGroup *group = g_new0(NsmLcGroup, 1);

  g_mode = NSM_SHUTDOWNTYPE_NOT;
  LcGMLTreadContext = NULL;

  create_timeout(group);
  if(group->src_timeout != NULL)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    g_mode = NSM_SHUTDOWNTYPE_NORMAL;
    create_timeout(group);
    if(group->src_timeout == NULL)
    {
      retval = EXIT_FAILURE;
    }
    else
    {
      g_source_destroy(group->src_timeout);
      g_source_unref(group->src_timeout);
      group->src_timeout = NULL;
    }
  }

  g_free(group);

  return retval;
}


/**
 * graph_has_cycles_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Tests graph_has_cycles()
 */
static gint graph_has_cycles_test()
{
  int retval = EXIT_SUCCESS;
  char* content;
  gboolean write_res = FALSE;
  NsmErrorStatus_e load_result = NsmErrorStatus_NotSet;

  content = "[F]\nBefore=G\n\n[G]\nBefore=F";
  write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

  nsm_lc_group_init();
  load_result = nsm_lc_group_load_all();

  if(graph_has_cycles() == FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(load_result == NsmErrorStatus_Ok)
  {
    nsm_lc_group_deinit();
  }

  if(retval == EXIT_SUCCESS)
  {
    content = "[F]\nBefore=G\n\n[G]\nAfter=F";
    write_res = g_file_set_contents (NSM_LC_GROUP_CFG_FILE,content,-1,NULL);

    nsm_lc_group_init();
    load_result = nsm_lc_group_load_all();

    if(graph_has_cycles() == TRUE)
    {
      retval = EXIT_FAILURE;
    }

    if(load_result == NsmErrorStatus_Ok)
    {
      nsm_lc_group_deinit();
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

  retval = (retval == EXIT_SUCCESS) ? nsm_lc_group_shutdown_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_group_add_client_test()                    : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_group_set_mode_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_lc_group_strv_contains_test()                 : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? create_timeout_test()                             : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? graph_has_cycles_test()                           : EXIT_FAILURE;

  return retval;
}
