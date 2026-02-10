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
 * SECTION:nhm-systemd-test
 * @title: NodeHealthMonitor (NHM) systemd unit test
 * @short_description: Unit test for an automatic check of the NHM systemd
 *                     observation.
 *
 * The unit test will stimulate the NHM systemd observation and check for the
 * expected reactions.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Include the stubbed main file of the NHM. Its functions will be tested! */
#include "nhm-systemd-test.h"

/* System header files                   */
#include <stddef.h>        /* NULL       */
#include <glib.h>          /* use gtypes */
#include <gio/gio.h>       /* gdbus      */


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Variables to check callback on unit state change */
static gboolean        nhm_systemd_test_app_state_changed_cb_called = FALSE;
static gchar          *nhm_systemd_test_app_state_changed_cb_name   = NULL;
static NhmAppStatus_e  nhm_systemd_test_app_state_changed_cb_status = NhmAppStatus_Ok;


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static gint nhm_test_systemd_connect                     (void);
static gint nhm_test_systemd_disconnect                  (void);
static gint nhm_systemd_test_active_state_string_to_enum (void);
static gint nhm_systemd_test_find_unit_by_name           (void);
static gint nhm_systemd_test_free_unit                   (void);
static gint nhm_systemd_test_unit_active_state_changed   (void);
static gint nhm_systemd_test_unit_added                  (void);
static gint nhm_systemd_test_unit_removed                (void);

static void nhm_systemd_test_app_state_changed_cb        (const gchar    *name,
                                                          NhmAppStatus_e  status);

static guint nhm_systemd_bus_get_cb_test                  (void);
static guint nhm_systemd_subscribe_cb_test                (void);
static guint nhm_systemd_process_initial_units_test       (void);
static guint nhm_systemd_unit_properties_changed_test     (void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nhm_systemd_test_app_state_changed_cb:
 * @name:   Name of the application, whose state changed
 * @status: New status of the application.
 *
 * The function is not  a test case, but a callback that will be used during
 * the tests.
 */
static void
nhm_systemd_test_app_state_changed_cb(const gchar    *name,
                                      NhmAppStatus_e  status)
{
  /* Remember that callback was called and store passed parameters */
  nhm_systemd_test_app_state_changed_cb_called = TRUE;
  nhm_systemd_test_app_state_changed_cb_name   = (gchar*) name;
  nhm_systemd_test_app_state_changed_cb_status = status;
}


/**
 * nhm_test_systemd_connect:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_connect() function.
 */
static gint
nhm_test_systemd_connect(void)
{
  gint retval = 0;

  nhm_systemd_connect(NULL);

  return retval;
}


/**
 * nhm_test_systemd_disconnect:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_disconnect() function.
 */
static gint
nhm_test_systemd_disconnect(void)
{
  gint                        retval = 0;
  GDbusConnectionCallSyncCall calls[1];

  /* Setup call control for stub */
  g_dbus_connection_call_sync_stub_control.calls = calls;

  /* Step 1: No connection => Don't try to free */
  nhm_systemd_conn              = NULL;
  nhm_systemd_observed_units    = NULL;
  nhm_systemd_unit_add_sig_id   = 1;
  nhm_systemd_unit_rem_sig_id   = 2;
  nhm_systemd_events_subscribed = TRUE;

  nhm_systemd_disconnect();

  retval += (   (nhm_systemd_conn              == NULL)
             && (nhm_systemd_observed_units    == NULL)
             && (nhm_systemd_unit_add_sig_id   == 1)
             && (nhm_systemd_unit_rem_sig_id   == 2)
             && (nhm_systemd_events_subscribed == TRUE)) ? 0U : 1U;

  /* Connection, but not subscribed => Destroy connection */
  nhm_systemd_conn              = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);
  nhm_systemd_observed_units    = NULL;
  nhm_systemd_unit_add_sig_id   = 0;
  nhm_systemd_unit_rem_sig_id   = 0;
  nhm_systemd_events_subscribed = FALSE;

  nhm_systemd_disconnect();

  retval += (   (nhm_systemd_events_subscribed == FALSE)
             && (nhm_systemd_unit_add_sig_id   == 0)
             && (nhm_systemd_unit_rem_sig_id   == 0)
             && (nhm_systemd_observed_units    == NULL)
             && (nhm_systemd_conn              == NULL)) ? 0U : 1U;

  /* Connection, subscribed, unsubscribe succeeds => Destroy connection */
  nhm_systemd_conn              = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);
  nhm_systemd_observed_units    = NULL;
  nhm_systemd_unit_add_sig_id   = 1;
  nhm_systemd_unit_rem_sig_id   = 2;
  nhm_systemd_events_subscribed = TRUE;

  g_dbus_connection_call_sync_stub_control.count = 0;
  calls[0].rval  = g_variant_new("()");
  calls[0].error = NULL;

  nhm_systemd_disconnect();

  retval += (   (nhm_systemd_events_subscribed == FALSE)
             && (nhm_systemd_unit_add_sig_id   == 0)
             && (nhm_systemd_unit_rem_sig_id   == 0)
             && (nhm_systemd_observed_units    == NULL)
             && (nhm_systemd_conn              == NULL)) ? 0U : 1U;

  /* Connection, subscribed, unsubscribe fails => Keep connection */
  nhm_systemd_conn              = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);
  nhm_systemd_observed_units    = NULL;
  nhm_systemd_unit_add_sig_id   = 1;
  nhm_systemd_unit_rem_sig_id   = 2;
  nhm_systemd_events_subscribed = TRUE;

  g_dbus_connection_call_sync_stub_control.count = 0;
  calls[0].rval  = NULL;
  calls[0].error = NULL;
  g_set_error(&calls[0].error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  nhm_systemd_disconnect();

  retval += (   (nhm_systemd_events_subscribed == TRUE)
             && (nhm_systemd_unit_add_sig_id   == 0)
             && (nhm_systemd_unit_rem_sig_id   == 0)
             && (nhm_systemd_observed_units    == NULL)
             && (nhm_systemd_conn              != NULL)) ? 0U : 1U;

  g_object_unref(nhm_systemd_conn);


  return retval;
}


