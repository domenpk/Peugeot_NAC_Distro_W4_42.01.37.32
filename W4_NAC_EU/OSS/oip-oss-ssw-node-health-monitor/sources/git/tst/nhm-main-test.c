/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION:nhm-unit-test
 * @title: NodeHealthMonitor (NHM) main unit test
 * @short_description: Unit test for an auto. check of the NHM main functions.
 *
 * The unit test will stimulate the NHM and check for the expected reactions.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Include the stubbed main file of the NHM. Its functions will be tested! */
#include "nhm-main-test.h"

/* System header files                   */
#include <stddef.h>        /* NULL       */
#include <glib.h>          /* Use gtypes */
#include <stdlib.h>        /* EXIT codes */


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* There are no local variables, defines or constants */


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static gint nhm_test_main                (void);
static gint nhm_test_register_app_status (void);
static gint nhm_test_read_statistics     (void);
static gint nhm_test_watchdog            (void);
static gint nhm_test_handle_lc_request   (void);
static gint nhm_test_app_restart_request (void);
static gint nhm_test_on_sigterm          (void);

static guint nhm_main_userland_failed_cb_test      (void);
static guint nhm_main_check_failed_app_restart_test(void);
static guint nhm_main_bus_acquired_cb_test         (void);
static guint nhm_main_name_acquired_cb_test        (void);
static guint nhm_main_name_lost_cb_test            (void);
static guint nhm_main_read_app_statistics_cb_test  (void);
static guint nhm_main_start_wdog_test              (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_test_handle_lc_request:
 *
 * Test reaction of NHM on LC request.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint nhm_test_app_restart_request(void)
{
  gint   retval               = 0;
  gchar* my_no_restart_apps[] = {"App1", "App2", NULL};
  NhmConfigCommon cfg;

  nhm_main_config = &cfg;
  cfg.no_restart_apps = my_no_restart_apps;

  /* Check 1: Request from App3 (not on black list) */
  nhm_nsm_request_restart_stub_called                          = FALSE;
  nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus = NsmErrorStatus_NotSet;
  nhm_main_request_node_restart_cb(NULL, NULL, "App1", NULL);

  retval = (   (nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus == NhmErrorStatus_RestartNotPossible)
            && (nhm_nsm_request_restart_stub_called                          == FALSE)) ? 0 : -1;

  /* Check 2: Request from App1 (on black list) */
  if(retval == 0)
  {
    nhm_nsm_request_restart_stub_called = FALSE;
    nhm_main_request_node_restart_cb(NULL, NULL, "App3", NULL);
    retval = (nhm_nsm_request_restart_stub_called == TRUE) ? 0 : -1;
  }

  return retval;
}

/**
 * nhm_test_handle_lc_request:
 *
 * Test reaction of NHM on LC request.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint nhm_test_handle_lc_request(void)
{
  gint retval = 0;

  /* State "run up". Write ok */
  if(retval == 0)
  {
    nhm_data_write_shutdown_flag_stub_return = TRUE;
    nhm_data_lock_persistence_stub_return = TRUE;

    if(nhm_main_lc_request_cb(NSM_SHUTDOWNTYPE_RUNUP, 0) == NsmErrorStatus_Ok)
    {
      retval = 0;
    }
    else
    {
      retval = -1;
    }
  }

  /* State "normal shut down". Write nok */
  if(retval == 0)
  {
    nhm_data_write_shutdown_flag_stub_return = FALSE;
    nhm_data_lock_persistence_stub_return = FALSE;

    if(nhm_main_lc_request_cb(NSM_SHUTDOWNTYPE_NORMAL, 0) == NsmErrorStatus_Error)
    {
      retval = 0;
    }
    else
    {
      retval = -1;
    }
  }

  return retval;
}

