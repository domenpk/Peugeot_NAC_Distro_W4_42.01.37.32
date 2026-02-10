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
 * SECTION:nhm-data
 * @title: NodeHealthMonitor (NHM) data handling
 * @short_description: Writing and reading of NHM data
 *
 * This section is for writing and reading the data the NHM maintains and the
 * "shutdown flag" using the persistence client library (PCL). The content of
 * a NHM data file is structured in the following way:
 *
 * Ver    | # of Lc | state  | # of apps | # app chars | app name    | app fails
 * 4 Byte | 4 Byte  | 4 Byte | 4 Byte    | 4 Byte      | # app chars | 4 Byte
 *                                       | # app chars | app name    | app fails
 *                                       | 4 Byte      | # app chars | 4 Byte
 *                                                                  ...
 *                  | state  | # of apps | # app chars | app name    | app fails
 *                  | 4 Byte | 4 Byte    | 4 Byte      | # app chars | 4 Byte
 *                                       | # app chars | app name    | app fails
 *                                       | 4 Byte      | # app chars | 4 Byte
 *                                                                  ...
 *
 * At the start of the file, the version of the NHM is stored. The version is
 * followed by the number of stored life cycles. For each life cycle, the first
 * information is the shutdown state. After that, the number of failed apps in
 * the life cycle is stored. For each failed app, the app name is stored
 * (string length and string) and the fail count.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                       */
#include "nhm-data.h"    /* Own header          */
#include "nhm-helper.h"  /* DLT context         */

/* System header files                                                       */
#include <systemd/sd-login.h>                /* Get systemd unit for PCL     */
#include <stddef.h>                          /* NULL                         */
#include <string.h>                          /* Use strlen                   */
#include <stdlib.h>                          /* Use strtoul                  */
#include <dlt.h>                             /* DLT traces                   */
#include <glib.h>                            /* GLIB for lists, arrays, etc. */
#include <persistence_client_library.h>      /* Init/DeInit PCL              */
#include <persistence_client_library_key.h>  /* Access persistent keys       */
#include <persistence_client_library_file.h> /* Access persistent files      */
#include <persistence_client_library_error_def.h>

/*******************************************************************************
*
* Constants, types and defines
*
*******************************************************************************/

/* File in which NHM data is persisted */
#define NHM_NODE_DATA_FILE ("nhm_node_data")
#define NHM_NODE_DATA_DBID 0xFF

/* Persistence IDs to manage shutdown flag */
#define NHM_SHUTDOWN_FLAG_LDBID 0xFF
#define NHM_SHUTDOWN_FLAG_NAME  "PKV_NHM_SHUTDOWN_FLAG"


/*******************************************************************************
*
* Prototypes for file local functions (see implementation for description)
*
*******************************************************************************/

/* Helper functions */
static guint32       nhm_data_str_to_ver(const gchar *ver);

/* Write and read of data */
static NhmFailedApp* nhm_data_read_app    (int fd);
static NhmLcInfo*    nhm_data_read_lc     (int fd);
static gboolean      nhm_data_write_app   (int fd, NhmFailedApp *app_data);
static gboolean      nhm_data_write_lc    (int fd, NhmLcInfo    *lc_data);
static gchar*        nhm_data_get_pcl_unit(void);


/*******************************************************************************
*
* Local (static) functions
*
*******************************************************************************/

/**
 * nhm_data_version_to_str:
 * @ver: String containing the package version. The @ver can consist of
 *       up to four pos. numbers <= 255, separated by dots (e.g. "1.2.3.4").
 *
 * The function will convert a version string (four positive numbers <= 255,
 * separated by dots) to a 32 Bit value.
 *
 * Return value: Numeric value representing the version number.
 */
static guint32
nhm_data_str_to_ver(const gchar *ver)
{
  gchar** ver_split = NULL;
  guint   ver_idx   = 0;
  guint32 version   = 0;
  guint32 ver_num   = 0;

  ver_split = g_strsplit(ver, ".", 4);

  for(ver_idx = 0; ver_idx < g_strv_length(ver_split); ver_idx++)
  {
    ver_num  = (guint32) strtoul(ver_split[ver_idx], NULL, 10);
    version |= (guint32) (ver_num << (24 -(8 * ver_idx)));
  }

  g_strfreev(ver_split);

  return version;
}