/**
 * nhm_systemd_test_active_state_string_to_enum:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_active_state_string_to_enum() function.
 */
static gint
nhm_systemd_test_active_state_string_to_enum(void)
{
  gint retval = 0;

  /* Check 1: active -> NHM_ACTIVE_STATE_ACTIVE */
  retval = (   nhm_systemd_active_state_string_to_enum("active")
            == NHM_ACTIVE_STATE_ACTIVE) ? 0 : -1;

  /* Check 2: inactive -> NHM_ACTIVE_STATE_INACTIVE */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("inactive")
              == NHM_ACTIVE_STATE_INACTIVE) ? 0 : -1;
  }

  /* Check 3: activating -> NHM_ACTIVE_STATE_ACTIVATING */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("activating")
              == NHM_ACTIVE_STATE_ACTIVATING) ? 0 : -1;
  }

  /* Check 4: deactivating -> NHM_ACTIVE_STATE_DEACTIVATING */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("deactivating")
              == NHM_ACTIVE_STATE_DEACTIVATING) ? 0 : -1;
  }

  /* Check 5: failed -> NHM_ACTIVE_STATE_FAILED */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("failed")
              == NHM_ACTIVE_STATE_FAILED) ? 0 : -1;
  }

  /* Check 6: reloading -> NHM_ACTIVE_STATE_RELOADING */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("reloading")
              == NHM_ACTIVE_STATE_RELOADING) ? 0 : -1;
  }

  /* Check 6: ? -> NHM_ACTIVE_STATE_UNKNOWN */
  if(retval == 0)
  {
    retval = (nhm_systemd_active_state_string_to_enum("")
              == NHM_ACTIVE_STATE_UNKNOWN) ? 0 : -1;
  }

  return retval;
}


