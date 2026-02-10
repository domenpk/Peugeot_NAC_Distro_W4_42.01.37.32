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


/******************************************************************************
*
* Header includes
*
******************************************************************************/

/* Internal header files                                   */
#include "nhm-data-stub.h"         /* Own header           */
#include "../../../src/nhm-data.h" /* Original header      */

/* System header files                                     */
#include <glib-2.0/glib.h> /* GLIB for lists, arrays, etc. */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

gboolean     nhm_data_read_node_stub_return           = FALSE;
gboolean     nhm_data_write_node_stub_return          = FALSE;
gboolean     nhm_data_write_shutdown_flag_stub_return = FALSE;
NhmNodeState nhm_data_read_shutdown_flag_stub_return  = NHM_NODESTATE_NOTSET;
gboolean     nhm_data_init_stub_return                = FALSE;
gboolean     nhm_data_deinit_stub_return              = FALSE;
gboolean     nhm_data_lock_persistence_stub_return    = FALSE;



/******************************************************************************
*
* Interfaces. Exported functions
*
******************************************************************************/


/**
 * nhm_data_free_app_stub:
 *
 * Stub for nhm_data_free_app().
 */
void
nhm_data_free_app_stub(gpointer failed_app)
{
  if(((NhmFailedApp*) failed_app)->name != NULL)
  {
    g_free(((NhmFailedApp*) failed_app)->name);
    ((NhmFailedApp*) failed_app)->name = NULL;
  }

  g_free(failed_app);
}


/**
 * nhm_data_free_lc_stub:
 *
 * Stub for nhm_data_free_lc()
 */
void
nhm_data_free_lc_stub(gpointer lc_data)
{
  if(((NhmLcInfo*) lc_data)->failed_apps != NULL)
  {
    g_slist_free_full(((NhmLcInfo*) lc_data)->failed_apps,
                      &nhm_data_free_app_stub);
  }

  ((NhmLcInfo*) lc_data)->failed_apps = NULL;

  g_free(lc_data);
}


/**
 * nhm_data_read_node_stub:
 *
 * Stub for nhm_data_read_node()
 */
gboolean
nhm_data_read_node_stub(GPtrArray   *nodedata,
                        const guint  max_lc_cnt)
{
  return nhm_data_read_node_stub_return;
}


/**
 * nhm_data_write_node_stub:
 *
 * Stub for nhm_data_write_node()
 */
gboolean
nhm_data_write_node_stub(GPtrArray   *nodeinfo,
                         const guint  max_lc_cnt)
{
  return nhm_data_write_node_stub_return;
}


/**
 * nhm_data_write_shutdown_flag_stub:
 *
 * Stub for nhm_data_write_shutdown_flag()
 */
gboolean
nhm_data_write_shutdown_flag_stub(NhmNodeState node_state)
{
  return nhm_data_write_shutdown_flag_stub_return;
}


/**
 * nhm_data_read_shutdown_flag_stub:
 *
 * Stub for nhm_data_read_shutdown_flag()
 */
NhmNodeState
nhm_data_read_shutdown_flag_stub(void)
{
  return nhm_data_read_shutdown_flag_stub_return;
}


/**
 * nhm_data_init_stub:
 *
 * Stub for nhm_data_init()
 */
gboolean
nhm_data_init_stub(void)
{
  return nhm_data_init_stub_return;
}


/**
 * nhm_data_deinit_stub:
 *
 * Stub for nhm_data_deinit()
 */
gboolean
nhm_data_deinit_stub(void)
{
  return nhm_data_deinit_stub_return;
}


/**
 * nhm_data_lock_persistence_stub:
 *
 * Stub for nhm_data_lock_persistence()
 */
gboolean
nhm_data_lock_persistence_stub(gboolean nhm_data_lock)
{
  return nhm_data_lock_persistence_stub_return;
}