/**
 * nhm_data_read_app:
 * @fd: Open file descriptor for reading file.
 *
 * The function reads the data stored for an app. An overview about the storage
 * format is in the header, on top of this file.
 *
 * Return value: Pointer to a new allocated NhmFailedApp structure that has to
 *               be freed with nhm_data_free_app() or %NULL if loading from file
 *               failed.
 */
static NhmFailedApp*
nhm_data_read_app(int fd)
{
  guint         app_name_len = 0;
  int           pcl_retval   = 0;
  NhmFailedApp *app_data     = NULL;

  /* Read app name length */
  pcl_retval = pclFileReadData(fd, (void*) &app_name_len, sizeof(app_name_len));

  if(pcl_retval == sizeof(app_name_len))
  {
    /* Allocate storage for app and app name and read it */
    app_data = g_new(NhmFailedApp, 1);
    app_data->name = g_new(gchar, app_name_len);

    pcl_retval = pclFileReadData(fd, (void*) app_data->name, app_name_len);

    if(pcl_retval == (int) app_name_len)
    {
      if((app_name_len > 0) && (app_data->name[app_name_len -1] == '\0'))
      {
        /* Read the apps. fail count */
        pcl_retval = pclFileReadData(fd,
                                     (void*) &(app_data->failcount),
                                     sizeof(app_data->failcount));

        if(pcl_retval != sizeof(app_data->failcount))
        {
          nhm_data_free_app(app_data);
          app_data = NULL;
          DLT_LOG(nhm_helper_trace_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NHM: Failed to read app data.");
                  DLT_STRING("Error: Failed to read fail count.");
                  DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
        }
      }
      else
      {
        nhm_data_free_app(app_data);
        app_data = NULL;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to read app data.");
                DLT_STRING("Error: App name is invalid.");
                DLT_STRING("App name length:"); DLT_INT(pcl_retval));
      }
    }
    else
    {
      nhm_data_free_app(app_data);
      app_data = NULL;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to read app data.");
              DLT_STRING("Error: Failed to read app name.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to read app data.");
            DLT_STRING("Error: Failed to read app name length.");
            DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
  }

  return app_data;
}


/**
 * nhm_data_read_lc:
 * @fd: Open file descriptor for reading file.
 *
 * The function reads the data stored for a LC. An overview about the storage
 * format. Is in the header on top of this file.
 *
 * Return value: Pointer to a new allocated NhmLcInfo structure that has to
 *               be freed with nhm_data_free_lc() or %NULL if loading from file
 *               failed.
 */
static NhmLcInfo*
nhm_data_read_lc(int fd)
{
  guint         app_idx    = 0;
  guint         app_cnt    = 0;
  int           pcl_retval = 0;
  NhmFailedApp *app_data   = NULL;
  NhmLcInfo    *lc_data    = NULL;

  /* Create LC info and read 'shutdown' flag */
  lc_data = g_new(NhmLcInfo, 1);
  lc_data->failed_apps = NULL;

  pcl_retval = pclFileReadData(fd,
                               (void*) &lc_data->start_state,
                               sizeof(lc_data->start_state));

  if(pcl_retval == sizeof(lc_data->start_state))
  {
    /* Check that the obtained start state is valid */
    if(lc_data->start_state <  NHM_NODESTATE_LAST)
    {
      /* Read number of stored apps in LC */
      pcl_retval = pclFileReadData(fd, (void*) &app_cnt, sizeof(app_cnt));

      if(pcl_retval == sizeof(app_cnt))
      {
        /* Read data for every failed app in the LC */
        for(app_idx = 0; (lc_data != NULL) && (app_idx < app_cnt); app_idx++)
        {
          app_data = nhm_data_read_app(fd);

          if(app_data != NULL)
          {
            lc_data->failed_apps = g_slist_append(lc_data->failed_apps, app_data);
          }
          else
          {
            /* An error occurred. Free the read apps and the LC */
            nhm_data_free_lc(lc_data);
            lc_data = NULL;
            DLT_LOG(nhm_helper_trace_ctx,
                    DLT_LOG_ERROR,
                    DLT_STRING("NHM: Failed to read LC data.");
                    DLT_STRING("Error: Failed to read failed app data.");
                    DLT_STRING("App:"); DLT_UINT(app_idx));
          }
        }
      }
      else
      {
        nhm_data_free_lc(lc_data);
        lc_data = NULL;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to read LC data.");
                DLT_STRING("Error: Failed to read number of failed apps.");
                DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
      }
    }
    else
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to read LC data.");
              DLT_STRING("Error: Read invalid start state.");
              DLT_STRING("Start state:"); DLT_INT(lc_data->start_state));
      nhm_data_free_lc(lc_data);
      lc_data = NULL;
    }
  }
  else
  {
    nhm_data_free_lc(lc_data);
    lc_data = NULL;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to read LC data.");
            DLT_STRING("Error: Failed to read start state.");
            DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
  }

  return lc_data;
}