/**
 * nhm_systemd_test_find_unit_by_name:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_find_unit_by_name() function.
 */
static gint
nhm_systemd_test_find_unit_by_name(void)
{
  gint           retval = 0;
  NhmSystemdUnit u1;
  NhmSystemdUnit u2;

  /* Check 1: Valid compare */
  u1.name = "Unit1";
  u2.name = "Unit1";
  retval = (nhm_systemd_find_unit_by_name(&u1, &u2) == 0) ? 0 : -1;

  /* Check 2: Invalid compare I */
  if(retval == 0)
  {
    u1.name = "Unit1";
    u2.name = "Unit2";
    retval = (nhm_systemd_find_unit_by_name(&u1, &u2) == -1) ? 0 : -1;
  }

  /* Check 3: Invalid compare II */
  if(retval == 0)
  {
    u1.name = "Unit2";
    u2.name = "Unit1";
    retval = (nhm_systemd_find_unit_by_name(&u1, &u2) == 1) ? 0 : -1;
  }

  return retval;
}


/**
 * nhm_systemd_test_free_unit:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_free_unit() function.
 */
static gint
nhm_systemd_test_free_unit(void)
{
  NhmSystemdUnit *unit = g_new(NhmSystemdUnit, 1);

  /* Check 1: Free normal unit object */
  unit->active_state = NHM_ACTIVE_STATE_UNKNOWN;
  unit->name         = g_strdup("Unit");
  unit->path         = g_strdup("/path/to/unit");

  nhm_systemd_free_unit(unit);

  return 0;
}


/**
 * nhm_systemd_test_unit_active_state_changed:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_unit_active_state_changed() function.
 */
static gint
nhm_systemd_test_unit_active_state_changed(void)
{
  gint           retval = 0;
  NhmSystemdUnit unit   = {"Unit", "Path", NHM_ACTIVE_STATE_UNKNOWN};

  /* Check 1: Change NHM_ACTIVE_STATE_UNKNOWN -> NHM_ACTIVE_STATE_UNKNOWN */
  nhm_systemd_app_status_cb = &nhm_systemd_test_app_state_changed_cb;
  nhm_systemd_test_app_state_changed_cb_called = FALSE;
  nhm_systemd_test_app_state_changed_cb_name   = NULL;
  nhm_systemd_test_app_state_changed_cb_status = NhmAppStatus_Ok;

  nhm_systemd_unit_active_state_changed(&unit, NHM_ACTIVE_STATE_UNKNOWN);

  /* Check that no callback occured */
  retval = (nhm_systemd_test_app_state_changed_cb_called == FALSE) ? 0 : -1;

  /* Check 2: Change NHM_ACTIVE_STATE_UNKNOWN -> NHM_ACTIVE_STATE_ACTIVE */
  if(retval == 0)
  {
    nhm_systemd_app_status_cb                    = &nhm_systemd_test_app_state_changed_cb;
    nhm_systemd_test_app_state_changed_cb_called = FALSE;
    nhm_systemd_test_app_state_changed_cb_name   = NULL;
    nhm_systemd_test_app_state_changed_cb_status = NhmAppStatus_Failed;

    nhm_systemd_unit_active_state_changed(&unit, NHM_ACTIVE_STATE_ACTIVE);

    /* Assert that callback occurred */
    retval = (   (nhm_systemd_test_app_state_changed_cb_called == TRUE)
              && (g_strcmp0(nhm_systemd_test_app_state_changed_cb_name, unit.name) == 0)
              && (nhm_systemd_test_app_state_changed_cb_status == NhmAppStatus_Ok))
             ? 0 : -1;
  }

  /* Check 2: Change NHM_ACTIVE_STATE_ACTIVE -> NHM_ACTIVE_STATE_FAILED */
  if(retval == 0)
  {
    nhm_systemd_app_status_cb                    = &nhm_systemd_test_app_state_changed_cb;
    nhm_systemd_test_app_state_changed_cb_called = FALSE;
    nhm_systemd_test_app_state_changed_cb_name   = NULL;
    nhm_systemd_test_app_state_changed_cb_status = NhmAppStatus_Ok;

    nhm_systemd_unit_active_state_changed(&unit, NHM_ACTIVE_STATE_FAILED);

    /* Assert that callback occurred */
    retval = (   (nhm_systemd_test_app_state_changed_cb_called == TRUE)
              && (g_strcmp0(nhm_systemd_test_app_state_changed_cb_name, unit.name) == 0)
              && (nhm_systemd_test_app_state_changed_cb_status == NhmAppStatus_Failed))
             ? 0 : -1;
  }

  return retval;
}