/**
 * nhm_test_watchdog:
 *
 * Tests the WDOG triggering of the NHM
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint nhm_test_watchdog(void)
{
  gint retval = 0;

  sd_notify_stub_called = FALSE;
  nhm_main_timer_wdog_cb(NULL);
  retval = (sd_notify_stub_called == TRUE) ? 0 : -1;

  return retval;
}

/**
 * nhm_test_read_statistics:
 *
 * Tests the read statistics dbus interface of the NHM.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint nhm_test_read_statistics(void)
{
  guint               app_idx                = 0;
  NhmLcInfo           *lc_info[3]            = {0};
  NhmFailedApp        *lc_apps[5]            = {0};
  NhmCurrentFailedApp *current_failed_app[3] = {0};
  gint                 retval                = 0;
  NhmConfigCommon      cfg;

  /* Setup config for test */
  nhm_main_config = &cfg;

  /*
   * Create initial nodeinfo for the test:
   *
   * LC1: NHM_NODESTATE_SHUTDOWN. (App1, 3), (App2, 4), (App3, 5)
   * LC2: NHM_NODESTATE_STARTED.  (App1, 4), (App2, 5)
   * LC3: NHM_NODESTATE_SHUTDOWN. NULL
   */

  /* Create five apps that will be assigned to the LCs */
  lc_apps[0]            = g_new(NhmFailedApp, 1);
  lc_apps[0]->name      = g_strdup("App1");
  lc_apps[0]->failcount = 3;

  lc_apps[1]            = g_new(NhmFailedApp, 1);
  lc_apps[1]->name      = g_strdup("App2");
  lc_apps[1]->failcount = 4;

  lc_apps[2]            = g_new(NhmFailedApp, 1);
  lc_apps[2]->name      = g_strdup("App3");
  lc_apps[2]->failcount = 5;

  lc_apps[3]            = g_new(NhmFailedApp, 1);
  lc_apps[3]->name      = g_strdup("App1");
  lc_apps[3]->failcount = 4;

  lc_apps[4]            = g_new(NhmFailedApp, 1);
  lc_apps[4]->name      = g_strdup("App2");
  lc_apps[4]->failcount = 5;

  /* Create three LCs */
  lc_info[0]              = g_new(NhmLcInfo, 1);
  lc_info[0]->start_state = NHM_NODESTATE_SHUTDOWN;
  lc_info[0]->failed_apps = NULL;

  lc_info[1]              = g_new(NhmLcInfo, 1);
  lc_info[1]->start_state = NHM_NODESTATE_STARTED;
  lc_info[1]->failed_apps = NULL;

  lc_info[2]              = g_new(NhmLcInfo, 1);
  lc_info[2]->start_state = NHM_NODESTATE_SHUTDOWN;
  lc_info[2]->failed_apps = NULL;

  /* Add lc_apps[0], lc_apps[1] and lc_apps[2] to list of LC1 */
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[0]);
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[1]);
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[2]);

  /* Add lc_apps[4] and lc_apps[5] to list of LC2*/
  lc_info[1]->failed_apps = g_slist_append(lc_info[1]->failed_apps, lc_apps[3]);
  lc_info[1]->failed_apps = g_slist_append(lc_info[1]->failed_apps, lc_apps[4]);

  /* Create array and add LCs */
  nodeinfo = g_ptr_array_new_with_free_func(&nhm_data_free_lc_stub);
  g_ptr_array_add(nodeinfo, lc_info[0]);
  g_ptr_array_add(nodeinfo, lc_info[1]);
  g_ptr_array_add(nodeinfo, lc_info[2]);

  /*
   * Create initial list of current failed apps: App1, App2, app3
   */
  current_failed_app[0]       = g_new(NhmCurrentFailedApp, 1);
  current_failed_app[0]->name = g_strdup("App1");

  current_failed_app[1]       = g_new(NhmCurrentFailedApp, 1);
  current_failed_app[1]->name = g_strdup("App2");

  current_failed_app[2]       = g_new(NhmCurrentFailedApp, 1);
  current_failed_app[2]->name = g_strdup("App3");

  current_failed_apps = NULL;
  for(app_idx = 0; app_idx < sizeof(current_failed_app)/sizeof(NhmCurrentFailedApp); app_idx++)
  {
    current_failed_apps = g_slist_append(current_failed_apps, current_failed_app[app_idx]);
  }

  /* Check 1: Request info for "App1" for up to 5 LCs => 3 LCs are delivered */
  cfg.max_lc_count = 5;

  nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
  nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
  nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

  nhm_main_read_statistics_cb(NULL, NULL, "App1", NULL);

  retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 3)
            && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 7)
            && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 3)) ? 0 : -1;

  /* Check 2: Request info for "App1" for up to 1 LCs => 1 LC is delivered */
  if(retval == 0)
  {
    cfg.max_lc_count = 0;

    nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

    nhm_main_read_statistics_cb(NULL, NULL, "App1", NULL);

    retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 3)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 3)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 1)) ? 0 : -1;
  }

  /* Check 3: Request node info for up to 5 LCs => 3 LCs are delivered */
  if(retval == 0)
  {
    cfg.max_lc_count = 5;

    nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

    nhm_main_read_statistics_cb(NULL, NULL, "", NULL);

    retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 3)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 1)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 3)) ? 0 : -1;
  }

  /* Check 4: Request node info for up to 2 LCs => 2 LCs are delivered */
  if(retval == 0)
  {
    cfg.max_lc_count = 1;

    nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

    nhm_main_read_statistics_cb(NULL, NULL, "", NULL);

    retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 3)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 1)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 2)) ? 0 : -1;
  }

  /* Check 5: Request app info for App4 for up to 2 LCs => 2 LCs are delivered */
  if(retval == 0)
  {
    cfg.max_lc_count = 1;

    nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

    nhm_main_read_statistics_cb(NULL, NULL, "App4", NULL);

    retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 0)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 0)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 2)) ? 0 : -1;
  }

  /* Check 6: No current failed apps. Request node info for 2 LCs */
  if(retval == 0)
  {
    cfg.max_lc_count = 1;

    if(current_failed_apps != NULL)
    {
      g_slist_free_full(current_failed_apps, &nhm_main_free_current_failed_app);
      current_failed_apps = NULL;
    }

    nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalFailures    = 0;
    nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  = 0;

    nhm_main_read_statistics_cb(NULL, NULL, "", NULL);

    retval = (   (nhm_dbus_info_complete_read_statistics_stub_CurrentFailCount == 0)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalFailures    == 1)
              && (nhm_dbus_info_complete_read_statistics_stub_TotalLifecycles  == 2)) ? 0 : -1;
  }

  /* Clean up objects after test */
  if(current_failed_apps != NULL)
  {
    g_slist_free_full(current_failed_apps, &nhm_main_free_current_failed_app);
  }

  g_ptr_array_unref(nodeinfo);

  return retval;
}