/**
 * nhm_data_write_app:
 * @fd:       Open file descriptor for writing file
 * @app_data: App data that should be persisted
 *
 * The function stores the persistent data of a (failed) app object. An overview
 * about the storage format is in the header, on top of this file.
 *
 * Return value: %TRUE:  App data successfully written.
 *               %FALSE: Failed to write App data.
 */
static gboolean
nhm_data_write_app(int fd, NhmFailedApp *app_data)
{
  int      pcl_retval   = 0;
  guint    app_name_len = 0;
  gboolean retval       = FALSE;

  /* Store length of app name (including string terminator) */
  app_name_len = strlen((char*) app_data->name) + 1;
  pcl_retval   = pclFileWriteData(fd,
                                  (void*) &app_name_len,
                                  sizeof(app_name_len));

  if(pcl_retval == sizeof(app_name_len))
  {
    /* Store app name (including string terminator) */
    pcl_retval = pclFileWriteData(fd, (void*) app_data->name, app_name_len);

    if(pcl_retval == (int) app_name_len)
    {
      /* Store app fail count */
      pcl_retval = pclFileWriteData(fd,
                                    (void*) &(app_data->failcount),
                                    sizeof(app_data->failcount));

      if(pcl_retval == sizeof(app_data->failcount))
      {
        retval = TRUE;
      }
      else
      {
        retval = FALSE;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to write app data.");
                DLT_STRING("Error: PCL failed write fail count.");
                DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
      }
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to write app data.");
              DLT_STRING("Error: PCL failed write app name.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }
  }
  else
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to write app data.");
            DLT_STRING("Error: PCL failed write app name length.");
            DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
  }

  return retval;
}


/**
 * nhm_data_write_lc:
 * @fd:      Open file descriptor for writing file
 * @lc_data: LC data that should be persisted
 *
 * The function stores the persistent data of a LC object. An overview
 * about the storage format is in the header, on top of this file.
 *
 * Return value: %TRUE:  LC data successfully written.
 *               %FALSE: Failed to write LC data.
 */
static gboolean
nhm_data_write_lc(int fd, NhmLcInfo *lc_data)
{
  int           pcl_retval    = 0;
  GSList       *app_list      = NULL;
  guint         app_list_size = 0;
  gboolean      retval        = TRUE;

  /* Store 'shutdown state'. */
  pcl_retval = pclFileWriteData(fd,
                                (void*) &(lc_data->start_state),
                                sizeof(lc_data->start_state));

  if(pcl_retval == sizeof(lc_data->start_state))
  {
    /* Store the number of failed apps. that occurred in this LC */
    app_list      = lc_data->failed_apps;
    app_list_size = (app_list != NULL) ? g_slist_length(app_list) : 0;
    pcl_retval    = pclFileWriteData(fd,
                                     (void*) &app_list_size,
                                     sizeof(app_list_size));

    if(pcl_retval == sizeof(app_list_size))
    {
      /* Store app data for each failed app in LC */
      for(app_list = lc_data->failed_apps;
          (retval == TRUE) && (app_list != NULL);
          app_list = g_slist_next(app_list))
      {
        if(nhm_data_write_app(fd, (NhmFailedApp*) app_list->data) == FALSE)
        {
          retval = FALSE;
          DLT_LOG(nhm_helper_trace_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NHM: Failed to write LC data.");
                  DLT_STRING("Error: Failed to write failed apps."));
        }
      }
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to write LC data.");
              DLT_STRING("Error: PCL failed to write number of failed apps.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }
  }
  else
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to write LC data.");
            DLT_STRING("Error: PCL failed write LC start state.");
            DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
  }

  return retval;
}


/**
 * nhm_data_get_pcl_unit:
 *
 * The function tries to retrieve the name of the systemd unit that started the
 * NHM. The value is required to initialize the PCL correctly.
 *
 * Return value: String containing the name of the unit that started the NHM.
 *               Has to be freed with g_free(). %NULL if no unit name could be 
 *               determined.
 */
static gchar*
nhm_data_get_pcl_unit(void)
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
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to retrieve systemd unit name.");
              DLT_STRING("Error: Did not receive a valid service name.");
              DLT_STRING("Sd unit:"); DLT_STRING(sd_unit));
    }

    free(sd_unit);
  }
  else
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to retrieve systemd unit name.");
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
 * nhm_data_free_failed_app:
 * @failed_app: Pointer to 'NhmFailedApp' object.
 *
 * Frees the memory occupied by a 'NhmFailedApp' object.
 * Can be used in 'g_slist_free_full' to free the list of failed apps.
 */
