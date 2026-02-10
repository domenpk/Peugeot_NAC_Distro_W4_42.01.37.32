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
 * SECTION:nhm-userland-test
 * @title: NodeHealthMonitor (NHM) unit test for userland observation
 * @short_description: Unit test for an auto. check of userland observation.
 *
 * The unit test will check the NHM userland interface.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component headers                                   */
#include "nhm-userland-test.h" /* Stubbed code to test */
#include "helper/nhm-test.h"   /* Helper for tracing   */
#include "../src/nhm-config.h" /* NHM config           */

/* System header files                                 */
#include <stddef.h>            /* NULL                 */
#include <stdlib.h>            /* EXIT_SUCCESS         */
#include <glib.h>              /* use gtypes           */


static gboolean nhm_userland_test_failed_cb_called = FALSE;

/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Test functions */
static void nhm_userland_start_test             (void);
static void nhm_userland_stop_test              (void);

static void nhm_userland_free_dbus_test         (void);
static void nhm_userland_free_proc_test         (void);
static void nhm_userland_free_prog_test         (void);
static void nhm_userland_free_file_test         (void);

static void nhm_userland_add_prog_test          (void);
static void nhm_userland_add_proc_test          (void);
static void nhm_userland_add_file_test          (void);
static void nhm_userland_add_dbus_test          (void);

static void nhm_userland_check_cb_test          (void);

static void nhm_userland_check_dbus_test        (void);
static void nhm_userland_check_proc_test        (void);
static void nhm_userland_check_prog_test        (void);
static void nhm_userland_check_file_test        (void);

static void nhm_userland_spawn_async_cb_test    (void);
static void nhm_userland_dbus_connection_cb_test(void);
static void nhm_userland_dbus_get_id_cb_test    (void);

