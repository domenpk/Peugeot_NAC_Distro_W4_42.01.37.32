/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION:nhm-config-test
 * @title: NodeHealthMonitor (NHM) unit test for configuration management
 * @short_description: Unit test for an auto. check of config handling.
 *
 * The unit test will check the NHM configuration handling.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component headers                                   */
#include "nhm-config-test.h"   /* Stubbed code to test */
#include "helper/nhm-test.h"   /* Helper for tracing   */
#include "../src/nhm-config.h" /* NHM config           */

/* System header files                                 */
#include <stddef.h>            /* NULL                 */
#include <stdlib.h>            /* EXIT_SUCCESS         */
#include <glib.h>              /* use gtypes           */


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static void nhm_config_load_test             (void);
static void nhm_config_free_test             (void);
static void nhm_config_load_string_array_test(void);
static void nhm_config_load_uint_test        (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_config_load_test:
 *
 * Test nhm_config_load().
 */
static void
nhm_config_load_test(void)
{
  NhmConfigCommon  *cfg    = NULL;
  gchar            *strv[] = {"1", "2", NULL};

  nhm_test_case_start("Test nhm_config_load");

  nhm_test_step_start("Can't open config");
  g_key_file_load_from_file_ctrl.retval = NULL;
  g_key_file_load_from_file_ctrl.error = NULL;
  g_set_error(&g_key_file_load_from_file_ctrl.error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_NOT_FOUND, NULL);

  cfg = nhm_config_load();
  nhm_test_step_end(cfg != NULL);
  nhm_config_free(cfg);

  nhm_test_step_start("Loaded config");
  g_key_file_load_from_file_ctrl.retval = NULL;
  g_key_file_load_from_file_ctrl.error  = NULL;

  g_key_file_get_string_list_ctrl.error  = NULL;
  g_key_file_get_string_list_ctrl.retval = strv;

  g_key_file_get_integer_ctrl.error  = NULL;
  g_key_file_get_integer_ctrl.retval = 0;

  cfg = nhm_config_load();
  nhm_test_step_end(cfg != NULL);
  g_free(cfg);

  (void) nhm_test_case_end();
}


/**
 * nhm_config_free_test:
 *
 * Test nhm_config_free().
 */
static void
nhm_config_free_test(void)
{
  NhmConfigCommon *cfg = NULL;

  nhm_test_case_start("Test nhm_config_free");

  cfg = g_new(NhmConfigCommon, 1);
  cfg->no_restart_apps = NULL;
  cfg->userland.dbus   = NULL;
  cfg->userland.proc   = NULL;
  cfg->userland.prog   = NULL;
  cfg->userland.file   = NULL;

  nhm_test_step_start("Free empty config");
  nhm_config_free(cfg);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_config_load_string_array_test:
 *
 * Test nhm_config_load_string_array().
 */
static void
nhm_config_load_string_array_test(void)
{
  gchar  *strv[] = {"1", "2", NULL};
  gchar **retval = NULL;

  nhm_test_case_start("Test nhm_config_load_string_array");

  nhm_test_step_start("String list read");
  g_key_file_get_string_list_ctrl.error  = NULL;
  g_key_file_get_string_list_ctrl.retval = strv;
  nhm_test_step_end(nhm_config_load_string_array(NULL, NULL, NULL, NULL) == strv);

  nhm_test_step_start("Reading failed");
  g_key_file_get_string_list_ctrl.error  = NULL;
  g_set_error(&g_key_file_get_string_list_ctrl.error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_INVALID_VALUE, NULL);
  g_key_file_get_string_list_ctrl.retval = NULL;

  retval = nhm_config_load_string_array(NULL, NULL, NULL, strv);
  nhm_test_step_end(g_strcmp0(retval[0], strv [0]) == 0);
  g_strfreev(retval);

  (void) nhm_test_case_end();
}


/**
 * nhm_config_load_uint_test:
 *
 * Test nhm_config_load_uint().
 */
static void
nhm_config_load_uint_test(void)
{
  nhm_test_case_start("Test nhm_config_load_uint");

  nhm_test_step_start("Valid value read");
  g_key_file_get_integer_ctrl.error  = NULL;
  g_key_file_get_integer_ctrl.retval = 0;
  nhm_test_step_end(nhm_config_load_uint(NULL, NULL, NULL, 1) == 0);

  nhm_test_step_start("Read error");
  g_key_file_get_integer_ctrl.error  = NULL;
  g_set_error(&g_key_file_get_integer_ctrl.error, G_KEY_FILE_ERROR, G_KEY_FILE_ERROR_INVALID_VALUE, NULL);
  g_key_file_get_integer_ctrl.retval = 0;
  nhm_test_step_end(nhm_config_load_uint(NULL, NULL, NULL, 1) == 1);

  nhm_test_step_start("Value out of range error");
  g_key_file_get_integer_ctrl.error  = NULL;
  g_key_file_get_integer_ctrl.retval = -1;
  nhm_test_step_end(nhm_config_load_uint(NULL, NULL, NULL, 2) == 2);

  (void) nhm_test_case_end();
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
  g_type_init();

  nhm_test_start("nhm-config unit test");

  nhm_config_load_test();
  nhm_config_free_test();

  nhm_config_load_string_array_test();
  nhm_config_load_uint_test();

  return (nhm_test_end() == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