void
nhm_data_free_app(gpointer failed_app)
{
  if(((NhmFailedApp*) failed_app)->name != NULL)
  {
    g_free(((NhmFailedApp*) failed_app)->name);
    ((NhmFailedApp*) failed_app)->name = NULL;
  }

  g_free(failed_app);
}


/**
 * nhm_data_free_lc:
 * @lc_data: Pointer to 'NhmLcInfo' object.
 *
 * Frees the memory occupied by a 'NhmLcInfo' object.
 * It is used as 'free func' for the array 'nodeinfo'.
 */
void
nhm_data_free_lc(gpointer lc_data)
{
  if(((NhmLcInfo*) lc_data)->failed_apps != NULL)
  {
    g_slist_free_full(((NhmLcInfo*) lc_data)->failed_apps,
                      &nhm_data_free_app);
  }

  ((NhmLcInfo*) lc_data)->failed_apps = NULL;

  g_free(lc_data);
}


/**
 * nhm_data_read_node:
 * @nodedata:   An initialized pointer array.
 * @max_lc_cnt: Max. amount of previous Lifecycles that should be loaded.
 *
 * The function reads the data stored for the node. An overview about the
 * storage format is in the header, on top of this file.
 *
 * Return value: %TRUE:  Node data successfully loaded.
 *               %FALSE: Failed to load node data.
 */