/**
 * nhm_systemd_test_unit_added:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_unit_added() function.
 */
static gint
nhm_systemd_test_unit_added(void)
{
  gint            retval = 0;
  GVariant       *param  = NULL;
  NhmSystemdUnit *unit   = NULL;

  /* Check 1: Wrong parameter format */
  nhm_systemd_observed_units = NULL;
  param = g_variant_new("(uss)", 10, "Wrong", "Unit");

  nhm_systemd_unit_added(NULL,
                         NULL,
                         NULL,
                         NULL,
                         NULL,
                         param,
                         NULL);

  retval = (nhm_systemd_observed_units == NULL) ? 0 : -1;

  /* Check 2: New unit added, but no service */
  if(retval == 0)
  {
    nhm_systemd_observed_units = NULL;
    param = g_variant_new("(so)", "Unit", "/Path/to/Unit");
    nhm_systemd_unit_added(NULL,
                           NULL,
                           NULL,
                           NULL,
                           NULL,
                           param,
                           NULL);
    g_variant_unref(param);
    /* Check that unit was not added */
    retval = (nhm_systemd_observed_units == NULL) ? 0 : -1;
  }

  /* Check 3: Add new service */
  if(retval == 0)
  {
    nhm_systemd_observed_units = NULL;
    param = g_variant_new("(so)", "Unit.service", "/Path/to/Unit");

    nhm_systemd_unit_added(NULL,
                           NULL,
                           NULL,
                           NULL,
                           NULL,
                           param,
                           NULL);

    g_variant_unref(param);
    /* Check that unit was added */
    unit = (NhmSystemdUnit*) nhm_systemd_observed_units->data;
    retval = (   (g_strcmp0(unit->name, "Unit.service") == 0)
              && (g_strcmp0(unit->path, "/Path/to/Unit") == 0)
              && (unit->active_state == NHM_ACTIVE_STATE_INACTIVE)) ? 0 : -1;

    g_slist_free_full(nhm_systemd_observed_units, &nhm_systemd_free_unit);
  }

  /* Check 4: Add same service */
  if(retval == 0)
  {
    param = g_variant_new("(so)", "Unit.service", "/Path/to/Unit");

    /* Add unit to the list */
    nhm_systemd_observed_units = NULL;
    unit = g_new(NhmSystemdUnit, 1);
    unit->name         = g_strdup("Unit.service");
    unit->path         = g_strdup("/Path/to/Unit");
    unit->active_state = NHM_ACTIVE_STATE_UNKNOWN;

    nhm_systemd_observed_units = g_slist_append(nhm_systemd_observed_units, unit);

    nhm_systemd_unit_added(NULL,
                           NULL,
                           NULL,
                           NULL,
                           NULL,
                           param,
                           NULL);

    g_variant_unref(param);
    retval = (g_slist_length(nhm_systemd_observed_units) == 1) ? 0 : -1;

    g_slist_free_full(nhm_systemd_observed_units, &nhm_systemd_free_unit);
  }

  return retval;
}