/* Helper functions */
static void nhm_userland_test_failed_cb         (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nhm_userland_test_failed_cb:
 *
 * Helper function to catch NHM main callback in case of failed test.
 */
static void
nhm_userland_test_failed_cb(void)
{
  nhm_userland_test_failed_cb_called = TRUE;
}


/**
 * nhm_userland_start_test:
 *
 * Test nhm_userland_start().
 */
static void
nhm_userland_start_test(void)
{
  NhmConfigUserland cfg = {0, NULL, NULL, NULL, NULL};

  nhm_test_case_start("Test nhm_userland_start");

  nhm_test_step_start("Cycle time zero");
  nhm_userland_check_src = 0;
  cfg.interval           = 0;

  g_timeout_add_seconds_called = FALSE;
  nhm_userland_start(&cfg, NULL);
  nhm_test_step_end(g_timeout_add_seconds_called == FALSE);

  nhm_test_step_start("Valid cycle time");
  nhm_userland_check_src = 0;
  cfg.interval           = 5;

  g_timeout_add_seconds_called = FALSE;
  nhm_userland_start(&cfg, NULL);
  nhm_test_step_end(   (g_timeout_add_seconds_called          == TRUE)
                    && (g_timeout_add_seconds_called_interval == 5   ));

  nhm_test_step_start("Check already active");
  nhm_userland_check_src = 5;
  cfg.interval           = 0;

  g_timeout_add_seconds_called = FALSE;
  nhm_userland_start(&cfg, NULL);
  nhm_test_step_end(   (g_timeout_add_seconds_called == FALSE));

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_stop_test:
 *
 * Test nhm_userland_stop().
 */
static void
nhm_userland_stop_test(void)
{
  nhm_test_case_start("Test nhm_userland_stop");

  nhm_test_step_start("Userland check inactive");
  nhm_userland_check_src = 0;

  nhm_userland_stop();
  nhm_test_step_end(TRUE);

  nhm_test_step_start("Userland check ongoing");
  nhm_userland_check_src = 5;
  g_source_remove_stub_return = TRUE;

  nhm_userland_stop();
  nhm_test_step_end(TRUE);

  nhm_test_step_start("Unregister timer source fails");
  nhm_userland_check_src = 5;
  g_source_remove_stub_return = FALSE;

  nhm_userland_stop();
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_free_dbus_test:
 *
 * Test nhm_userland_free_dbus().
 */
static void
nhm_userland_free_dbus_test(void)
{
  NhmUserlandDbus *dbus = NULL;

  nhm_test_case_start("Test nhm_userland_free_dbus");

  nhm_test_step_start("DBus without connection");
  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr  = g_strdup("Address");
  dbus->conn  = NULL;
  nhm_userland_free_dbus(dbus);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("DBus with connection");
  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr  = g_strdup("Address");
  dbus->conn  = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);
  nhm_userland_free_dbus(dbus);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_free_proc_test:
 *
 * Test nhm_userland_free_proc().
 */
static void
nhm_userland_free_proc_test(void)
{
  NhmUserlandProc *proc = NULL;

  nhm_test_case_start("Test nhm_userland_free_proc");

  nhm_test_step_start("Returned process");
  proc = g_new(NhmUserlandProc, 1);
  proc->name  = g_strdup("Name");
  proc->pid   = 0;
  proc->watch = 0;

  nhm_userland_free_proc(proc);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("Active process");
  proc = g_new(NhmUserlandProc, 1);
  proc->name  = g_strdup("Name");
  proc->pid   = 5;
  proc->watch = 5;
  g_source_remove_stub_return = TRUE;

  nhm_userland_free_proc(proc);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("Unregister watch fails");
  proc = g_new(NhmUserlandProc, 1);
  proc->name  = g_strdup("Name");
  proc->pid   = 5;
  proc->watch = 5;
  g_source_remove_stub_return = FALSE;

  nhm_userland_free_proc(proc);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_free_prog_test:
 *
 * Test nhm_userland_free_prog().
 */
static void
nhm_userland_free_prog_test(void)
{
  NhmUserlandProg *prog = NULL;

  nhm_test_case_start("Test nhm_userland_free_prog");

  nhm_test_step_start("Free program");
  prog = g_new(NhmUserlandProg, 1);
  prog->name = g_strdup("Name");

  nhm_userland_free_prog(prog);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_free_file_test:
 *
 * Test nhm_userland_free_file().
 */
static void
nhm_userland_free_file_test(void)
{
  NhmUserlandFile *file = NULL;

  nhm_test_case_start("Test nhm_userland_free_file");

  nhm_test_step_start("Free file");
  file = g_new(NhmUserlandFile, 1);
  file->name = g_strdup("Name");

  nhm_userland_free_file(file);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_add_prog_test:
 *
 * Test nhm_userland_add_prog().
 */
static void
nhm_userland_add_prog_test(void)
{
  nhm_test_case_start("Test nhm_userland_add_prog");

  nhm_test_step_start("Add prog");
  nhm_userland_prog_list = NULL;
  nhm_userland_add_prog("Prog", NULL);
  nhm_test_step_end(g_slist_length(nhm_userland_prog_list) == 1);
  g_slist_free_full(nhm_userland_prog_list, &nhm_userland_free_prog);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_add_proc_test:
 *
 * Test nhm_userland_add_proc().
 */
static void
nhm_userland_add_proc_test(void)
{
  nhm_test_case_start("Test nhm_userland_add_proc");

  nhm_test_step_start("Add proc");
  nhm_userland_proc_list = NULL;
  nhm_userland_add_proc("Proc", NULL);
  nhm_test_step_end(g_slist_length(nhm_userland_proc_list) == 1);
  g_slist_free_full(nhm_userland_proc_list, &nhm_userland_free_proc);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_add_file_test:
 *
 * Test nhm_userland_add_file().
 */
static void
nhm_userland_add_file_test(void)
{
  nhm_test_case_start("Test nhm_userland_add_file");

  nhm_test_step_start("Add file");
  nhm_userland_file_list = NULL;
  nhm_userland_add_file("File", NULL);
  nhm_test_step_end(g_slist_length(nhm_userland_file_list) == 1);
  g_slist_free_full(nhm_userland_file_list, &nhm_userland_free_file);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_add_dbus_test:
 *
 * Test nhm_userland_add_dbus().
 */
static void
nhm_userland_add_dbus_test(void)
{
  nhm_test_case_start("Test nhm_userland_add_dbus");

  nhm_test_step_start("Add dbus");
  nhm_userland_dbus_list = NULL;
  nhm_userland_add_dbus("dbus", NULL);
  nhm_test_step_end(g_slist_length(nhm_userland_dbus_list) == 1);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_check_cb_test:
 *
 * Test nhm_userland_check_cb().
 */
static void
nhm_userland_check_cb_test(void)
{
  nhm_test_case_start("Test nhm_userland_check_cb");

  nhm_test_step_start("Invoke callback");

  nhm_userland_dbus_list = NULL;
  nhm_userland_prog_list = NULL;
  nhm_userland_proc_list = NULL;
  nhm_userland_file_list = NULL;
  nhm_test_step_end(nhm_userland_check_cb(NULL) == TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_check_dbus_test:
 *
 * Test nhm_userland_check_dbus().
 */
static void
nhm_userland_check_dbus_test(void)
{
  NhmUserlandDbus dbus;

  nhm_test_case_start("Test nhm_userland_check_dbus");

  nhm_test_step_start("DBus not connected");
  dbus.state = NHM_USERLAND_DBUS_IDLE;
  dbus.conn  = NULL;
  g_dbus_connection_new_for_address_stub_called = FALSE;

  nhm_userland_check_dbus(&dbus, NULL);

  nhm_test_step_end(g_dbus_connection_new_for_address_stub_called == TRUE);

  nhm_test_step_start("DBus no call active");
  dbus.state = NHM_USERLAND_DBUS_IDLE;
  dbus.conn  = 5;
  g_dbus_connection_call_stub_called = FALSE;

  nhm_userland_check_dbus(&dbus, NULL);

  nhm_test_step_end(g_dbus_connection_call_stub_called == TRUE);

  nhm_test_step_start("DBus request pending");
  dbus.state = NHM_USERLAND_DBUS_REQUESTING;
  g_dbus_connection_call_stub_called = FALSE;

  nhm_userland_check_dbus(&dbus, NULL);

  nhm_test_step_end(g_dbus_connection_call_stub_called == FALSE);

  nhm_test_step_start("DBus connection pending");
  dbus.state = NHM_USERLAND_DBUS_CONNECTING;
  g_dbus_connection_call_stub_called = FALSE;

  nhm_userland_check_dbus(&dbus, NULL);

  nhm_test_step_end(g_dbus_connection_call_stub_called == FALSE);

  nhm_test_step_start("DBus state unknown");
  dbus.state = NHM_USERLAND_DBUS_UNKNOWN;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_check_dbus(&dbus, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_check_proc_test:
 *
 * Test nhm_userland_check_proc().
 */
static void
nhm_userland_check_proc_test(void)
{
  NhmUserlandProc proc = {NULL, 0, 0};

  nhm_test_case_start("Test nhm_userland_check_proc");

  nhm_test_step_start("Process can't start");
  g_spawn_async_stub_ctrl.error  = NULL;
  g_set_error(&g_spawn_async_stub_ctrl.error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);
  g_spawn_async_stub_ctrl.retval = FALSE;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_proc(&proc, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);


  nhm_test_step_start("Process starts");
  g_spawn_async_stub_ctrl.error  = NULL;
  g_spawn_async_stub_ctrl.retval = TRUE;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_proc(&proc, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);


  nhm_test_step_start("Process pending");
  proc.pid = 5;
  nhm_userland_check_proc(&proc, NULL);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_check_prog_test:
 *
 * Test nhm_userland_check_prog().
 */
static void
nhm_userland_check_prog_test(void)
{
  NhmUserlandProg      prog;
  GDirReadNameStubCall dir_read_calls[2];

  nhm_test_case_start("Test nhm_userland_check_prog");

  nhm_test_step_start("Failed to open /proc");
  g_dir_open_stub_ctrl.error  = NULL;
  g_set_error(&g_dir_open_stub_ctrl.error, G_FILE_ERROR, G_FILE_ERROR_ACCES, NULL);
  g_dir_open_stub_ctrl.retval = FALSE;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_prog(&prog, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);

  nhm_test_step_start("Program not found");
  g_dir_open_stub_ctrl.error     = NULL;
  g_dir_open_stub_ctrl.retval    = NULL;
  g_dir_read_name_stub_ctrl.idx  = 0;
  g_dir_read_name_stub_ctrl.call = dir_read_calls;
  dir_read_calls[0].retval       = NULL;

  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_prog(&prog, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);

  nhm_test_step_start("Failed to read exe link");
  g_dir_open_stub_ctrl.error        = NULL;
  g_dir_open_stub_ctrl.retval       = NULL;
  g_dir_read_name_stub_ctrl.idx     = 0;
  g_dir_read_name_stub_ctrl.call    = dir_read_calls;
  dir_read_calls[0].retval          = "1000";
  dir_read_calls[1].retval          = NULL;
  g_file_read_link_stub_ctrl.retval = NULL;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_prog(&prog, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);

  nhm_test_step_start("Program valid");
  g_dir_open_stub_ctrl.error        = NULL;
  g_dir_open_stub_ctrl.retval       = NULL;
  g_dir_read_name_stub_ctrl.idx     = 0;
  g_dir_read_name_stub_ctrl.call    = dir_read_calls;
  dir_read_calls[0].retval          = "1000";
  dir_read_calls[1].retval          = "1001";
  g_file_read_link_stub_ctrl.retval = g_strdup("program");
  prog.name                         = "program";
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  nhm_userland_check_prog(&prog, NULL);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_check_file_test:
 *
 * Test nhm_userland_check_file().
 */
static void
nhm_userland_check_file_test(void)
{
  NhmUserlandFile file;

  nhm_test_case_start("Test nhm_userland_check_file");

  nhm_test_step_start("File ok");
  g_file_test_stub_return            = TRUE;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb             = &nhm_userland_test_failed_cb;
  nhm_userland_check_file(&file, NULL);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);

  nhm_test_step_start("File not found");
  g_file_test_stub_return            = FALSE;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_failed_cb             = &nhm_userland_test_failed_cb;
  nhm_userland_check_file(&file, NULL);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_spawn_async_cb_test:
 *
 * Test nhm_userland_spawn_async_cb().
 */
static void
nhm_userland_spawn_async_cb_test(void)
{
  NhmUserlandProc *proc = NULL;

  nhm_test_case_start("Test nhm_userland_spawn_async_cb");

  nhm_test_step_start("Proc removed from list");
  nhm_userland_proc_list = NULL;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_spawn_async_cb(NULL, 0, NULL);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);

  nhm_test_step_start("Proc crashed");
  proc = g_new(NhmUserlandProc, 1);
  proc->name = g_strdup("Test");
  nhm_userland_proc_list = NULL;
  nhm_userland_proc_list = g_slist_append(nhm_userland_proc_list, proc);
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_spawn_async_cb(NULL, 0x007F, proc);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);
  g_slist_free_full(nhm_userland_proc_list, &nhm_userland_free_proc);

  nhm_test_step_start("Proc failed");
  proc = g_new(NhmUserlandProc, 1);
  proc->name = g_strdup("Test");
  nhm_userland_proc_list = NULL;
  nhm_userland_proc_list = g_slist_append(nhm_userland_proc_list, proc);
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_spawn_async_cb(NULL, 0x0100, proc);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);
  g_slist_free_full(nhm_userland_proc_list, &nhm_userland_free_proc);

  nhm_test_step_start("Proc ok");
  proc = g_new(NhmUserlandProc, 1);
  proc->name = g_strdup("Test");
  nhm_userland_proc_list = NULL;
  nhm_userland_proc_list = g_slist_append(nhm_userland_proc_list, proc);
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_spawn_async_cb(NULL, 0x0000, proc);

  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);
  g_slist_free_full(nhm_userland_proc_list, &nhm_userland_free_proc);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_dbus_connection_cb_test:
 *
 * Test nhm_userland_dbus_connection_cb().
 */
static void
nhm_userland_dbus_connection_cb_test(void)
{
  NhmUserlandDbus *dbus = NULL;

  nhm_test_case_start("Test nhm_userland_dbus_connection_cb");

  nhm_test_step_start("Dbus removed from list");
  nhm_userland_dbus_list = NULL;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_connection_cb(NULL, 0, NULL);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  nhm_test_step_start("Connection not obtained");
  nhm_userland_dbus_list = NULL;
  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr = g_strdup("addr");
  dbus->conn = NULL;
  nhm_userland_dbus_list = g_slist_append(nhm_userland_dbus_list, dbus);

  g_dbus_connection_new_for_address_finish_ctrl.retval = NULL;
  g_dbus_connection_new_for_address_finish_ctrl.error  = NULL;
  g_set_error(&g_dbus_connection_new_for_address_finish_ctrl.error , G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_connection_cb(NULL, 0, dbus);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  nhm_test_step_start("Connection obtained");
  nhm_userland_dbus_list = NULL;
  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr = g_strdup("addr");
  dbus->conn = NULL;
  nhm_userland_dbus_list = g_slist_append(nhm_userland_dbus_list, dbus);

  g_dbus_connection_new_for_address_finish_ctrl.retval = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);
  g_dbus_connection_new_for_address_finish_ctrl.error  = NULL;

  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_connection_cb(NULL, 0, dbus);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  (void) nhm_test_case_end();
}


/**
 * nhm_userland_dbus_get_id_cb_test:
 *
 * Test nhm_userland_dbus_get_id_cb().
 */
static void
nhm_userland_dbus_get_id_cb_test(void)
{
  NhmUserlandDbus *dbus = NULL;
  GDbusConnectionCallFinishCall calls[1];

  nhm_test_case_start("Test nhm_userland_dbus_get_id_cb");

  nhm_test_step_start("Dbus removed from list");
  nhm_userland_dbus_list = NULL;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_get_id_cb(NULL, 0, NULL);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  nhm_test_step_start("GetId failed");
  nhm_userland_dbus_list = NULL;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr = g_strdup("addr");
  dbus->conn = NULL;
  nhm_userland_dbus_list = g_slist_append(nhm_userland_dbus_list, dbus);

  g_dbus_connection_call_finish_stub_ctrl.calls = calls;
  g_dbus_connection_call_finish_stub_ctrl.count = 0;
  calls[0].retval    = NULL;
  calls[0].out_error = NULL;
  g_set_error(&calls[0].out_error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);
  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_get_id_cb(NULL, 0, dbus);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == TRUE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

  nhm_test_step_start("GetId succeeded");
  nhm_userland_dbus_list = NULL;
  nhm_userland_failed_cb = &nhm_userland_test_failed_cb;

  dbus = g_new(NhmUserlandDbus, 1);
  dbus->addr = g_strdup("addr");
  dbus->conn = NULL;
  nhm_userland_dbus_list = g_slist_append(nhm_userland_dbus_list, dbus);

  g_dbus_connection_call_finish_stub_ctrl.calls = calls;
  g_dbus_connection_call_finish_stub_ctrl.count = 0;
  calls[0].retval    = g_variant_new("()");
  calls[0].out_error = NULL;

  nhm_userland_test_failed_cb_called = FALSE;
  nhm_userland_dbus_get_id_cb(NULL, 0, dbus);
  nhm_test_step_end(nhm_userland_test_failed_cb_called == FALSE);
  g_slist_free_full(nhm_userland_dbus_list, &nhm_userland_free_dbus);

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

  nhm_test_start("nhm-userland unit test");

  nhm_userland_start_test     ();
  nhm_userland_stop_test      ();

  nhm_userland_free_dbus_test ();
  nhm_userland_free_proc_test ();
  nhm_userland_free_prog_test ();
  nhm_userland_free_file_test ();

  nhm_userland_add_prog_test  ();
  nhm_userland_add_proc_test  ();
  nhm_userland_add_file_test  ();
  nhm_userland_add_dbus_test  ();

  nhm_userland_check_cb_test  ();

  nhm_userland_check_dbus_test();
  nhm_userland_check_proc_test();
  nhm_userland_check_prog_test();
  nhm_userland_check_file_test();

  nhm_userland_spawn_async_cb_test();
  nhm_userland_dbus_connection_cb_test();
  nhm_userland_dbus_get_id_cb_test();

  return (nhm_test_end() == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