gboolean
nhm_data_read_node(GPtrArray   *nodedata,
                   const guint  max_lc_cnt)
{
  int        fd            = -1;
  int        pcl_retval    = 0;
  guint      nhm_version   = 0;
  guint      lc_idx        = 0;
  guint      lc_list_size  = 0;
  gchar      eof           = '\0';
  NhmLcInfo *lc_data       = NULL;
  gboolean   retval        = TRUE;

  DLT_LOG(nhm_helper_trace_ctx,
          DLT_LOG_INFO,
          DLT_STRING("NHM: Loading previous LC data."));

  /* Open file descriptor for reading */
  fd = pclFileOpen(NHM_NODE_DATA_DBID, NHM_NODE_DATA_FILE, 0, 0);

  if(fd >= 0)
  {
    /* Read NHM version */
    pcl_retval = pclFileReadData(fd, (void*) &nhm_version, sizeof(nhm_version));

    if(pcl_retval == sizeof(nhm_version))
    {

      /* Check NHM version */
      if(nhm_version <= nhm_data_str_to_ver(VERSION))
      {
        /* Read # of stored LCs */
        pcl_retval = pclFileReadData(fd,
                                     (void*) &lc_list_size,
                                     sizeof(lc_list_size));

        if(pcl_retval == sizeof(lc_list_size))
        {
          /* Read all LCs. Store requested ones, throw away the others.
           * All LCs are read to check file consistency and detect EOF.
           */
          for(lc_idx = 0; (retval == TRUE) && (lc_idx < lc_list_size); lc_idx++)
          {
            lc_data = nhm_data_read_lc(fd);

            if(lc_data != NULL)
            {
              if(lc_idx < max_lc_cnt)
              {
                g_ptr_array_add(nodedata, lc_data);
              }
              else
              {
                nhm_data_free_lc(lc_data);
              }
            }
            else
            {
              /* Failed to read LC. */
              retval = FALSE;
              DLT_LOG(nhm_helper_trace_ctx,
                      DLT_LOG_ERROR,
                      DLT_STRING("NHM: Failed to read node data.");
                      DLT_STRING("Error: Failed read LC data.");
                      DLT_STRING("LC:"); DLT_UINT(lc_idx));
            }
          }

          /* Read the EOF */
          if(retval == TRUE)
          {
            /* Read EOF */
            pcl_retval = pclFileReadData(fd,
                                         (void*) &eof,
                                         sizeof(eof));
            if(pcl_retval == 0)
            {
              retval = TRUE;
            }
            else
            {
              retval = FALSE;
              DLT_LOG(nhm_helper_trace_ctx,
                      DLT_LOG_ERROR,
                      DLT_STRING("NHM: Failed to read node data.");
                      DLT_STRING("Error: Failed to read EOF.");
                      DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
            }
          }

          /* If there was an error and LCs already have been read */
          if((retval != TRUE) && (nodedata->len > 1))
          {
            /* Delete all read LCs. The first LC is the current LC. */
            g_ptr_array_remove_range(nodedata, 1, nodedata->len - 1);
          }
        }
        else
        {
          retval = FALSE;
          DLT_LOG(nhm_helper_trace_ctx,
                  DLT_LOG_ERROR,
                  DLT_STRING("NHM: Failed to read node data.");
                  DLT_STRING("Error: Failed to read LC count.");
                  DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
        }
      }
      else
      {
        retval = FALSE;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to read node data.");
                DLT_STRING("Error: Stored version not supported.");
                DLT_STRING("Stored version:"); DLT_INT(nhm_version));
      }
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to read node data.");
              DLT_STRING("Error: Failed to read NHM version.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }

    /* Always close the opened file */
    pcl_retval = pclFileClose(fd);

    if(pcl_retval != 0)
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: Read node data.");
              DLT_STRING("Warning: Failed to close file.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }
  }
  else
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to read node data.");
            DLT_STRING("Error: PCL failed to open file.");
            DLT_STRING("PCL return:"); DLT_INT(fd));
  }

  return retval;
}


/**
 * nhm_data_write_node:
 * @nodeinfo:   An pointer array containing node data.
 * @max_lc_cnt: Max. amount of previous Lifecycles that should be stored.
 *
 * The function stores data for the node. An overview about the storage format
 * is in the header, on top of this file.
 *
 * Return value: %TRUE:  Node data successfully written.
 *               %FALSE: Failed to write node data.
 */
gboolean
nhm_data_write_node(GPtrArray *nodeinfo, const guint max_lc_cnt)
{
  int      fd           = -1;
  int      pcl_retval   = 0;
  guint    nhm_version  = 0;
  guint    lc_list_size = 0;
  guint    lc_idx       = 0;
  gboolean retval       = TRUE;

  /* PCL always appends data if "new" file is written => Delete file */
  pcl_retval = pclFileRemove(NHM_NODE_DATA_DBID, NHM_NODE_DATA_FILE, 0, 0);

  if(pcl_retval < 0)
  {
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Issue writing node data.");
            DLT_STRING("Warning: Failed to delete old data.");
            DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
  }

  /* Open file descriptor for writing */
  fd = pclFileOpen(NHM_NODE_DATA_DBID, NHM_NODE_DATA_FILE, 0, 0);

  if(fd >= 0)
  {
    /* Store the NHM version */
    nhm_version = nhm_data_str_to_ver(VERSION);

    pcl_retval = pclFileWriteData(fd,
                                 (void*) &nhm_version,
                                 sizeof(nhm_version));

    if(pcl_retval == sizeof(nhm_version))
    {
      /* Store # of LCs (amount req. by config. or at least what we have) */
      lc_list_size = MIN(nodeinfo->len, max_lc_cnt);

      pcl_retval = pclFileWriteData(fd,
                                    (void*) &lc_list_size,
                                    sizeof(lc_list_size));

      if(pcl_retval == sizeof(lc_list_size))
      {
        /* Store data for each LC */
        for(lc_idx = 0; (retval == TRUE) && (lc_idx < lc_list_size); lc_idx++)
        {
          retval = nhm_data_write_lc(fd,
                                     (NhmLcInfo*) g_ptr_array_index(nodeinfo,
                                                                    lc_idx));
          if(retval == FALSE)
          {
            DLT_LOG(nhm_helper_trace_ctx,
                    DLT_LOG_ERROR,
                    DLT_STRING("NHM: Failed to write node data.");
                    DLT_STRING("Error: PCL failed to write LC.");
                    DLT_STRING("LC:"); DLT_UINT(lc_idx));
          }
        }
      }
      else
      {
        retval = FALSE;
        DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_ERROR,
                DLT_STRING("NHM: Failed to write node data.");
                DLT_STRING("Error: PCL failed to write LC count.");
                DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
      }
    }
    else
    {
      retval = FALSE;
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_ERROR,
              DLT_STRING("NHM: Failed to write node data.");
              DLT_STRING("Error: PCL failed to write NHM version.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }

    /* Always close the opened file */
    pcl_retval = pclFileClose(fd);

    if(pcl_retval != 0)
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: Write node data.");
              DLT_STRING("Warning: Failed to close file.");
              DLT_STRING("PCL return:"); DLT_INT(pcl_retval));
    }
  }
  else
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to write node data.");
            DLT_STRING("Error: PCL failed to open file.");
            DLT_STRING("PCL return:"); DLT_INT(fd));
  }

  return retval;
}