/**
 * nhm_main_read_app_statistics_cb_test:
 *
 * Tests the read app statistics dbus interface of the NHM.
 *
 * Returns number of failed test cases.
 */
static guint
nhm_main_read_app_statistics_cb_test(void)
{
  NhmLcInfo       *lc_info[3]  = {0};
  NhmFailedApp    *lc_apps[5]  = {0};
  gint             retval      = 0;
  gsize            items       = 0;
  guint32         *fail_counts = 0;
  /*
   * Create initial nodeinfo for the test:
   *
   * LC1: NHM_NODESTATE_SHUTDOWN. (App1, 3), (App2, 4), (App3, 5)
   * LC2: NHM_NODESTATE_STARTED.  (App1, 4), (App2, 5)
   * LC3: NHM_NODESTATE_SHUTDOWN. NULL
   */

  /* Create five apps that will be assigned to the LCs */
  lc_apps[0]            = g_new(NhmFailedApp, 1);
  lc_apps[0]->name      = g_strdup("App1");
  lc_apps[0]->failcount = 3;

  lc_apps[1]            = g_new(NhmFailedApp, 1);
  lc_apps[1]->name      = g_strdup("App2");
  lc_apps[1]->failcount = 4;

  lc_apps[2]            = g_new(NhmFailedApp, 1);
  lc_apps[2]->name      = g_strdup("App3");
  lc_apps[2]->failcount = 5;

  lc_apps[3]            = g_new(NhmFailedApp, 1);
  lc_apps[3]->name      = g_strdup("App1");
  lc_apps[3]->failcount = 4;

  lc_apps[4]            = g_new(NhmFailedApp, 1);
  lc_apps[4]->name      = g_strdup("App2");
  lc_apps[4]->failcount = 5;

  /* Create three LCs */
  lc_info[0]              = g_new(NhmLcInfo, 1);
  lc_info[0]->start_state = NHM_NODESTATE_SHUTDOWN;
  lc_info[0]->failed_apps = NULL;

  lc_info[1]              = g_new(NhmLcInfo, 1);
  lc_info[1]->start_state = NHM_NODESTATE_STARTED;
  lc_info[1]->failed_apps = NULL;

  lc_info[2]              = g_new(NhmLcInfo, 1);
  lc_info[2]->start_state = NHM_NODESTATE_SHUTDOWN;
  lc_info[2]->failed_apps = NULL;

  /* Add lc_apps[0], lc_apps[1] and lc_apps[2] to list of LC1 */
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[0]);
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[1]);
  lc_info[0]->failed_apps = g_slist_append(lc_info[0]->failed_apps, lc_apps[2]);

  /* Add lc_apps[4] and lc_apps[5] to list of LC2*/
  lc_info[1]->failed_apps = g_slist_append(lc_info[1]->failed_apps, lc_apps[3]);
  lc_info[1]->failed_apps = g_slist_append(lc_info[1]->failed_apps, lc_apps[4]);

  /* Create array and add LCs */
  nodeinfo = g_ptr_array_new_with_free_func(&nhm_data_free_lc_stub);
  g_ptr_array_add(nodeinfo, lc_info[0]);
  g_ptr_array_add(nodeinfo, lc_info[1]);
  g_ptr_array_add(nodeinfo, lc_info[2]);

  /* Check */
  nhm_dbus_info_complete_read_app_statistics_stub_fail_counts = 0;

  nhm_main_read_app_statistics_cb(NULL, NULL, "App1", -1, NULL);

  fail_counts = g_variant_get_fixed_array(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts,
                                          &items,
                                          sizeof(guint32));
  retval = (   (items          == 3)
            && (fail_counts[0] == 3)
            && (fail_counts[1] == 4)
            && (fail_counts[2] == 0)) ? 0 : -1;
  g_variant_unref(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts);

  /* Check */
  nhm_dbus_info_complete_read_app_statistics_stub_fail_counts = 0;

  nhm_main_read_app_statistics_cb(NULL, NULL, "App1", 0, NULL);

  fail_counts = g_variant_get_fixed_array(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts,
                                          &items,
                                          sizeof(guint32));
  retval = (   (items          == 1)
            && (fail_counts[0] == 3)) ? 0 : -1;
  g_variant_unref(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts);

  /* Check */
  nhm_dbus_info_complete_read_app_statistics_stub_fail_counts = 0;

  nhm_main_read_app_statistics_cb(NULL, NULL, "App2", 1, NULL);

  fail_counts = g_variant_get_fixed_array(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts,
                                          &items,
                                          sizeof(guint32));
  retval = (   (items          == 2)
            && (fail_counts[0] == 4)
            && (fail_counts[1] == 5)) ? 0 : -1;
  g_variant_unref(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts);

  /* Check */
  nhm_dbus_info_complete_read_app_statistics_stub_fail_counts = 0;

  nhm_main_read_app_statistics_cb(NULL, NULL, "App3", 5, NULL);

  fail_counts = g_variant_get_fixed_array(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts,
                                          &items,
                                          sizeof(guint32));
  retval = (   (items          == 3)
            && (fail_counts[0] == 5)
            && (fail_counts[1] == 0)
            && (fail_counts[2] == 0)) ? 0 : -1;
  g_variant_unref(nhm_dbus_info_complete_read_app_statistics_stub_fail_counts);

  g_ptr_array_unref(nodeinfo);

  return retval;
}


