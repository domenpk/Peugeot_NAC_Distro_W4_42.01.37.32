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
 * SECTION:nhm-test
 * @title: NodeHealthMonitor test traces
 * @short_description: Create test reports from unit tests
 *
 * This section provides functions to create test reports from unit tests.
 */

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files             */
#include "nhm-test.h"   /* Own header */

/* System header files                */
#include <glib.h>     /* gtypes       */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

#define NHM_TEST_START \
"============================== Test started ==============================\n"\
"\n"\
"Test name: %s\n"\
"\n"
#define NHM_TEST_CASE_START \
"--------------------------------------------------------------------------\n"\
"T%i: %s\n"\
"\n"
#define NHM_TEST_STEP_START \
"T%i.%i: %s\n"
#define NHM_TEST_STEP_END \
"T%i.%i: %s\n"\
"\n"
#define NHM_TEST_CASE_END \
"T%i: %i of %i test steps failed\n"\
"\n"\
"--------------------------------------------------------------------------\n"\
"\n"
#define NHM_TEST_END \
"Summary\n"\
"=======\n"\
"Failed test cases:        %i\n"\
"Successfull test cases:   %i\n"\
"Total test cases:         %i\n"\
"Result:                   => %s <=\n"\
"==========================================\n"\
"\n"\
"============================== Test finished =============================\n"\
"\n"


/*******************************************************************************
*
* Local variables
*
*******************************************************************************/

static guint    nhm_test_case         = 0;
static guint    nhm_test_step         = 0;
static guint    nhm_test_failed_steps = 0;
static guint    nhm_test_failed_cases = 0;
static gboolean nhm_test_verbose      = FALSE;


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/

/**
 * nhm_test_start:
 * @desc: Name of the test.
 *
 * The function initializes the test frame work. It resets the internal
 * variables for counting test cases and steps and the error counters.
 * In addition, it reads the environment variable 'VERBOSE'.
 * If the variable is set, it configures the test framework for printing
 * test reports at stdout.
 */
void
nhm_test_start(const gchar *desc)
{
  nhm_test_case         = 0;
  nhm_test_step         = 0;
  nhm_test_failed_cases = 0;
  nhm_test_failed_steps = 0;
  nhm_test_verbose      = (g_getenv("VERBOSE") != NULL);

  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_START, desc);
  }
}


/**
 * nhm_test_case_start:
 * @desc: Description of the test case.
 *
 * The function has to be called at the beginning of every test case.
 * It increases the internal test case counter and resets the test step
 * and failed test step counter. If nhm_test_start() determined that we
 * are in verbose mode, it prints the test case description.
 */
void
nhm_test_case_start(const gchar *desc)
{
  nhm_test_case++;

  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_CASE_START, nhm_test_case, desc);
  }

  nhm_test_step         = 0;
  nhm_test_failed_steps = 0;
}


/**
 * nhm_test_step_start:
 * @desc: Description of the test step.
 *
 * The function has to be called at the beginning of every test step.
 * It increases the test step counter. If nhm_test_start() determined
 * that we are in verbose mode, it prints the test step description.
 */
void
nhm_test_step_start(const gchar *desc)
{
  nhm_test_step++;

  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_STEP_START, nhm_test_case, nhm_test_step, desc);
  }
}


/**
 * nhm_test_step_end:
 * @success: %TRUE:  Test step was successful.
 *           %FALSE: Test step failed.
 *
 * The function has to be called at the end of every test step. If @success
 * is not %TRUE, it increases the failed test step counter. If nhm_test_start()
 * detected that we are in verbose mode, it prints the result of the test step.
 *
 * Return value: Value passed in @success for possible chaining.
 */
gboolean
nhm_test_step_end(const gboolean success)
{
  if(success != TRUE)
  {
    nhm_test_failed_steps++;
  }

  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_STEP_END,
            nhm_test_case,
            nhm_test_step,
            (success == TRUE) ? "succeeded" : "failed");
  }

  return success;
}


/**
 * nhm_test_case_end:
 *
 * The function has to be called at the end of every test case. If the failed
 * test step counter is not '0', the failed test case counter is increased.
 * If nhm_test_start() detected that we are in verbose mode, it prints the
 * result of the test case.
 *
 * Return value: Number of failed test steps in the test case.
 */
guint
nhm_test_case_end(void)
{
  if(nhm_test_failed_steps != 0)
  {
    nhm_test_failed_cases++;
  }

  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_CASE_END,
            nhm_test_case,
            nhm_test_failed_steps,
            nhm_test_step);
  }

  return nhm_test_failed_steps;
}


/**
 * nhm_test_end:
 *
 * The function has to be called at the end of the test. If nhm_test_start()
 * detected that we are in verbose mode, it prints the result of the test.
 *
 * Return value: Amount of failed test cases.
 */
guint
nhm_test_end(void)
{
  if(nhm_test_verbose == TRUE)
  {
    g_print(NHM_TEST_END,
            nhm_test_failed_cases,
            nhm_test_case - nhm_test_failed_cases,
            nhm_test_case,
            (nhm_test_failed_cases == 0) ? "successful" : "failed");
  }

  return nhm_test_failed_cases;
}