/**
 * nhm_data_write_shutdown_flag:
 * @node_state: Value that should be written to the shutdown flag
 *
 * The function writes the shut down flag to persistence.
 */
gboolean
nhm_data_write_shutdown_flag(NhmNodeState node_state)
{
  int      pcl_retval = 0;
  gboolean retval     = TRUE;

  pcl_retval = pclKeyWriteData(NHM_SHUTDOWN_FLAG_LDBID,
                               NHM_SHUTDOWN_FLAG_NAME,
                               0,
                               0,
                               (unsigned char*) &node_state,
                               sizeof(node_state));

  if(pcl_retval != sizeof(node_state))
  {
    /* Error: Did not write expected amount of bytes or got an error (< 0) */
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to write 'shutdown flag'.");
            DLT_STRING("Error: Unexpected return from PCL.");
            DLT_STRING("Database ID:"); DLT_INT(NHM_SHUTDOWN_FLAG_LDBID);
            DLT_STRING("Key:");         DLT_STRING(NHM_SHUTDOWN_FLAG_NAME);
            DLT_STRING("User:");        DLT_INT(0);
            DLT_STRING("Seat:");        DLT_INT(0);
            DLT_STRING("Return:");      DLT_INT(pcl_retval));
  }

  return retval;
}


/**
 * nhm_data_read_shutdown_flag:
 *
 * The function reads the persistent shut down flag.
 *
 * Return value: Shutdown flag read from persistence.
 */