/**
 * nhm_test_register_app_status:
 *
 * Tests the register app status dbus interface of the NHM.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint
nhm_test_register_app_status(void)
{
  gint             retval           = 0;
  NhmLcInfo       *initial_lc_info = g_new(NhmLcInfo, 1);
  NhmConfigCommon  cfg;

  nhm_main_config              = &cfg;
  initial_lc_info->start_state = NHM_NODESTATE_SHUTDOWN;
  initial_lc_info->failed_apps = NULL;

  nodeinfo = g_ptr_array_new_with_free_func(&nhm_data_free_lc_stub);
  g_ptr_array_add(nodeinfo, initial_lc_info);
  current_failed_apps = NULL;

  /* Check 1: App1 fails. NSM nok => App1 in current_failed_apps */
  nhm_data_write_node_stub_return = TRUE;
  nhm_main_register_app_status_cb(NULL, NULL, "App1", NhmAppStatus_Failed, NULL);
  retval = (nhm_main_find_current_failed_app("App1") != NULL) ? 0 : -1;

  /* Check 2: App2 fails. NSM ok  => App2 in current_failed_apps */
  if(retval == 0)
  {
    nhm_data_write_node_stub_return = FALSE;
    nhm_main_register_app_status_cb(NULL, NULL, "App2", NhmAppStatus_Failed, NULL);
    retval = (nhm_main_find_current_failed_app("App2") != NULL) ? 0 : -1;
  }

  /* Check 3: App1 becomes valid. NSM ok => App1 not in current_failed_apps */
  if(retval == 0)
  {
    nhm_main_register_app_status_cb(NULL, NULL, "App1", NhmAppStatus_Ok, NULL);
    retval = (nhm_main_find_current_failed_app("App1") == NULL) ? 0 : -1;
  }

  /* Check 4: App2 becomes valid. NSM ok => App2 not in current_failed_apps */
  if(retval == 0)
  {
    nhm_main_register_app_status_cb(NULL, NULL, "App2", NhmAppStatus_Ok, NULL);
    retval = (nhm_main_find_current_failed_app("App2") == NULL) ? 0 : -1;
  }

  /* Check 5: App1 becomes valid. NSM ok => App1 not in current_failed_apps */
  if(retval == 0)
  {
    nhm_main_register_app_status_cb(NULL, NULL, "App1", NhmAppStatus_Ok, NULL);
    retval = (nhm_main_find_current_failed_app("App1") == NULL) ? 0 : -1;
  }

  /* Check 6: App1 fails. NSM ok => App1 in current_failed_apps */
  if(retval == 0)
  {
    nhm_main_register_app_status_cb(NULL, NULL, "App1", NhmAppStatus_Failed, NULL);
    retval = (nhm_main_find_current_failed_app("App1") != NULL) ? 0 : -1;
  }

  /* Check 7: App1 fails. NSM ok => App1 in current_failed_apps */
  if(retval == 0)
  {
    nhm_main_register_app_status_cb(NULL, NULL, "App1", NhmAppStatus_Failed, NULL);
    retval = (nhm_main_find_current_failed_app("App1") != NULL) ? 0 : -1;
  }

  /* Clean up objects created during the test */
  if(current_failed_apps != NULL)
  {
    g_slist_free_full(current_failed_apps, &nhm_main_free_current_failed_app);
  }

  g_ptr_array_unref(nodeinfo);

  return retval;
}


