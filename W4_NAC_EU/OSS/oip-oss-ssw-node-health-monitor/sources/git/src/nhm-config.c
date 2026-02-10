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
 * SECTION:nhm-config
 * @title: NodeHealthMonitor (NHM) configuration handling
 * @short_description: Load and process NHM configuration
 *
 * This section is to load and process the configuration for the NHM.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                       */
#include "nhm-config.h" /* Own header           */
#include "nhm-helper.h" /* NHM helper functions */

/* System header files                          */
#include <stddef.h>  /* NULL                    */
#include <glib.h>    /* gtypes                  */
#include <dlt.h>     /* DLT traces              */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

/* File to load config from (flag 'CONFDIR' comes from Makefile) */
#define NHM_CFG_FILE (CONFDIR"node-health-monitor.conf")


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Functions to import and process configuration */
static guint   nhm_config_load_uint        (GKeyFile  *file,
                                            gchar     *group,
                                            gchar     *key,
                                            guint      defval);
static gchar **nhm_config_load_string_array(GKeyFile  *file,
                                            gchar     *group,
                                            gchar     *key,
                                            gchar    **defval);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* No local variables used */


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/


/**
 * nhm_config_load_uint:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key resists
 * @key:    Key name
 * @defval: Default return, if value can't be read.
 *
 * The function loads an unsigned integer from the given file, group and key.
 * If the key is not accessible or the read value is negative, the default
 * value is returned.
 *
 * Return value: Unsigned integer loaded from config file or default value.
 */
static guint
nhm_config_load_uint(GKeyFile *file,
                     gchar    *group,
                     gchar    *key,
                     guint     defval)
{
  GError *error  = NULL;
  gint    keyval = 0;
  guint   retval = 0;

  /* Load value from key */
  keyval = g_key_file_get_integer(file, group, key, &error);

  if(error == NULL)
  {
    /* Value from config could be read. Check if it is negative. */
    if(keyval >= 0)
    {
      retval = (guint) keyval;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_INFO,
              DLT_STRING("NHM: Loaded config value.");
              DLT_STRING("Group:"); DLT_STRING(group);
              DLT_STRING("Key:");   DLT_STRING(key);
              DLT_STRING("Value:"); DLT_UINT(retval));
    }
    else
    {
      /* Error. A negative number has been read. Use default value. */
      retval = defval;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to load config value.");
              DLT_STRING("Error: Value out of range.");
              DLT_STRING("Group:"); DLT_STRING(group);
              DLT_STRING("Key:");   DLT_STRING(key));
    }
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retval = defval;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to load config value.");
            DLT_STRING("Error: Could not get integer.");
            DLT_STRING("Group:");  DLT_STRING(group);
            DLT_STRING("Key:");    DLT_STRING(key);
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }

  return retval;
}


/**
 * nhm_config_load_string_array:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key resists
 * @key:    Key name
 * @defval: Default return, if value can't be read. May be NULL.
 *
 * The function loads a string list from the given file, group and key.
 * If the key is not accessible, the default value is returned.
 *
 *  Return value: Ptr. to a string array that has to be freed with
 *  g_strfreev() (or %NULL if it was passed as @defval).
 */
static gchar**
nhm_config_load_string_array(GKeyFile *file,
                             gchar    *group,
                             gchar    *key,
                             gchar   **defval)
{
  /* Function local variables */
  GError  *error       = NULL;
  gchar  **retval      = NULL;
  gsize    list_size   = 0;
  gchar   *loaded_list = NULL;

  /* Load value from key */
  retval = g_key_file_get_string_list(file, group, key, &list_size, &error);

  if(error == NULL)
  {
    loaded_list = g_strjoinv(";", retval);

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_INFO,
            DLT_STRING("NHM: Loaded config value.");
            DLT_STRING("Group:"); DLT_STRING(group);
            DLT_STRING("Key:");   DLT_STRING(key);
            DLT_STRING("Value:"); DLT_STRING(loaded_list));

    g_free(loaded_list);
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retval = g_strdupv(defval);

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to load config value.");
            DLT_STRING("Error: Could not get string.");
            DLT_STRING("Group:");  DLT_STRING(group);
            DLT_STRING("Key:");    DLT_STRING(key);
            DLT_STRING("Reason:"); DLT_STRING(error->message));
    g_error_free(error);
  }

  return retval;
}


/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/


/**
 * nhm_config_load:
 *
 * The function loads the configuration. If a values are not accessible,
 * default values are used.
 *
 * Return value: Pointer to a new created configuration struct that has to be
 * freed with nhm_config_free().
 */
NhmConfigCommon*
nhm_config_load(void)
{
  GKeyFile        *file  = NULL;
  GError          *error = NULL;
  NhmConfigCommon *cfg   = NULL;

  /* Open the key file and create the config struct to be returned */
  file = g_key_file_new();
  cfg  = g_new(NhmConfigCommon, (gsize) 1U);

  (void) g_key_file_load_from_file(file, NHM_CFG_FILE, G_KEY_FILE_NONE, &error);

  if(error == NULL)
  {
    /* Key file could be opened. Load config values */
    cfg->max_lc_count    = nhm_config_load_uint        (file,
                                                        "node",
                                                        "historic_lc_count",
                                                        0);
    cfg->max_failed_apps = nhm_config_load_uint        (file,
                                                        "node",
                                                        "max_failed_apps",
                                                        0);
    cfg->no_restart_apps = nhm_config_load_string_array(file,
                                                        "node",
                                                        "no_restart_apps",
                                                        NULL);
    cfg->userland.interval = nhm_config_load_uint      (file,
                                                        "userland",
                                                        "ul_chk_interval",
                                                        0);
    cfg->userland.file   = nhm_config_load_string_array(file,
                                                        "userland",
                                                        "monitored_files",
                                                        NULL);
    cfg->userland.prog   = nhm_config_load_string_array(file,
                                                        "userland",
                                                        "monitored_progs",
                                                        NULL);
    cfg->userland.proc   = nhm_config_load_string_array(file,
                                                        "userland",
                                                        "monitored_procs",
                                                        NULL);
    cfg->userland.dbus   = nhm_config_load_string_array(file,
                                                        "userland",
                                                        "monitored_dbus",
                                                        NULL);
  }
  else
  {
    /* Error. Key file could not be opened. Use default values for settings. */
    cfg->max_lc_count      = 0;
    cfg->max_failed_apps   = 0;
    cfg->no_restart_apps   = NULL;
    cfg->userland.interval = 0;
    cfg->userland.file     = NULL;
    cfg->userland.prog     = NULL;
    cfg->userland.proc     = NULL;
    cfg->userland.dbus     = NULL;

    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to open configuration.");
            DLT_STRING("Error: Loading key file failed.");
            DLT_STRING("File:");    DLT_STRING(NHM_CFG_FILE);
            DLT_STRING("Reason:");  DLT_STRING(error->message));
    g_error_free(error);
  }

  g_key_file_free(file);

  return cfg;
}

/**
 * nhm_config_free:
 * @cfg: Pointer to a valid configuration struct.
 *
 * Destroys a configuration loaded with nhm_config_load().
 */
void
nhm_config_free(NhmConfigCommon *cfg)
{
  /* g_strfreev can handle NULL on its own */
  g_strfreev(cfg->no_restart_apps);
  g_strfreev(cfg->userland.file);
  g_strfreev(cfg->userland.prog);
  g_strfreev(cfg->userland.proc);
  g_strfreev(cfg->userland.dbus);

  g_free(cfg);
}

