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
#include "nsm-main_test.h"

/**
 * nsm_main_configure_wdog_timer_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nsm_main_configure_wdog_timer_test() function.
 */
static gint nsm_main_configure_wdog_timer_test(void)
{
  gint retval = EXIT_SUCCESS;

  g_timeout_add_stub_interval = 5;
  g_unsetenv("WATCHDOG_USEC");
  nsm_main_configure_wdog_timer();
  if(g_timeout_add_stub_interval != 5)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    /*set to invalid value, no change*/
    g_setenv("WATCHDOG_USEC", "0", TRUE);
    nsm_main_configure_wdog_timer();
    if(g_timeout_add_stub_interval != 5)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    g_setenv("WATCHDOG_USEC", "1000000", TRUE);
    nsm_main_configure_wdog_timer();
    if(g_timeout_add_stub_interval != 500)
    {
      retval = EXIT_FAILURE;
    }
  }

  g_timeout_add_stub_interval = 0;
  return retval;
}


/**
 * NsmGetInterfaceVersion_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test NsmGetInterfaceVersion() function.
 */
static gint NsmGetInterfaceVersion_test(void)
{
  gint retval = EXIT_SUCCESS;

  if (NSM_INTERFACE_VERSION != NsmGetInterfaceVersion())
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_on_timer_wdog_test()
{
  gint retval = EXIT_SUCCESS;

  sd_notify_stub_state  = NULL;
  nsm_main_on_timer_wdog(NULL);

  if(strcmp(sd_notify_stub_state, "WATCHDOG=1") != 0)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_on_sigterm_test()
{
  gint retval = EXIT_SUCCESS;

  if(nsm_main_on_sigterm(NULL) != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_on_name_lost_test()
{
  gint retval = EXIT_SUCCESS;

  g_main_loop_quit_stub_called = FALSE;
  nsm_main_on_name_lost(NULL, NULL, NULL);
  if(g_main_loop_quit_stub_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_on_name_acquired_test()
{
  gint retval = EXIT_SUCCESS;

  sd_notify_stub_state  = NULL;
  nsm_main_on_name_acquired(NULL, NULL, NULL);
  if(strcmp(sd_notify_stub_state, "READY=1") != 0)
  {
    retval = EXIT_FAILURE;
  }
  return retval;
}

//nsm_main_on_get_interface_version(NodeStateConsumer*,GDBusMethodInvocation*,gpointer) 0%  1   0
static gint nsm_main_on_get_interface_version_test()
{
  gint retval = EXIT_SUCCESS;

  node_state_consumer_complete_get_interface_version_called = FALSE;
  nsm_main_on_get_interface_version(NULL, NULL, NULL);
  if(node_state_consumer_complete_get_interface_version_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_init_test()
{
  gint retval = EXIT_SUCCESS;

  nsm_app_status_connect_signals_called = FALSE;
  nsm_main_init();
  if(nsm_app_status_connect_signals_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_data_deinit_called = FALSE;
  nsm_main_deinit();
  if(nsm_data_deinit_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint nsm_main_on_bus_acquired_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_client_dbus_export_if_return = NsmErrorStatus_Error;
  g_dbus_interface_skeleton_export_stub_set_error = FALSE;
  nsm_lc_client_old_dbus_setup_callbacks_called = FALSE;
  nsm_main_on_bus_acquired(NULL, NULL, NULL);
  if(nsm_lc_client_old_dbus_setup_callbacks_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    g_dbus_interface_skeleton_export_stub_set_error = TRUE;
    nsm_lc_client_old_dbus_setup_callbacks_called = FALSE;
    nsm_main_on_bus_acquired(NULL, NULL, NULL);
    if(nsm_lc_client_old_dbus_setup_callbacks_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_client_dbus_export_if_return = NsmErrorStatus_Ok;
    g_dbus_interface_skeleton_export_stub_set_error = FALSE;
    nsm_lc_client_old_dbus_setup_callbacks_called = FALSE;
    g_main_loop_quit_stub_called = FALSE;
    nsm_main_on_bus_acquired(NULL, NULL, NULL);
    if(g_main_loop_quit_stub_called != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}

static gint nsm_main_bus_deinit_test()
{
  int retval = EXIT_SUCCESS;

  nsm_main_connection_id  = 0;
  nsm_main_consumer_obj   = NULL;
  nsm_main_lc_control_obj = NULL;

  g_bus_unown_name_called  = FALSE;
  g_object_unref_called    = FALSE;
  g_main_loop_unref_called = FALSE;
  nsm_main_bus_deinit();

  nsm_main_connection_id  = 1;
  nsm_main_bus_deinit();

  nsm_main_consumer_obj  = (NodeStateConsumer*)(1);
  nsm_main_bus_deinit();

  nsm_main_lc_control_obj = (NodeStateLifecycleControl*)(1);
  nsm_main_bus_deinit();

  if(g_main_loop_unref_called != TRUE)
  {
    retval = EXIT_FAILURE;
  }

  return retval;
}

static gint main_test()
{
  int retval = EXIT_SUCCESS;

  nsm_lc_init_return = NsmErrorStatus_Error;
  nsm_nsmc_load_machine_called = FALSE;
  main_nsm();
  if(nsm_nsmc_load_machine_called != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_init_return = NsmErrorStatus_Ok;
    nsm_nsmc_load_machine_return = FALSE;
    nsm_nsmc_load_machine_called = FALSE;
    main_nsm();
    if(nsm_nsmc_load_machine_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_init_return = NsmErrorStatus_Ok;
    nsm_nsmc_init_machine_called = FALSE;
    nsm_nsmc_load_machine_return = TRUE;
    main_nsm();
    if(nsm_nsmc_init_machine_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nsm_lc_init_return = NsmErrorStatus_Ok;
    nsm_nsmc_init_machine_called = TRUE;
    nsm_nsmc_init_machine_return = TRUE;
    nsm_nsmc_load_machine_return = TRUE;
    g_timeout_add_stub_called    = FALSE;
    main_nsm();
    if(g_timeout_add_stub_called != TRUE)
    {
      retval = EXIT_FAILURE;
    }
    /*call for additional code coverage*/
    nsm_main_return = EXIT_SUCCESS;
    main_nsm();
  }

  return retval;
}

int main()
{
  int retval = EXIT_SUCCESS;

  retval = (retval == EXIT_SUCCESS) ? nsm_main_configure_wdog_timer_test()              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? NsmGetInterfaceVersion_test()                     : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_timer_wdog_test()                     : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_sigterm_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_name_lost_test()                      : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_name_acquired_test()                  : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_get_interface_version_test()          : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_init_test()                              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_deinit_test()                            : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_on_bus_acquired_test()                   : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nsm_main_bus_deinit_test()                        : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? main_test()                                       : EXIT_FAILURE;

  return retval;
}
