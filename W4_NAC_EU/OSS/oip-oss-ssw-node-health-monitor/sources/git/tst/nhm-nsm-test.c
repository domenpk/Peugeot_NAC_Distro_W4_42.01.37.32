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
 * SECTION:nhm-nsm-test
 * @title: NodeHealthMonitor (NHM) unit test for NSM connection
 * @short_description: Unit test for an auto. check of the NSM connection.
 *
 * The unit test will check the NSM connection interface.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Include the stubbed main file of the NHM. Its functions will be tested! */
#include "nhm-nsm-test.h"

#include "helper/nhm-test.h"

/* System header files               */
#include <stddef.h>  /* NULL         */
#include <stdlib.h>  /* EXIT_SUCCESS */
#include <glib.h>    /* use gtypes   */


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static void nhm_nsm_connect_test            (void);
static void nhm_nsm_disconnect_test         (void);
static void nhm_nsm_register_app_status_test(void);
static void nhm_nsm_request_restart_test    (void);
static void nhm_nsm_on_lc_request_test      (void);
static void nhm_nsm_on_request_restart_test (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_nsm_test_main_cb:
 * @result:    Result returned by NSM
 * @user_data: Optional user data.
 *
 * Simulated callback of NHM main used in nhm_nsm_on_request_restart_test().
 */
static void
nhm_nsm_test_main_request_restart_cb(NsmErrorStatus_e result,
                                     gpointer         user_data)
{

}


/**
 * nhm_nsm_test_main_cb:
 * @type: Shutdown type
 * @id:   Shutdown client id.
 *
 * Simulated callback of NHM main used to test nhm_nsm_on_lc_request().
 *
 * Return value: Always NhmErrorStatus_Ok, since it is not relevant for test.
 */
static NhmErrorStatus_e
nhm_nsm_test_main_lc_request_cb(const guint type,
                                const guint id)
{
  return NhmErrorStatus_Ok;
}


/**
 * nhm_nsm_connect_test:
 *
 * Test nhm_nsm_connect().
 */
static void
nhm_nsm_connect_test(void)
{
  nhm_test_case_start("Test nhm_nsm_connect");

  /* Check 1: Bus connection fails */
  nhm_test_step_start("Bus connection fails");
  g_bus_get_sync_set_error = TRUE;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 2: Bus connection: ok. LifecycleControl: nok */
  nhm_test_step_start("LC control proxy creation fails");
  g_bus_get_sync_set_error                          = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error = TRUE;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 3: Bus connection: ok. LifecycleControl: ok. NodeStateConsumer: nok */
  nhm_test_step_start("Consumer proxy creation fails");
  g_bus_get_sync_set_error                          = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error = FALSE;
  nsm_dbus_consumer_proxy_new_sync_stub_set_error   = TRUE;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 4: Bus connection: ok. LifecycleControl: ok. NodeStateConsumer: ok. Client reg: ok.  IF export: nok */
  nhm_test_step_start("Export LC consumer interface fails");
  g_bus_get_sync_set_error                          = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error = FALSE;
  nsm_dbus_consumer_proxy_new_sync_stub_set_error   = FALSE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  g_dbus_interface_skeleton_export_stub_set_error   = TRUE;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 5: Bus connection: ok. LifecycleControl: ok. NodeStateConsumer: ok. Client reg: ok. IF export: ok. Reg: nok I */
  nhm_test_step_start("Client registration dbus error");
  g_bus_get_sync_set_error                                            = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error                   = FALSE;
  nsm_dbus_consumer_proxy_new_sync_stub_set_error                     = FALSE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  g_dbus_interface_skeleton_export_stub_set_error                     = FALSE;
  nsm_dbus_consumer_call_register_shutdown_client_sync_stub_set_error = TRUE;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 6: Bus connection: ok. LifecycleControl: ok. NodeStateConsumer: ok. Client reg: ok. IF export: ok. Reg: nok II */
  nhm_test_step_start("Client registration NSM error");
  g_bus_get_sync_set_error                                                = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error                       = FALSE;
  nsm_dbus_consumer_proxy_new_sync_stub_set_error                         = FALSE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  g_dbus_interface_skeleton_export_stub_set_error                         = FALSE;
  nsm_dbus_consumer_call_register_shutdown_client_sync_stub_set_error     = FALSE;
  nsm_dbus_consumer_call_register_shutdown_client_sync_stub_out_ErrorCode = NsmErrorStatus_Error;
  nhm_test_step_end(nhm_nsm_connect(NULL) == FALSE);
  nhm_nsm_disconnect();

  /* Check 7: Bus connection: ok. LifecycleControl: ok. NodeStateConsumer: ok. Client reg: ok. IF export: ok. Reg: ok */
  nhm_test_step_start("NSM connection successful");
  g_bus_get_sync_set_error                                                = FALSE;
  nsm_dbus_lc_control_proxy_new_sync_stub_set_error                       = FALSE;
  nsm_dbus_consumer_proxy_new_sync_stub_set_error                         = FALSE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  g_dbus_interface_skeleton_export_stub_set_error                         = FALSE;
  nsm_dbus_consumer_call_register_shutdown_client_sync_stub_set_error     = FALSE;
  nsm_dbus_consumer_call_register_shutdown_client_sync_stub_out_ErrorCode = NsmErrorStatus_Ok;
  nhm_test_step_end(nhm_nsm_connect(NULL) == TRUE);
  nhm_nsm_disconnect();

  (void) nhm_test_case_end();
}


/**
 * nhm_nsm_connect_test:
 *
 * Test nhm_nsm_disconnect().
 */
static void
nhm_nsm_disconnect_test(void)
{
  GError *error = NULL;

  nhm_test_case_start("Test nhm_nsm_disconnect");

  nhm_test_step_start("Nothing to free");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = NULL;
  nhm_nsm_lc_consumer              = NULL;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Free LC control");
  nhm_nsm_lc_control               = g_object_new(G_TYPE_DBUS_OBJECT_PROXY, NULL, NULL);
  nhm_nsm_consumer                 = NULL;
  nhm_nsm_lc_consumer              = NULL;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Unregister from NSM. Dbus failure");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = g_object_new(G_TYPE_DBUS_OBJECT_PROXY, NULL, NULL);
  nhm_nsm_lc_consumer              = g_object_new(G_TYPE_DBUS_OBJECT_SKELETON, NULL, NULL);
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = FALSE;
  g_set_error(&error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.error  = error;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Unregister from NSM. NSM failure");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = g_object_new(G_TYPE_DBUS_OBJECT_PROXY, NULL, NULL);
  nhm_nsm_lc_consumer              = g_object_new(G_TYPE_DBUS_OBJECT_SKELETON, NULL, NULL);
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.error  = NULL;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.out_ErrorCode = (gint) NsmErrorStatus_Error;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Unregister from NSM. Success.");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = g_object_new(G_TYPE_DBUS_OBJECT_PROXY, NULL, NULL);
  nhm_nsm_lc_consumer              = g_object_new(G_TYPE_DBUS_OBJECT_SKELETON, NULL, NULL);
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.error  = NULL;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.retval = TRUE;
  nsm_dbus_consumer_call_un_register_shutdown_client_sync_stub_ctrl.out_ErrorCode = (gint) NsmErrorStatus_Ok;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Release dbus connection");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = NULL;
  nhm_nsm_lc_consumer              = NULL;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_bus                      = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  nhm_test_step_start("Release pending requests");
  nhm_nsm_lc_control               = NULL;
  nhm_nsm_consumer                 = NULL;
  nhm_nsm_lc_consumer              = NULL;
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_pending_restart_requests = g_slist_append(nhm_nsm_pending_restart_requests,
                                                    g_new(NhmNsmPendingRestartRequest, 1));
  nhm_nsm_bus                      = NULL;

  nhm_nsm_disconnect();

  nhm_test_step_end(   (nhm_nsm_lc_control               == NULL)
                    && (nhm_nsm_consumer                 == NULL)
                    && (nhm_nsm_lc_consumer              == NULL)
                    && (nhm_nsm_pending_restart_requests == NULL)
                    && (nhm_nsm_bus                      == NULL));

  (void) nhm_test_case_end();
}


/**
 * nhm_nsm_register_app_status_test:
 *
 * Test nhm_nsm_register_app_status().
 */
static void
nhm_nsm_register_app_status_test(void)
{
  nhm_test_case_start("Test nhm_nsm_register_app_status");

  nhm_test_step_start("Forward call to NSM");
  nhm_nsm_register_app_status("App", FALSE);
  nhm_test_step_end(TRUE);

  (void) nhm_test_case_end();
}


/**
 * nhm_nsm_request_restart_test:
 *
 * Test nhm_nsm_request_restart().
 */
static void
nhm_nsm_request_restart_test(void)
{
  nhm_test_case_start("Test nhm_nsm_request_restart");

  nhm_test_step_start("Pass callback for response");
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_request_restart(NsmRestartReason_ApplicationFailure,
                          NSM_SHUTDOWNTYPE_NORMAL,
                          (NhmNsmLcRequestCb) 0x01,
                          NULL);
  nhm_test_step_end(g_slist_length(nhm_nsm_pending_restart_requests) == 1);
  g_slist_free_full(nhm_nsm_pending_restart_requests, &g_free);

  nhm_test_step_start("Pass no callback for response");
  nhm_nsm_pending_restart_requests = NULL;
  nhm_nsm_request_restart(NsmRestartReason_ApplicationFailure,
                          NSM_SHUTDOWNTYPE_NORMAL,
                          NULL,
                          NULL);
  nhm_test_step_end(g_slist_length(nhm_nsm_pending_restart_requests) == 0);
  g_slist_free_full(nhm_nsm_pending_restart_requests, &g_free);

  (void) nhm_test_case_end();
}


/**
 * nhm_nsm_on_lc_request_test:
 *
 * Test nhm_nsm_on_lc_request().
 */
static void
nhm_nsm_on_lc_request_test(void)
{
  nhm_test_case_start("Test nhm_nsm_on_lc_request_test");

  nhm_nsm_lc_request_cb = &nhm_nsm_test_main_lc_request_cb;
  nhm_test_step_start("Call NHM main callback");

  nhm_nsm_on_lc_request(NULL, NULL, NSM_SHUTDOWNTYPE_NORMAL, 0x00, NULL);

  nhm_test_step_end(TRUE);
  nhm_nsm_lc_request_cb = NULL;

  (void) nhm_test_case_end();
}


/**
 * nhm_nsm_on_request_restart_test:
 *
 * Test nhm_nsm_on_request_restart().
 */
static void
nhm_nsm_on_request_restart_test(void)
{
  NhmNsmPendingRestartRequest *cb = NULL;

  nhm_test_case_start("Test nhm_nsm_on_request_restart");

  nhm_test_step_start("RestartRequest returned with dbus error");
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.retval = FALSE;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.error  = NULL;
  g_set_error(&nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.error,
              G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  nhm_nsm_on_request_restart(NULL, NULL, NULL);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("RestartRequest returned with NSM error");
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.retval = TRUE;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.error  = NULL;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.out_ErrorCode  = (gint) NsmErrorStatus_Internal;
  nhm_nsm_on_request_restart(NULL, NULL, NULL);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("RestartRequest returned successful");
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.retval = TRUE;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.error  = NULL;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.out_ErrorCode  = (gint) NsmErrorStatus_Ok;
  nhm_nsm_on_request_restart(NULL, NULL, NULL);
  nhm_test_step_end(TRUE);

  nhm_test_step_start("Call NHM main callback");
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.retval = TRUE;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.error  = NULL;
  nsm_dbus_lc_control_call_request_node_restart_finish_stub_ctrl.out_ErrorCode  = (gint) NsmErrorStatus_Ok;

  cb = g_new(NhmNsmPendingRestartRequest, 1);
  cb->cb = &nhm_nsm_test_main_request_restart_cb;
  cb->user_data = NULL;
  nhm_nsm_pending_restart_requests = g_slist_append(nhm_nsm_pending_restart_requests, cb);
  nhm_nsm_on_request_restart(NULL, NULL, cb);
  nhm_test_step_end(g_slist_length(nhm_nsm_pending_restart_requests) == 0);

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

  nhm_test_start("nhm-nsm unit test");

  nhm_nsm_connect_test();
  nhm_nsm_disconnect_test();
  nhm_nsm_register_app_status_test();
  nhm_nsm_request_restart_test();
  nhm_nsm_on_lc_request_test();
  nhm_nsm_on_request_restart_test();

  return (nhm_test_end() == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
