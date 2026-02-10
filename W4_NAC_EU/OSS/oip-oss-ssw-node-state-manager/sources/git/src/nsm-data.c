/*******************************************************************************
*
* Copyright (c) 2016 Continental Automotive Systems, Inc.
*
* Author: Jean-Pierre.Bogler@continental-corporation.com
*
* Implementation of the persistence access
*
* The NodeStateManager (NSM) will set persistence values like the
* ApplicationMode. The implementation is done in this file.
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
*******************************************************************************/

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Own header files                                                     */
#include "nsm-data.h"                       /* Own header               */
#include "NodeStateManager.h"               /* NSM types                */

/* System header files                                                  */
#include <glib.h>                           /* GLib lists               */
#include <gio/gio.h>                        /* GDBus                    */
#include <dlt.h>                            /* DLT traces               */
#include <string.h>                         /* strlen                   */
#include <persistence_client_library.h>     /* Init/DeInit PCL          */
#include <persistence_client_library_key.h> /* Access persistent data   */
#include <systemd/sd-login.h>               /* Get unit name            */
#include <stdlib.h>                         /* free() unit name         */

/* Generated header files                                               */
#include "NodeStateLifecycleControl.h"      /* LifecycleControl  object */
#include "NodeStateConsumer.h"              /* NodeStateConsumer object */


/*******************************************************************************
*
* Local defines, macros and type definitions.
*
*******************************************************************************/

DLT_IMPORT_CONTEXT(nsm_main_dlt_ctx)


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

static gchar* nsm_data_get_unit_name(void);


/*******************************************************************************
*
* Local variables and constants
*
*******************************************************************************/

/* Use this flag to see if persistency initialization was called.*/
static gboolean nsm_data_pers_initialized = FALSE;


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nsm_data_get_unit_name:
 * @return: String containing the name of the unit that started the NSM. Has to
 * be freed with g_free(). %NULL if no unit name could be determined.
 *
 * The function tries to retrieve the name of the systemd unit that started the
 * NSM. The value is required to initialize the PCL correctly.
 */
static gchar*
nsm_data_get_unit_name(void)
{
  char  *sd_unit   = NULL;
  gchar *retval    = NULL;
  int    sd_retval = 0;

  sd_retval = sd_pid_get_unit(getpid(), &sd_unit);

  if(sd_retval > -1)
  {
    if(g_str_has_suffix(sd_unit, ".service"))
    {
      /* Retrieved systemd service name */
      retval = g_strndup(sd_unit, strlen(sd_unit) - sizeof(".service") + 1);
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NSM: Failed to retrieve systemd unit name.");
              DLT_STRING("Error: Did not receive a valid service name.");
              DLT_STRING("Sd unit:"); DLT_STRING(sd_unit));
    }

    free(sd_unit);
  }
  else
  {
    DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NSM: Failed to retrieve systemd unit name.");
            DLT_STRING("Error: Systemd returned invalid.");
            DLT_STRING("Sd return:"); DLT_INT(sd_retval));
  }

  return retval;
}


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * nsm_data_init:
 *
 * The function calls the initialization of persistency only once. It can be
 * used right before a read/write operation, to avoid an unnecessary
 * initialization, if no read/writes are performed.
 */
void
nsm_data_init(void)
{
  gchar *nsm_unit   = NULL;
  int    pcl_return = -1;

  if(nsm_data_pers_initialized == FALSE)
  {
    nsm_unit = nsm_data_get_unit_name();

    if(nsm_unit != NULL)
    {
      pcl_return = pclInitLibrary(nsm_unit, PCL_SHUTDOWN_TYPE_NONE);

      if(pcl_return < 0)
      {
        DLT_LOG(nsm_main_dlt_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NSM: Failed to initialize PCL.");
            DLT_STRING("Error: Unexpected PCL return.");
            DLT_STRING("Return:"); DLT_INT(pcl_return));
      }

      g_free(nsm_unit);
    }
    else
    {
      DLT_LOG(nsm_main_dlt_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NSM: PCL could not be initialized.");
              DLT_STRING("Error: Systemd service name could not be determined."));
    }

    nsm_data_pers_initialized = TRUE;
  }
}


/**
 * nsm_data_deinit:
 *
 * Deinitialize the persistence access.
 */
void
nsm_data_deinit()
{
  int pcl_return  = 0;

  /* Deinitialize the PCL , only if it was initialized in this LC*/
  if(nsm_data_pers_initialized == TRUE)
  {
    pcl_return = pclDeinitLibrary();

    if(pcl_return < 0)
    {
      DLT_LOG(nsm_main_dlt_ctx,
          DLT_LOG_WARN,
          DLT_STRING("NSM: Failed to deinitialize PCL.");
      DLT_STRING("Error: Unexpected PCL return.");
      DLT_STRING("Return:"); DLT_INT(pcl_return));
    }
  }
}
