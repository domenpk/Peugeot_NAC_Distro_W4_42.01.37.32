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
 * SECTION:nhm-data-test
 * @title: NodeHealthMonitor (NHM) unit test for persisting data
 * @short_description: Unit test for an auto. check of the NHM data management.
 *
 * The unit test will stimulate the NHM data handling and check for the expected
 * reactions.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Include the stubbed main file of the NHM. Its functions will be tested! */
#include "nhm-data-test.h"

/* System header files               */
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static gint nhm_data_init_test               (void);
static gint nhm_data_deinit_test             (void);
static gint nhm_data_read_shutdown_flag_test (void);
static gint nhm_data_write_shutdown_flag_test(void);
static gint nhm_data_read_node_test          (void);
static gint nhm_data_write_node_test         (void);
static gint nhm_data_write_lc_test           (void);
static gint nhm_data_lock_persistence_test   (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_data_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_init() function.
 */
static gint
nhm_data_init_test(void)
{
  gint retval = EXIT_SUCCESS;

  /* Service name for PCL not retrieved */
  sd_pid_get_unit_stub_return = -1;
  if(nhm_data_init() != FALSE)
  {
    retval = EXIT_FAILURE;
  }

  /* Service name ok. PCL init nok. */
  if(retval == EXIT_SUCCESS)
  {
    pclInitLibrary_stub_return  = -1;
    sd_pid_get_unit_stub_return = 0;
    sd_pid_get_unit_stub_unit   = strdup("node-health-monitor.service");

    if(nhm_data_init() != FALSE)
    {
      retval = EXIT_FAILURE;
    }
  }

  /* Service name ok. PCL init ok. */
  if(retval == EXIT_SUCCESS)
  {
    pclInitLibrary_stub_return  = 0;
    sd_pid_get_unit_stub_return = 0;
    sd_pid_get_unit_stub_unit   = strdup("node-health-monitor.service");

    if(nhm_data_init() != TRUE)
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nhm_data_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_deinit() function.
 */
static gint
nhm_data_deinit_test(void)
{
  gint retval = EXIT_SUCCESS;

  /* PCL deinit ok. */
  if(retval == EXIT_SUCCESS)
  {
    pclDeinitLibrary_stub_return = 0;

    if(nhm_data_deinit() == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  /* PCL deinit nok. */
  if(retval == EXIT_SUCCESS)
  {
    pclDeinitLibrary_stub_return = -1;

    if(nhm_data_deinit() == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nhm_data_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_read_shutdown_flag() function.
 */
static gint
nhm_data_read_shutdown_flag_test(void)
{
  gint                 retval              = EXIT_SUCCESS;
  NhmNodeState         lc_state            = NHM_NODESTATE_NOTSET;
  pclKeyReadDataReturn KeyReadDataReturn[] = {-1, &lc_state};


  /* PCL read key nok. */
  if(retval == EXIT_SUCCESS)
  {
    pclKeyReadDataStubControl.counter = 0;
    KeyReadDataReturn[0].retval       = -1;
    lc_state                          = NHM_NODESTATE_NOTSET;
    KeyReadDataReturn[0].data         = &lc_state;
    pclKeyReadDataStubControl.returns = KeyReadDataReturn;

    if(nhm_data_read_shutdown_flag() == NHM_NODESTATE_NOTSET)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  /* PCL read key ok. Key nok */
  if(retval == EXIT_SUCCESS)
  {
    pclKeyReadDataStubControl.counter = 0;
    KeyReadDataReturn[0].retval       = sizeof(lc_state);
    lc_state                          = NHM_NODESTATE_LAST;
    KeyReadDataReturn[0].data         = &lc_state;
    pclKeyReadDataStubControl.returns = KeyReadDataReturn;

    if(nhm_data_read_shutdown_flag() == NHM_NODESTATE_NOTSET)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  /* PCL read key ok. Key ok */
  if(retval == EXIT_SUCCESS)
  {
    pclKeyReadDataStubControl.counter = 0;
    KeyReadDataReturn[0].retval       = sizeof(lc_state);
    lc_state                          = NHM_NODESTATE_SHUTDOWN;
    KeyReadDataReturn[0].data         = &lc_state;
    pclKeyReadDataStubControl.returns = KeyReadDataReturn;

    if(nhm_data_read_shutdown_flag() == NHM_NODESTATE_SHUTDOWN)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nhm_data_init_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_write_shutdown_flag() function.
 */
static gint
nhm_data_write_shutdown_flag_test(void)
{
  gint         retval = EXIT_SUCCESS;
  NhmNodeState state  = NHM_NODESTATE_NOTSET;

  /* PCL write key ok */
  if(retval == EXIT_SUCCESS)
  {
    pclKeyWriteData_stub_WriteVal = 0x00;
    pclKeyWriteData_stub_return   = sizeof(gint);

    if(nhm_data_write_shutdown_flag(state) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  /* PCL write key nok */
  if(retval == EXIT_SUCCESS)
  {
    pclKeyWriteData_stub_WriteVal = 0x00;
    pclKeyWriteData_stub_return   = -1;

    if(nhm_data_write_shutdown_flag(state) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nhm_data_read_node_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_read_node() function.
 */
static gint
nhm_data_read_node_test(void)
{
  GPtrArray *nodedata                 = NULL;         /* Passed array      */
  gint       retval                   = EXIT_SUCCESS; /* Return value      */
  int        pclFileOpenReturns[]     = {-1};         /* FileOpen returns  */
  int        pclFileCloseReturns[]    = {-1};         /* FileClose returns */
  NhmLcInfo  current_lc;

  /* Values read in nhm_data_read_node */
  guint      nhm_version              = 0x01000000;
  guint      lc_list_size             = 0;
  gchar      eof                      = 0;

  /* Values read in for nhm_data_read_lc */
  NhmNodeState start_state            = NHM_NODESTATE_NOTSET;
  guint        app_cnt                = 1;

  /* Values read in nhm_data_read_app */
  guint  app_name_len                 = 0;
  guint  app_fail_cnt                 = 0;

  gchar  app_name_ok[]  = {'h', 'e', 'l', 'l', 'o', '\0'};
  gchar  app_name_nok[] = {'h', 'e', 'l', 'l', 'o'};

  /* Array with return values for pclReadFile calls. Return value and data. */
  pclFileReadDataReturn read_returns[] = { {0, &nhm_version},
                                           {0, &lc_list_size},
                                           {0, &start_state},
                                           {0, &app_cnt},
                                           {0, &app_name_len},
                                           {0, app_name_ok},
                                           {0, &app_fail_cnt},
                                           {0, &eof}};

  pclFileOpenStubControl.returns     = pclFileOpenReturns;
  pclFileReadDataStubControl.returns = read_returns;
  pclFileCloseStubControl.returns    = pclFileCloseReturns;

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter = 0;
    pclFileOpenReturns[0] = -1; /* PCL file open nok */

    if(nhm_data_read_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;  /* PCL file open ok     */
    read_returns[0].retval = -1; /* Read NHM version nok */

    if(nhm_data_read_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;           /* PCL file open ok      */
    read_returns[0].retval = 4;           /* Read NHM version ok   */
    nhm_version            = 0xFFFFFFFF;  /* Read NHM version nok  */

    if(nhm_data_read_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;           /* PCL file open     ok */
    read_returns[0].retval = 4;           /* Read NHM version  ok */
    nhm_version            = 0x01000000;  /* Read NHM version  ok */
    read_returns[1].retval = -1;          /* Read LC count    nok */

    if(nhm_data_read_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;           /* PCL file open     ok */
    read_returns[0].retval = 4;           /* Read NHM version  ok */
    nhm_version            = 0x01000000;  /* Read NHM version  ok */
    read_returns[1].retval = 4;           /* Read LC count     ok */
    lc_list_size           = 1;           /* LC count 1           */
    read_returns[2].retval = -1;          /* Read LC state    nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;           /* PCL file open     ok */
    read_returns[0].retval = 4;           /* Read NHM version  ok */
    nhm_version            = 0x01000000;  /* Read NHM version  ok */
    read_returns[1].retval = 4;           /* Read LC count     ok */
    lc_list_size           = 1;           /* LC count 1           */
    read_returns[2].retval = 4;           /* Read LC state     ok */
    start_state            = 0xFF;        /* LC state         nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version  ok */
    nhm_version            = 0x01000000;            /* Read NHM version  ok */
    read_returns[1].retval = 4;                     /* Read LC count     ok */
    lc_list_size           = 1;                     /* LC count 1           */
    read_returns[2].retval = 4;                     /* Read LC state     ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state          ok */
    read_returns[3].retval = -1;                    /* Read app. cnt.   nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval = -1;                    /* Read app. name len nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  6;                    /* App name len 6         */
    read_returns[5].retval =  -1;                   /* Read app name      nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  6;                    /* App name len 6         */
    read_returns[5].retval =  6;                    /* Read app name       ok */
    read_returns[5].data   =  app_name_nok;         /* App name \0        nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  0;                    /* App name len 0     nok */
    read_returns[5].retval =  0;                    /* Read app name       ok */
    read_returns[5].data   =  app_name_ok;          /* App name \0         ok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  6;                    /* App name len 6      ok */
    read_returns[5].retval =  6;                    /* Read app name       ok */
    read_returns[5].data   =  app_name_ok;          /* App name \0         ok */
    read_returns[6].retval =  -1;                   /* App fail cnt       nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();
    g_ptr_array_add(nodedata, &current_lc);

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  6;                    /* App name len 6         */
    read_returns[5].retval =  6;                    /* App name            ok */
    read_returns[5].data   =  app_name_ok;          /* App name \0         ok */
    read_returns[6].retval =  4;                    /* App fail cnt        ok */
    app_fail_cnt           =  1;                    /* App fail cnt 1         */
    read_returns[7].retval =  -1;                   /* Read EOF           nok */

    if(nhm_data_read_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  if(retval == EXIT_SUCCESS)
  {
    nodedata = g_ptr_array_new();

    pclFileOpenStubControl.counter     = 0;
    pclFileReadDataStubControl.counter = 0;

    pclFileOpenReturns[0]  = 0;                     /* PCL file open     ok */
    read_returns[0].retval = 4;                     /* Read NHM version    ok */
    nhm_version            = 0x01000000;            /* Read NHM version    ok */
    read_returns[1].retval = 4;                     /* Read LC count       ok */
    lc_list_size           = 1;                     /* LC count 1             */
    read_returns[2].retval = 4;                     /* Read LC state       ok */
    start_state            = NHM_NODESTATE_STARTED; /* LC state            ok */
    read_returns[3].retval =  4;                    /* Read app. cnt.      ok */
    app_cnt                =  1;                    /* App cnt. 1             */
    read_returns[4].retval =  4;                    /* Read app. name len  ok */
    app_name_len           =  6;                    /* App name len 6         */
    read_returns[5].retval =  6;                    /* App name            ok */
    read_returns[5].data   =  app_name_ok;          /* App name \0         ok */
    read_returns[6].retval =  4;                    /* App fail cnt        ok */
    app_fail_cnt           =  1;                    /* App fail cnt 1         */
    read_returns[7].retval =  0;                    /* Read EOF            ok */
    pclFileCloseReturns[0] =  0;

    if(nhm_data_read_node(nodedata, 0) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    g_ptr_array_unref(nodedata);
  }

  return retval;
}


/**
 * nhm_data_write_node_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_write_node() function.
 */
static gint
nhm_data_write_node_test(void)
{
  gint       retval                 = EXIT_SUCCESS; /* Return value       */
  int        pclFileOpenReturns[]   = {-1};         /* FileOpen returns   */
  int        pclFileRemoveReturns[] = {-1};         /* FileRemove returns */
  int        write_returns[]        = {-1, -1, -1, -1,
                                      -1, -1, -1}; /* FileOpen returns    */
  int        pclFileCloseReturns[]  = {-1};         /* FileClose returns  */

  GPtrArray    *nodedata            = NULL;         /* Array to write     */
  NhmLcInfo    *lc_info             = NULL;
  NhmFailedApp *app_info            = NULL;

  /* Install return values for function calls */
  pclFileOpenStubControl.returns      = pclFileOpenReturns;
  pclFileWriteDataStubControl.returns = write_returns;
  pclFileCloseStubControl.returns     = pclFileCloseReturns;

  /* Set up data */
  nodedata = g_ptr_array_new();

  pclFileRemoveStubControl.counter = 0;
  pclFileRemoveStubControl.returns = pclFileRemoveReturns;

  lc_info  = g_new(NhmLcInfo, 1);
  lc_info->start_state = NHM_NODESTATE_NOTSET;
  lc_info->failed_apps = NULL;

  app_info = g_new(NhmFailedApp, 1);
  app_info->name       = g_strdup("hello");
  app_info->failcount  = 5;

  lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

  g_ptr_array_add(nodedata, lc_info);

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileCloseReturns[0] = 0;
    pclFileOpenReturns[0] = -1;  /* PCL init nok */

    if(nhm_data_write_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0;  /* PCL init ok           */
    write_returns[0]      = -1;  /* Write NHM version nok */

    if(nhm_data_write_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok          */
    write_returns[0]      =  4; /* Write NHM version ok */
    write_returns[1]      = -1; /* Write LC count nok   */

    if(nhm_data_write_node(nodedata, 0) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok           */
    write_returns[0]      =  4; /* Write NHM version ok  */
    write_returns[1]      =  4; /* Write LC count ok     */
    write_returns[2]      = -1; /* Write start state nok */

    if(nhm_data_write_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok           */
    write_returns[0]      =  4; /* Write NHM version ok  */
    write_returns[1]      =  4; /* Write LC count ok     */
    write_returns[2]      =  4; /* Write start state ok  */
    write_returns[3]      = -1; /* App count nok         */

    if(nhm_data_write_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok           */
    write_returns[0]      =  4; /* Write NHM version ok  */
    write_returns[1]      =  4; /* Write LC count ok     */
    write_returns[2]      =  4; /* Write start state ok  */
    write_returns[3]      =  4; /* App count ok          */
    write_returns[4]      = -1; /* App name length nok   */

    if(nhm_data_write_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok           */
    write_returns[0]      =  4; /* Write NHM version ok  */
    write_returns[1]      =  4; /* Write LC count ok     */
    write_returns[2]      =  4; /* Write start state ok  */
    write_returns[3]      =  4; /* App count ok          */
    write_returns[4]      =  4; /* App name length ok    */
    write_returns[5]      = -1; /* App name nok          */

    if(nhm_data_write_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0] =  0; /* PCL init ok           */
    write_returns[0]      =  4; /* Write NHM version ok  */
    write_returns[1]      =  4; /* Write LC count ok     */
    write_returns[2]      =  4; /* Write start state ok  */
    write_returns[3]      =  4; /* App count ok          */
    write_returns[4]      =  4; /* App name length ok    */
    write_returns[5]      =  6; /* App name ok           */
    write_returns[6]      = -1; /* App fail count nok    */

    if(nhm_data_write_node(nodedata, 1) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0]  =  0; /* PCL init ok           */
    write_returns[0]       =  4; /* Write NHM version ok  */
    write_returns[1]       =  4; /* Write LC count ok     */
    write_returns[2]       =  4; /* Write start state ok  */
    write_returns[3]       =  4; /* App count ok          */
    write_returns[4]       =  4; /* App name length ok    */
    write_returns[5]       =  6; /* App name ok           */
    write_returns[6]       =  4; /* App fail count ok     */
    pclFileCloseReturns[0] = -1; /* pclDeInit nok         */

    if(nhm_data_write_node(nodedata, 1) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  if(retval == EXIT_SUCCESS)
  {
    pclFileOpenStubControl.counter      = 0;
    pclFileWriteDataStubControl.counter = 0;
    pclFileCloseStubControl.counter     = 0;
    pclFileRemoveStubControl.counter    = 0;

    pclFileOpenReturns[0]  = 0; /* PCL init ok           */
    write_returns[0]       = 4; /* Write NHM version ok  */
    write_returns[1]       = 4; /* Write LC count ok     */
    write_returns[2]       = 4; /* Write start state ok  */
    write_returns[3]       = 4; /* App count ok          */
    write_returns[4]       = 4; /* App name length ok    */
    write_returns[5]       = 6; /* App name nok          */
    write_returns[6]       = 4; /* App fail count ok     */
    pclFileCloseReturns[0] = 0; /* pclDeInit ok          */

    if(nhm_data_write_node(nodedata, 1) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  return retval;
}


/**
 * nhm_data_write_lc_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_write_lc() function.
 */
static gint
nhm_data_write_lc_test(void)
{
  gint          retval          = EXIT_SUCCESS; /* Return value      */
  int           write_returns[] = {-1, -1, -1, -1,
                                -1, -1, -1}; /* FileOpen returns  */
  NhmLcInfo    *lc_info         = NULL;
  NhmFailedApp *app_info        = NULL;

  /* Install return values for function calls */
  pclFileWriteDataStubControl.returns = write_returns;

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0] = -1; /* Start state nok */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
    lc_info->failed_apps = NULL; /* No apps        */
    write_returns[1]     = -1;   /* List size nok  */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
                                 /* 1 app          */
    app_info             = g_new(NhmFailedApp, 1);
    app_info->name       = g_strdup("app");
    app_info->failcount  = 1;
    lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

    write_returns[1]     = -1;   /* List size nok  */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
                                 /* 1 app          */
    app_info             = g_new(NhmFailedApp, 1);
    app_info->name       = g_strdup("app");
    app_info->failcount  = 1;
    lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

    write_returns[1]     =  4;   /* List size ok         */
    write_returns[2]     = -1;   /* App name length nok  */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
                                 /* 1 app          */
    app_info             = g_new(NhmFailedApp, 1);
    app_info->name       = g_strdup("app");
    app_info->failcount  = 1;
    lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

    write_returns[1]     =  4;   /* List size ok         */
    write_returns[2]     =  4;   /* App name length ok   */
    write_returns[3]     = -1;   /* App name nok         */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
                                 /* 1 app          */
    app_info             = g_new(NhmFailedApp, 1);
    app_info->name       = g_strdup("app");
    app_info->failcount  = 1;
    lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

    write_returns[1]     =  4;   /* List size ok         */
    write_returns[2]     =  4;   /* App name length ok   */
    write_returns[3]     =  4;   /* App name ok          */
    write_returns[4]     = -1;   /* App fail cnt nok     */

    if(nhm_data_write_lc(0, lc_info) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  if(retval == EXIT_SUCCESS)
  {
    lc_info = g_new(NhmLcInfo, 1);
    lc_info->start_state = NHM_NODESTATE_NOTSET;
    lc_info->failed_apps = NULL;

    pclFileWriteDataStubControl.counter = 0;
    write_returns[0]     =  4;   /* Start state ok */
                                 /* 1 app          */
    app_info             = g_new(NhmFailedApp, 1);
    app_info->name       = g_strdup("app");
    app_info->failcount  = 1;
    lc_info->failed_apps = g_slist_append(lc_info->failed_apps, app_info);

    write_returns[1]     =  4;   /* List size ok         */
    write_returns[2]     =  4;   /* App name length ok   */
    write_returns[3]     =  4;   /* App name ok          */
    write_returns[4]     =  4;   /* App fail ok          */

    if(nhm_data_write_lc(0, lc_info) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }

    nhm_data_free_lc(lc_info);
    lc_info = NULL;
  }

  return retval;
}

/**
 * nhm_data_lock_persistence_test:
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 *
 * Test nhm_data_lock_persistence() function.
 */
static gint
nhm_data_lock_persistence_test(void)
{
  gint retval = EXIT_SUCCESS; /* Return value      */

  pclLifecycleSet_stub_return = -1;
  if(nhm_data_lock_persistence(TRUE) == FALSE)
  {
    retval = EXIT_SUCCESS;
  }
  else
  {
    retval = EXIT_FAILURE;
  }

  if(retval == EXIT_SUCCESS)
  {
    if(nhm_data_lock_persistence(FALSE) == FALSE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }

  pclLifecycleSet_stub_return = 0;
  if(retval == EXIT_SUCCESS)
  {
    if(nhm_data_lock_persistence(TRUE) == TRUE)
    {
      retval = EXIT_SUCCESS;
    }
    else
    {
      retval = EXIT_FAILURE;
    }
  }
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
 * @Return: EXIT_SUCCESS, if test succeeded. Otherwise EXIT_FAILURE.
 */
int
main(void)
{
  int retval = EXIT_SUCCESS;

  /* Test interfaces */
  retval = (retval == EXIT_SUCCESS) ? nhm_data_init_test()                : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_deinit_test()              : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_read_shutdown_flag_test()  : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_write_shutdown_flag_test() : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_read_node_test()           : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_write_node_test()          : EXIT_FAILURE;
  retval = (retval == EXIT_SUCCESS) ? nhm_data_lock_persistence_test()    : EXIT_FAILURE;


  /* Test internal functions */
  retval = (retval == EXIT_SUCCESS) ? nhm_data_write_lc_test()            : EXIT_FAILURE;

  return retval;
}