NhmNodeState
nhm_data_read_shutdown_flag(void)
{
  int          pcl_retval = 0;
  NhmNodeState retval     = NHM_NODESTATE_NOTSET;

  pcl_retval = pclKeyReadData(NHM_SHUTDOWN_FLAG_LDBID,
                              NHM_SHUTDOWN_FLAG_NAME,
                              0,
                              0,
                              (unsigned char*) &retval,
                              sizeof(retval));

  if(pcl_retval == sizeof(retval))
  {
    /* If LC state is out of range due to file corruption redefine it */
    if(retval >= NHM_NODESTATE_LAST)
    {
      retval = NHM_NODESTATE_NOTSET;
    }
  }
  else
  {
    /* Error: Did not read expected amount of bytes or got an error (< 0) */
    retval = NHM_NODESTATE_NOTSET;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_ERROR,
            DLT_STRING("NHM: Failed to read 'shutdown flag'.");
            DLT_STRING("Error: Unexpected return from PCL.");
            DLT_STRING("Database ID:"); DLT_INT(NHM_SHUTDOWN_FLAG_LDBID);
            DLT_STRING("Key:");         DLT_STRING(NHM_SHUTDOWN_FLAG_NAME);
            DLT_STRING("User:");        DLT_INT(0);
            DLT_STRING("Seat:");        DLT_INT(0);
            DLT_STRING("Return:");      DLT_INT(pcl_retval));
  }

  return retval;
}


/**
 * nhm_data_init:
 *
 * The function initializes the access to persistent data.
 *
 * Return value: %TRUE:  Persistent data access possible.
 *               %FALSE: Error initializing persistent data access.
 */
gboolean
nhm_data_init(void)
{
  int       pcl_ret  = 0;
  gboolean  retval   = FALSE;
  gchar    *pcl_unit = NULL;

  /* PCL init needs to know the systemd service which started us */
  pcl_unit = nhm_data_get_pcl_unit();

  if(pcl_unit != NULL)
  {
    pcl_ret = pclInitLibrary(pcl_unit, PCL_SHUTDOWN_TYPE_NONE);

    if(pcl_ret > -1)
    {
      retval = TRUE;
    }
    else
    {
      DLT_LOG(nhm_helper_trace_ctx,
              DLT_LOG_WARN,
              DLT_STRING("NHM: PCL could not be initialized.");
              DLT_STRING("Return:"); DLT_INT(pcl_ret));
    }

    g_free(pcl_unit);
  }

  return retval;
}


/**
 * nhm_data_deinit:
 *
 * The function deinitializes the access to persistent data.
 *
 * Return value: %TRUE:  Persistent data access deinitialized.
 *               %FALSE: Error deinitializing persistent data access.
 */
gboolean
nhm_data_deinit(void)
{
  int      pcl_ret = 0;
  gboolean retval  = TRUE;

  /* Deinitialize the PCL */
  pcl_ret = pclDeinitLibrary();

  if(pcl_ret < 0)
  {
    retval = FALSE;
    DLT_LOG(nhm_helper_trace_ctx,
            DLT_LOG_WARN,
            DLT_STRING("NHM: PCL could not be deinitialized."),
            DLT_STRING("Return:"); DLT_INT(pcl_ret));
  }

  return retval;
}

/**
 * nhm_data_lock_persistence:
 *
 * The function locks/unlocks the access to persistent data.
 *
 * Return value: %TRUE:  Persistent data access lock/unlock successful.
 *               %FALSE: Error locking/unlocking persistent data access.
 */
gboolean
nhm_data_lock_persistence(gboolean nhm_data_lock)
{
  gboolean retval = FALSE;
  int pcl_ret = EPERS_COMMON;

  if(nhm_data_lock == TRUE)
  {
    pcl_ret = pclLifecycleSet(PCL_SHUTDOWN);
  }
  else
  {
    pcl_ret = pclLifecycleSet(PCL_SHUTDOWN_CANCEL);
  }

  if(pcl_ret < 0)
  {
    DLT_LOG(nhm_helper_trace_ctx,
                DLT_LOG_WARN,
                DLT_STRING("NHM: nhm_data_lock_persistence: pclLifecycleSet error."),
                DLT_STRING("Return:"); DLT_INT(pcl_ret));
  }
  else
  {
    retval = TRUE;
  }

  return retval;
}