/**
 * nhm_test_main:
 *
 * Will check the main function and its embedded calls to nhm_main_load_config
 * and nhm_main_nsm_connect.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint
nhm_test_main(void)
{
  gint retval = -1;

  /* Check 1: Cover error cases. */
  nhm_data_init_stub_return   = FALSE;
  nhm_config_load_stub_return = NULL;
  nhm_nsm_connect_stub_return = FALSE;
  nhm_data_deinit_stub_return = FALSE;

  /* Call main */
  retval = (nhm_main() == EXIT_FAILURE) ? 0 : -1;

  /* Step 2: Cover good cases. */
  if(retval == 0)
  {
    nhm_data_init_stub_return   = TRUE;
    nhm_config_load_stub_return = NULL;
    nhm_nsm_connect_stub_return = TRUE;
    nhm_data_deinit_stub_return = TRUE;

    /* Call main */
    retval = (nhm_main() == EXIT_FAILURE) ? 0 : -1;
  }

  return retval;
}

/**
 * nhm_test_on_sigterm:
 *
 * Will check the 'nhm_test_on_sigterm' function.
 *
 * Returns 0, if test succeeds. Otherwise, it will return -1.
 */
static gint
nhm_test_on_sigterm(void)
{
  g_main_loop_quit_stub_called = FALSE;

  nhm_main_on_sigterm(NULL);

  return (   (g_main_loop_quit_stub_called == TRUE)
          && (mainreturn                   == EXIT_SUCCESS )) ? 0 : -1;
}