/**
 * nhm_systemd_test_unit_removed:
 * @Return: 0, if test succeeded. Otherwise -1.
 *
 * Test nhm_systemd_unit_removed() function.
 */
static gint
nhm_systemd_test_unit_removed(void)
{
  gint            retval = 0;
  GVariant       *param  = NULL;
  NhmSystemdUnit *unit;

  /* Preparation: Build up a list with an observed unit */
  nhm_systemd_observed_units = NULL;
  unit = g_new(NhmSystemdUnit, 1);
  unit->name         = g_strdup("Unit.service");
  unit->path         = g_strdup("/Path/to/Unit");
  unit->active_state = NHM_ACTIVE_STATE_UNKNOWN;

  nhm_systemd_observed_units = g_slist_append(nhm_systemd_observed_units, unit);

  /* Reuse unit variable to point on first list element */
  unit = (NhmSystemdUnit*) (nhm_systemd_observed_units->data);


  /* Check 1: Invalid parameter format  */
  param = g_variant_new("(uss)", 10, "Unit", "/Path/to/Unit");

  nhm_systemd_unit_removed(NULL,
                           NULL,
                           NULL,
                           NULL,
                           NULL,
                           param,
                           NULL);
  g_variant_unref(param);
  /* Assert unit still on the list */
  retval = (   (g_strcmp0(unit->name, "Unit.service") == 0)
            && (g_strcmp0(unit->path, "/Path/to/Unit") == 0)
            && (unit->active_state == NHM_ACTIVE_STATE_UNKNOWN)) ? 0 : -1;

  /* Check 2: No service removed */
  if(retval == 0)
  {
    param = g_variant_new("(so)", "Unit1", "/Path/to/Unit");

    nhm_systemd_unit_removed(NULL,
                             NULL,
                             NULL,
                             NULL,
                             NULL,
                             param,
                             NULL);
    g_variant_unref(param);
    /* Assert unit still on the list */
    retval = (   (g_strcmp0(unit->name, "Unit.service")  == 0)
              && (g_strcmp0(unit->path, "/Path/to/Unit") == 0)
              && (unit->active_state == NHM_ACTIVE_STATE_UNKNOWN)) ? 0 : -1;
  }

  /* Check 3: Unknown unit removed */
  if(retval == 0)
  {
    param = g_variant_new("(so)", "Unit1.service", "/Path/to/Unit");

    nhm_systemd_unit_removed(NULL,
                             NULL,
                             NULL,
                             NULL,
                             NULL,
                             param,
                             NULL);
    g_variant_unref(param);
    /* Assert unit still on the list */
    retval = (   (g_strcmp0(unit->name, "Unit.service") == 0)
              && (g_strcmp0(unit->path, "/Path/to/Unit") == 0)
              && (unit->active_state == NHM_ACTIVE_STATE_UNKNOWN)) ? 0 : -1;
  }

  /* Check 4: Unit removed */
  if(retval == 0)
  {
    param = g_variant_new("(so)", "Unit.service", "/Path/to/Unit");

    nhm_systemd_unit_removed(NULL,
                             NULL,
                             NULL,
                             NULL,
                             NULL,
                             param,
                             NULL);
    g_variant_unref(param);
    retval = (nhm_systemd_observed_units == NULL) ? 0 : -1;
  }

  return retval;
}


