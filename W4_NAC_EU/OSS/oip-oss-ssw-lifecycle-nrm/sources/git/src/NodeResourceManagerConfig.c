/* NRM - NodeResourceMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Liviu Ciocanta <Liviu.Ciocanta@continental-corporation.com>
 */

/**
 * SECTION:NodeResourceManagerConfig
 * @title: NodeResourceManager (NRM) configuration handling
 * @short_description: Load and process NRM configuration
 *
 * This section is to load and process the configuration for the NRM.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                       */
#include "../inc/private/NodeResourceManagerConfig.h" /* Own header           */
#include "../inc/private/CGroupsMonitor.h" /* for soft/hard limit default values */

/* System header files                          */
#include <stddef.h>  /* NULL                    */
#include <glib.h>    /* gtypes                  */
#include <dlt.h>     /* DLT traces              */


/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/
DLT_IMPORT_CONTEXT(NrmiCtx)
/* File to load config from (flag 'CONFDIR' comes from Makefile) */
#define NRM_CFG_FILE (CONFDIR"node-resource-manager.conf")


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Functions to import and process configuration */
static guint   nrm_config_load_uint        (GKeyFile  *file,
                                            const gchar *group,
                                            const gchar *keyConf,
                                            guint      defval);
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
 * nrm_config_load_uint:
 * @file:   Valid pointer to loaded key file.
 * @group:  Group name, in which key resists
 * @keyConf:    Key name
 * @defval: Default return, if value can't be read.
 *
 * The function loads an unsigned integer from the given file, group and key.
 * If the key is not accessible or the read value is negative, the default
 * value is returned.
 *
 * Return value: Unsigned integer loaded from config file or default value.
 */
static guint nrm_config_load_uint(GKeyFile *file,
        const gchar *group,
        const gchar *keyConf,
        guint       defval)
{
  GError *error  = NULL;
  gint    keyval = 0;
  guint   retVal = 0;

  /* Load value from key */
  keyval = g_key_file_get_integer(file, group, keyConf, &error);

  if(error == NULL)
  {
    /* Value from config could be read. Check if it is negative. */
    if(keyval >= 0)
    {
      retVal = (guint) keyval;
      DLT_LOG(NrmiCtx,
              DLT_LOG_INFO,
              DLT_STRING("NRM: Loaded config value.");
              DLT_STRING("Group:"); DLT_STRING(group);
              DLT_STRING("Key:");   DLT_STRING(keyConf);
              DLT_STRING("Value:"); DLT_UINT(retVal));
    }
    else
    {
      /* Error. A negative number has been read. Use default value. */
      retVal = defval;
      DLT_LOG(NrmiCtx,
              DLT_LOG_ERROR,
              DLT_STRING("NRM: Failed to load config value.");
              DLT_STRING("Error: Value out of range.");
              DLT_STRING("Group:"); DLT_STRING(group);
              DLT_STRING("Key:");   DLT_STRING(keyConf);
              DLT_STRING("Use default:"); DLT_UINT(retVal);
      );
    }
  }
  else
  {
    /* Error. Failed to load the value. Print error and use default value. */
    retVal = defval;
    DLT_LOG(NrmiCtx,
            DLT_LOG_ERROR,
            DLT_STRING("NRM: Failed to load config value.");
            DLT_STRING("Error: Could not get integer.");
            DLT_STRING("Group:");  DLT_STRING(group);
            DLT_STRING("Key:");    DLT_STRING(keyConf);
            DLT_STRING("Reason:"); DLT_STRING(error->message);
            DLT_STRING("Use default:"); DLT_UINT(retVal);
    );
    g_error_free(error);
  }

  return retVal;
}

/*******************************************************************************
*
* Interfaces. Exported functions. See Header for detailed description.
*
*******************************************************************************/


/**
 * nrm_config_load:
 *
 * The function loads the configuration. If a values are not accessible,
 * default values are used.
 *
 * Return value: Pointer to a new created configuration struct that has to be
 * freed with nrm_config_free().
 */
NrmConfig* nrm_config_load(void)
{
  GKeyFile        *file  = NULL;
  GError          *error = NULL;
  NrmConfig *cfg   = NULL;

  /* Open the key file and create the config struct to be returned */
  file = g_key_file_new();
  cfg  = (NrmConfig*)g_new(NrmConfig, (gsize) 1U);

  (void) g_key_file_load_from_file(file, NRM_CFG_FILE, G_KEY_FILE_NONE, &error);

  if(error == NULL)
  {
    /* Key file could be opened. Load config values */
    cfg->mem_hard_limit		= nrm_config_load_uint      (file,
                                                        "global",
                                                        "mem_hard_limit",
                                                        MEM_HARD_LIMIT_PERCENT);
    cfg->mem_soft_limit		= nrm_config_load_uint      (file,
                                                        "global",
                                                        "mem_soft_limit",
                                                        MEM_SOFT_LIMIT_PERCENT);

  }
  else
  {
    /* Error. Key file could not be opened. Use default values for settings. */
    cfg->mem_hard_limit	= MEM_HARD_LIMIT_PERCENT;
    cfg->mem_soft_limit = MEM_SOFT_LIMIT_PERCENT;

    DLT_LOG(NrmiCtx,
            DLT_LOG_ERROR,
            DLT_STRING("NRM: Failed to open configuration.");
            DLT_STRING("Error: Loading key file failed.");
            DLT_STRING("File:");    DLT_STRING(NRM_CFG_FILE);
            DLT_STRING("Reason:");  DLT_STRING(error->message));
    g_error_free(error);
  }

  g_key_file_free(file);

  return cfg;
}

/**
 * nrm_config_free:
 * @cfg: Pointer to a valid configuration struct.
 *
 * Destroys a configuration loaded with nrm_config_load().
 */
void nrm_config_free(NrmConfig *cfg)
{
   g_free(cfg);
}