/**
 * nhm_main_bus_acquired_cb_test:
 *
 * Test nhm_main_bus_acquired_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_bus_acquired_cb_test(void)
{
  guint            retval  = 0;
  GDBusConnection *busconn = NULL;
  NhmConfigCommon  cfg;

  /* Interface export ok => Mainloop should not be quit */
  busconn = g_object_new(G_TYPE_DBUS_CONNECTION, NULL);
  g_main_loop_quit_stub_called                    = FALSE;
  g_dbus_interface_skeleton_export_stub_set_error = FALSE;
  nhm_main_config                                 = &cfg;
  nhm_data_read_node_stub_return                  = TRUE;

  nhm_main_bus_acquired_cb(busconn, NULL, NULL);
  retval += (g_main_loop_quit_stub_called == FALSE) ? 0U : 1U;

  nhm_main_free_nhm_objects();
  g_object_unref(busconn);

  /* IF export fails => Mainloop should quit */
  busconn = g_object_new(G_TYPE_DBUS_CONNECTION, NULL);
  g_main_loop_quit_stub_called                    = FALSE;
  g_dbus_interface_skeleton_export_stub_set_error = TRUE;
  nhm_main_config                                 = &cfg;
  nhm_data_read_node_stub_return                  = FALSE;

  nhm_main_bus_acquired_cb(busconn, NULL, NULL);
  retval += (g_main_loop_quit_stub_called == TRUE) ? 0U : 1U;

  nhm_main_free_nhm_objects();
  g_object_unref(busconn);

  return retval;
}


/**
 * nhm_main_name_acquired_cb_test:
 *
 * Test nhm_main_name_acquired_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_name_acquired_cb_test(void)
{
  nhm_data_write_shutdown_flag_stub_return = FALSE;
  nhm_data_write_node_stub_return          = FALSE;
  nhm_main_name_acquired_cb(NULL, NULL, NULL);

  nhm_data_write_shutdown_flag_stub_return = TRUE;
  nhm_data_write_node_stub_return          = TRUE;
  nhm_main_name_acquired_cb(NULL, NULL, NULL);

  return 0U;
}


/**
 * nhm_main_name_lost_cb_test:
 *
 * Test nhm_main_name_lost_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_name_lost_cb_test(void)
{
  guint retval = 0;

  /* Connection not established => Quit Mainloop */
  g_main_loop_quit_stub_called = FALSE;
  nhm_main_name_lost_cb(NULL, NULL, NULL);
  retval += (g_main_loop_quit_stub_called == TRUE) ? 0U : 1U;

  /* Name lost => Quit Mainloop */
  g_main_loop_quit_stub_called = FALSE;
  nhm_main_name_lost_cb((GDBusConnection*) 0x00000001, NULL, NULL);
  retval += (g_main_loop_quit_stub_called == TRUE) ? 0U : 1U;

  return retval;
}


/**
 * nhm_main_userland_failed_cb_test:
 *
 * Tests nhm_main_userland_failed_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_userland_failed_cb_test(void)
{
  guint retval = 0;

  nhm_nsm_request_restart_stub_called = FALSE;
  nhm_main_userland_failed_cb();
  retval += (nhm_nsm_request_restart_stub_called == TRUE) ? 0U : 1U;

  return retval;
}


/**
 * nhm_main_app_request_restart_cb_test:
 *
 * Tests nhm_main_app_request_restart_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_app_request_restart_cb_test()
{
  guint retval = 0;

  nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus = (gint) NhmErrorStatus_Error;
  nhm_main_app_request_restart_cb(NsmErrorStatus_Ok, NULL);
  retval += (nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus == NhmErrorStatus_Ok) ? 0U : 1U;

  nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus = (gint) NhmErrorStatus_Ok;
  nhm_main_app_request_restart_cb(NsmErrorStatus_Internal, NULL);
  retval += (nhm_dbus_info_complete_request_node_restart_stub_ErrorStatus == NhmErrorStatus_Error) ? 0U : 1U;

  return retval;
}


/**
 * nhm_main_check_failed_app_restart_test:
 *
 * Test nhm_main_check_failed_app_restart().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_check_failed_app_restart_test(void)
{
  guint               retval = 0;
  NhmConfigCommon     cfg;
  NhmCurrentFailedApp failed_app;

  nhm_main_config = &cfg;

  /* No failed app observation => No restart request */
  cfg.max_failed_apps                 = 0;
  current_failed_apps                 = NULL;
  nhm_nsm_request_restart_stub_called = FALSE;

  nhm_main_check_failed_app_restart();
  retval += (nhm_nsm_request_restart_stub_called == FALSE) ? 0U : 1U;

  /* Failed apps below threshold => No restart request */
  cfg.max_failed_apps                 = 1;
  current_failed_apps                 = NULL;
  nhm_nsm_request_restart_stub_called = FALSE;

  nhm_main_check_failed_app_restart();
  retval += (nhm_nsm_request_restart_stub_called == FALSE) ? 0U : 1U;

  /* Failed apps >= threshold => Restart request */
  cfg.max_failed_apps = 1;
  current_failed_apps = NULL;
  current_failed_apps = g_slist_append(current_failed_apps, &failed_app);
  nhm_nsm_request_restart_stub_called = FALSE;

  nhm_main_check_failed_app_restart();
  retval += (nhm_nsm_request_restart_stub_called == TRUE) ? 0U : 1U;

  g_slist_free(current_failed_apps);

  return retval;
}