/**
 * nhm_systemd_bus_get_cb_test:
 *
 * Test nhm_systemd_bus_get_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_systemd_bus_get_cb_test(void)
{
  guint             retval = 0;
  GBusGetFinishCall call[1];

  /* Check: g_bus_get_finish returns error  */
  g_bus_get_finish_stub_ctrl.idx  = 0;
  g_bus_get_finish_stub_ctrl.call = call;
  call[0].error  = NULL;
  call[0].retval = NULL;
  g_set_error(&call[0].error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  g_dbus_connection_call_stub_called = FALSE;
  nhm_systemd_bus_get_cb(NULL, NULL, NULL);
  retval += (g_dbus_connection_call_stub_called == FALSE) ? 0: 1;

  /* Check: No error occurred */
  g_bus_get_finish_stub_ctrl.idx  = 0;
  g_bus_get_finish_stub_ctrl.call = call;
  call[0].error  = NULL;
  call[0].retval = g_object_new(G_TYPE_DBUS_CONNECTION, NULL, NULL);

  g_dbus_connection_call_stub_called = FALSE;
  nhm_systemd_bus_get_cb(NULL, NULL, NULL);
  retval += (g_dbus_connection_call_stub_called == TRUE) ? 0: 1;
  g_object_unref(nhm_systemd_conn);

  return retval;
}


/**
 * nhm_systemd_subscribe_cb_test:
 *
 * Test nhm_systemd_subscribe_cb().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_systemd_subscribe_cb_test(void)
{
  guint retval = 0;
  GDbusConnectionCallFinishCall call[1];
  GDbusConnectionCallSyncCall   sync_call[1];

  /* Initialize g_dbus_connection_call_finish returns */
  g_dbus_connection_call_finish_stub_ctrl.calls = call;

  /* Check: Subscribe failed */
  g_dbus_connection_call_finish_stub_ctrl.count = 0;
  call[0].out_error = NULL;
  call[0].retval    = NULL;
  g_set_error(&call[0].out_error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  nhm_systemd_events_subscribed      = FALSE;
  g_dbus_connection_call_stub_called = FALSE;

  nhm_systemd_subscribe_cb(NULL, NULL, NULL);

  retval += (   (g_dbus_connection_call_stub_called == FALSE)
             && (nhm_systemd_events_subscribed      == FALSE)) ? 0 : 1;

  /* Check: Subscribe succeeded */
  g_dbus_connection_call_finish_stub_ctrl.count = 0;
  call[0].out_error = NULL;
  call[0].retval    = g_variant_new("()");

  g_dbus_connection_call_sync_stub_control.count = 0;
  g_dbus_connection_call_sync_stub_control.calls = sync_call;

  sync_call[0].error = NULL;
  sync_call[0].rval  = NULL;
  g_set_error(&sync_call[0].error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, NULL);

  nhm_systemd_events_subscribed      = FALSE;
  g_dbus_connection_call_stub_called = FALSE;

  nhm_systemd_subscribe_cb(NULL, NULL, NULL);

  retval += (nhm_systemd_events_subscribed == TRUE) ? 0 : 1;

  return retval;
}


/**
 * nhm_systemd_process_initial_units_test:
 *
 * Test nhm_systemd_process_initial_units().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_systemd_process_initial_units_test(void)
{
  /* Todo: Chnage to procees list test */
  GVariantBuilder *builder   = NULL;
  guint            retval    = 0;
  GVariant        *unit_list = NULL;

  /* ListUnits return one service, one unit */
  builder = g_variant_builder_new (G_VARIANT_TYPE("a(ssssssouso)"));
  g_variant_builder_add(builder, "(ssssssouso)",  "1", "2", "3", "4", "5", "6", "/a/b/c", 100, "7", "/a/b/c");
  g_variant_builder_add(builder, "(ssssssouso)",  "1.service", "2", "3", "4", "5", "6", "/a/b/c", 100, "7", "/a/b/c");
  unit_list = g_variant_new("(a(ssssssouso))", builder);
  g_variant_builder_unref(builder);

  nhm_systemd_observed_units = NULL;
  nhm_systemd_process_initial_units(unit_list);
  retval += (g_slist_length(nhm_systemd_observed_units) == 1) ? 0: 1;

  g_slist_free_full(nhm_systemd_observed_units, &nhm_systemd_free_unit);

  return retval;
}


/**
 * nhm_systemd_unit_properties_changed_test:
 *
 * Test nhm_systemd_unit_properties_changed().
 *
 * Return value: Number of failed test steps.
 */
