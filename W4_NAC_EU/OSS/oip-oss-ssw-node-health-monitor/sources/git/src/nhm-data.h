#ifndef NHM_DATA
#define NHM_DATA

/* NHM - NodeHealthMonitor
 *
 * Definitions to write and read data the NHM maintains.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                                     */
#include <glib-2.0/glib.h> /* GLIB for lists, arrays, etc. */


/*******************************************************************************
*
* Exported types, constants and defines
*
*******************************************************************************/

/**
 * NhmNodeState:
 * @NHM_NODESTATE_NOTSET:   Default value to init. variables.
 * @NHM_NODESTATE_STARTED:  NHM writes this value when it starts.
 * @NHM_NODESTATE_SHUTDOWN: NHM writes this value when it is shut down.
 *
 * NhmNodeState is used to determine if the system has been shut down correctly.
 */
typedef enum
{
  NHM_NODESTATE_NOTSET,   /* Not set has to be '0' for range checks! */
  NHM_NODESTATE_STARTED,
  NHM_NODESTATE_SHUTDOWN,
  NHM_NODESTATE_LAST
} NhmNodeState;

/**
 * NhmFailedApp:
 * @name:      Name of the failed app.
 * @failcount: Number of times, the app. switched from running to failed.
 *
 * Info for a failed app, used to create list of failed apps in a LC.
 */
typedef struct
{
  gchar *name;
  guint  failcount;
} NhmFailedApp;

/**
 * NhmLcInfo:
 * @start_state: State which was found in flag file, when NHM started.
 * @failed_apps: List of failed apps in the LC.
 *
 * Info for a LC. Used to create an array with info. for multiple LCs.
 */
typedef struct
{
  NhmNodeState  start_state;
  GSList       *failed_apps;
} NhmLcInfo;


/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/* Init/DeInit data access */
gboolean     nhm_data_init               (void);
gboolean     nhm_data_deinit             (void);

/* Write and read node data */
gboolean     nhm_data_read_node          (GPtrArray   *nodeinfo,
                                          const guint  max_lc_cnt);
gboolean     nhm_data_write_node         (GPtrArray   *nodeinfo,
                                          const guint  max_lc_cnt);

/* Shutdown flag handling */
NhmNodeState nhm_data_read_shutdown_flag (void);
gboolean     nhm_data_write_shutdown_flag(NhmNodeState node_state);

/* Functions to free memory occupied by NHM data objects */
void         nhm_data_free_lc            (gpointer lc_data);
void         nhm_data_free_app           (gpointer failed_app);

/* Persistence lifecycle */
gboolean     nhm_data_lock_persistence(gboolean nhm_data_lock);

#endif /* NHM_DATA */
