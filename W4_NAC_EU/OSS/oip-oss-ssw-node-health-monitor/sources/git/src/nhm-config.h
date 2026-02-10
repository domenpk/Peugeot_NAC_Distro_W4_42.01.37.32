#ifndef NHM_CONFIG_H
#define NHM_CONFIG_H

/* NHM - NodeHealthMonitor
 *
 * Definitions to load and process the configuration of the NHM.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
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

/* System header files      */
#include <glib.h> /* gtypes */


/*******************************************************************************
*
* Exported types, constants and defines
*
*******************************************************************************/

/**
 * NhmConfigUserland:
 * @interval: Interval for userland checks in [s].
 * @file:    List of files.     NHM checks if they exist.
 * @proc:    List of processes. NHM runs them and checks their return.
 * @prog:    List of programs.  NHM checks if they are active.
 * @dbus:    List of busses.    NHM checks if communication is possible.
 *
 * The structure combines the configuration for the NHM userland checks.
 */
typedef struct
{
  guint   interval;
  gchar **file;
  gchar **proc;
  gchar **prog;
  gchar **dbus;
} NhmConfigUserland;


/**
 * NhmConfigCommon:
 * @no_restart_apps: List of apps. whose restart requests shall be blocked.
 * @max_lc_count:    Max. number of historic lifecycles.
 * @max_failed_apps: Max. number of failed apps. before a restart is requested.
 * @ul_cfg:          Structure containing configuration for userland checks.
 *
 * The structure combines the configuration for the NHM.
 */
typedef struct
{
  gchar             **no_restart_apps;
  guint               max_lc_count;
  guint               max_failed_apps;
  NhmConfigUserland   userland;
} NhmConfigCommon;


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NhmConfigCommon* nhm_config_load(void);
void             nhm_config_free(NhmConfigCommon *cfg);

#endif /* NHM_CONFIG_H */