/**
 * nhm_main_start_wdog_test:
 *
 * Test nhm_main_start_wdog().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_main_start_wdog_test(void)
{
  guint retval = 0;

  /* env. var. not set => No wdog */
  g_getenv_stub_return      = NULL;
  g_timeout_add_stub_called = FALSE;

  nhm_main_start_wdog();
  retval += (g_timeout_add_stub_called == FALSE) ? 0U : 1U;

  /* env. var. not numeric => No wdog */
  g_getenv_stub_return      = "a";
  g_timeout_add_stub_called = FALSE;

  nhm_main_start_wdog();
  retval += (g_timeout_add_stub_called == FALSE) ? 0U : 1U;

  /* env. var. empty => No wdog */
  g_getenv_stub_return      = "";
  g_timeout_add_stub_called = FALSE;

  nhm_main_start_wdog();
  retval += (g_timeout_add_stub_called == FALSE) ? 0U : 1U;

  /* env. var. 1.000.000 us  => Trigger with 500 ms */
  g_getenv_stub_return      = "1000000"; /* = 1000 ms */
  g_timeout_add_stub_called = FALSE;

  nhm_main_start_wdog();
  retval += (   (g_timeout_add_stub_called   == TRUE)
             && (g_timeout_add_stub_interval ==  500)) ? 0U : 1U;

  /* env. var. above G_MAXUINT (and G_MAXUINT64) => Trigger with G_MAXUINT */
  g_getenv_stub_return      = "18446744073709551616"; /* = 2^64*/
  g_timeout_add_stub_called = FALSE;

  nhm_main_start_wdog();
  retval += (   (g_timeout_add_stub_called   == TRUE)
             && (g_timeout_add_stub_interval == G_MAXUINT)) ? 0U : 1U;

  return retval;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/


/**
 * main:
 *
 * Main function of the unit test.
 *
 * Return value: 0 if all tests succeeded. Otherwise -1.
 */
int
main(void)
{
  int retval = 0;

  /* Test 1: Test the main function of the NHM */
  retval = (retval == 0) ? nhm_test_main()        : -1;

  /* Test 5: Test NHM register_app_status dbus interface */
  retval = (retval == 0) ? nhm_test_register_app_status() : -1;

  /* Test 6: Test NHM read_statistics dbus interfaces */
  retval = (retval == 0) ? nhm_test_read_statistics()             : -1;
  retval = (retval == 0) ? nhm_main_read_app_statistics_cb_test() : -1;

  /* Test 7: Test NHM request node restart dbus interface */
  retval = (retval == 0) ? nhm_test_app_restart_request() : -1;

  /* Test 9: Test NHM WDOG handling */
  retval = (retval == 0) ? nhm_test_watchdog() : -1;

  /* Test 10: Test NHM LC request handling */
  retval = (retval == 0) ? nhm_test_handle_lc_request() : -1;

  /* Test 12: Test SIGTERM */
  retval = (retval == 0) ? nhm_test_on_sigterm() : -1;

  /* Test NHM bus connection callbacks */
  retval = (retval == 0) ? nhm_main_bus_acquired_cb_test()  : -1;
  retval = (retval == 0) ? nhm_main_name_acquired_cb_test() : -1;
  retval = (retval == 0) ? nhm_main_name_lost_cb_test()     : -1;

  /* Test callbacks from subcomponents */
  retval = (retval == 0) ? nhm_main_userland_failed_cb_test()      : -1;
  retval = (retval == 0) ? nhm_main_app_request_restart_cb_test()  : -1;
  retval = (retval == 0) ? nhm_main_check_failed_app_restart_test() : -1;

  /* Test watchdog installation */
  retval = (retval == 0) ? nhm_main_start_wdog_test()               : -1;

  return retval;
}