static guint
nhm_systemd_unit_properties_changed_test(void)
{
  /* Todo: Change to properties callback */
  guint           retval    = 0;
  GVariant       *prop_dict = NULL;
  const gchar    *state_str = NULL;
  NhmSystemdUnit  unit      = {"unit", "path", NHM_ACTIVE_STATE_FAILED};

  /* Check: Invalid property format */
  prop_dict = g_variant_new("()", NULL);
  nhm_systemd_observed_units = NULL;
  nhm_systemd_unit_properties_changed(NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      prop_dict,
                                      NULL);
  retval += (nhm_systemd_observed_units != NULL) ? 1 : 0;
  g_variant_unref(prop_dict);

  /* Check: No active state */
  prop_dict = g_variant_parse(NULL, "('hallo', @a{sv} {'Hello':  <'World'>}, ['hallo'])", NULL, NULL, NULL);
  nhm_systemd_observed_units = NULL;
  nhm_systemd_unit_properties_changed(NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      prop_dict,
                                      NULL);
  retval += (nhm_systemd_observed_units != NULL) ? 1 : 0;
  g_variant_unref(prop_dict);

  /* Check: Service unknown */
  prop_dict = g_variant_parse(NULL, "('hallo', @a{sv} {'ActiveState':  <'active'>}, ['hallo'])", NULL, NULL, NULL);
  nhm_systemd_observed_units = NULL;
  nhm_systemd_unit_properties_changed(NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      NULL,
                                      prop_dict,
                                      NULL);
  retval += (nhm_systemd_observed_units != NULL) ? 1 : 0;
  g_variant_unref(prop_dict);

  /* Check: ActiveState changed */
  prop_dict = g_variant_parse(NULL, "('hallo', @a{sv} {'ActiveState':  <'active'>}, ['hallo'])", NULL, NULL, NULL);
  nhm_systemd_observed_units = NULL;
  nhm_systemd_observed_units = g_slist_append(nhm_systemd_observed_units, &unit);
  nhm_systemd_app_status_cb  = &nhm_systemd_test_app_state_changed_cb;
  nhm_systemd_unit_properties_changed(NULL,
                                      NULL,
                                      "path",
                                      NULL,
                                      NULL,
                                      prop_dict,
                                      NULL);
  retval += (   ((NhmSystemdUnit*) nhm_systemd_observed_units->data)->active_state
             != NHM_ACTIVE_STATE_ACTIVE) ? 1 : 0;
  nhm_systemd_observed_units = g_slist_remove(nhm_systemd_observed_units, &unit);
  g_variant_unref(prop_dict);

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

  g_type_init();

  /* Test interfaces */
  retval = nhm_test_systemd_connect();
  retval = (retval == 0) ? nhm_test_systemd_disconnect()                   : -1;

  /* Test static functions */
  retval = (retval == 0) ? nhm_systemd_test_active_state_string_to_enum()  : -1;

  /* Test helper functions */
  retval = (retval == 0) ? nhm_systemd_test_find_unit_by_name()            : -1;
  retval = (retval == 0) ? nhm_systemd_test_free_unit()                    : -1;

  /* Test unit state change chain */
  retval = (retval == 0) ? nhm_systemd_test_unit_active_state_changed()    : -1;
  retval = (retval == 0) ? nhm_systemd_test_unit_added()                   : -1;
  retval = (retval == 0) ? nhm_systemd_test_unit_removed()                 : -1;

  /* Test "connecting" callback functions */
  retval = (retval == 0) ? nhm_systemd_bus_get_cb_test()                   : -1;
  retval = (retval == 0) ? nhm_systemd_subscribe_cb_test()                 : -1;
  retval = (retval == 0) ? nhm_systemd_process_initial_units_test()        : -1;

  /* Test ActiveState requesting and its callback */
  retval = (retval == 0) ? nhm_systemd_unit_properties_changed_test()      : -1;

  return retval;
}
