/* NRM - NodeResourceManager
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Corneliu Manea <corneliu.manea@continental-corporation.com>
 */

/**
 * SECTION:cgroupsmonitor
 * @title: NodeResourceManager (NRM): cgroups monitoring
 * @short_description: monitors cgroups memory and cpu usage
 *
 * This module starts a group of threads for watching memory allocation and
 * provides functions for getting cpu and memory usage
 */


#include <pthread.h> /* for thread handling */
#include <stdio.h>  /* for printf() */
#include <unistd.h> /* for sleep() function */
#include <fcntl.h>
#include <string.h>
#include <sys/eventfd.h>
#include <dirent.h> /* for dir listing */
#include <stdlib.h>/* for malloc */
#include <glib.h>  /* gtypes        */
#include <dlt.h>
#include "../inc/private/CGroupsMonitor.h"

/**********************************************************************************************************************
 *
 *  D E F I N E S
 *
**********************************************************************************************************************/
#define HDR                     "CGroupsMonitor: "
#define CGROUPS_MEMORY_PATH     "/sys/fs/cgroup/memory/"
#define CGROUPS_CPU_PATH        "/sys/fs/cgroup/cpu/"
#define MAX_FILENAME_SIZE 256
#define MAX_BUFF_SIZE     128
#define ERROR_HANDLE   (-1)
/*********************************************************************************************************************
 *
 * G L O B A L   V A R I A B L E S
 *
**********************************************************************************************************************/
static guint32 g_MemSoftLimitPercent = MEM_SOFT_LIMIT_PERCENT;
static guint32 g_MemHardLimitPercent = MEM_HARD_LIMIT_PERCENT;

/**********************************************************************************************************************
 *
 * L O C A L   F U N C T I O N   D E C L A R A T I O N S
 *
**********************************************************************************************************************/
static void* cgm_cgroup_memory_usage_thread(void *lpParam);
static void* cgm_node_memory_usage_thread(void *lpParam);
static gboolean cgm_start_monitor_cgroup_memory_usage( const gchar * strCGroupName );
static gboolean cgm_start_monitor_node_memory_usage( void );
static void cgm_watch_for_mem_threshold(const gchar * strCGroupName );
static gboolean cgm_get_group_memory_usage( const gchar * strCGroupName, uint64_t *puMemoryUsage );
static gboolean cgm_get_group_memory_limit( const gchar * strCGroupName, uint64_t *puMemoryLimit );
static void cgm_start_monitor_cgroups_in_folder (const gchar * strDirName);

/**********************************************************************************************************************
 *
 * F U N C T I O N   D E F I N I T I O N S
 *
**********************************************************************************************************************/

/**********************************************************************************************************************
 *
 * Starts cgroups monitor for entire node and for oip folder
 *
 *
 * @return:                  TRUE:  Successful start
 *                           FALSE: Failed start
 *
 **********************************************************************************************************************/

gboolean cgm_start_cgroups_monitor( void )
{
  gboolean bRet = TRUE;
  gchar strFileName[MAX_FILENAME_SIZE];
  DLT_LOG(NrmiCtx,
              DLT_LOG_INFO,
              DLT_STRING("NRM: StartCGroupsMonitor: using soft percent threshold: ");DLT_UINT32(g_MemSoftLimitPercent);
              DLT_STRING(" hard percent threshold: ");DLT_UINT32(g_MemHardLimitPercent));

  bRet = cgm_start_monitor_node_memory_usage();
   /* copy CGROUPS_MEMORY_PATH without trailing '/' */
  (void)snprintf( strFileName, MAX_FILENAME_SIZE, "%.*s", strlen(CGROUPS_MEMORY_PATH)-1, CGROUPS_MEMORY_PATH );
  cgm_start_monitor_cgroups_in_folder( strFileName );

  return bRet;
}

/**********************************************************************************************************************
 *
 * Gets memory status for a cgroup
 *
 * @param strCGroupName:    group name or null for entire node
 * @param pCurrentUsage:    out: group usage in percent
 * @param pMemoryStatus:    out: memory status
 *
 * @return:                  NrmErrorStatus_e: error status
 *
 *
 **********************************************************************************************************************/
NrmErrorStatus_e cgm_get_group_memory_status( const gchar * strCGroupName, guint32 * pCurrentUsage, NrmMemStatus_e* pMemoryStatus )
{
  NrmErrorStatus_e eErrorStatus = NrmErrorStatus_Ok;

  uint64_t lMemoryLimitInBytes = 0;
  uint64_t lMemoryUsageInBytes = 0;

  if( (NULL == pMemoryStatus) || (NULL == pCurrentUsage) )
  {
    eErrorStatus = NrmErrorStatus_Error;
  }
  else
  {
    if( FALSE == cgm_get_group_memory_limit(strCGroupName, &lMemoryLimitInBytes) )
    {
      eErrorStatus = NrmErrorStatus_UnknownCgroup;
    }
    else
    {
      if( FALSE == cgm_get_group_memory_usage( strCGroupName, &lMemoryUsageInBytes) )
      {
        eErrorStatus = NrmErrorStatus_UnknownCgroup;
      }
      else
      {
        *pCurrentUsage = (guint)((lMemoryUsageInBytes*100)/lMemoryLimitInBytes);
        eErrorStatus = NrmErrorStatus_Ok;
      }
    }

    if( NrmErrorStatus_Ok == eErrorStatus  )
    {
      if( *pCurrentUsage >= g_MemHardLimitPercent )
      {
        *pMemoryStatus = NrmMemStatus_Hard;
      }
      else if( *pCurrentUsage >= g_MemSoftLimitPercent )
      {
        *pMemoryStatus = NrmMemStatus_Soft;
      }
      else
      {
        *pMemoryStatus = NrmMemStatus_Normal;
      }
    }
  }
  return eErrorStatus;
}

/**********************************************************************************************************************
 *
 * Gets ProcessorUsage for a cgroup
 *
 * @param strCGroupName:    group name or null for entire node
 * @param pUserTime:        out: user time
 * @param pSystemTime:      out: system time
 *
 * @return:                  NrmErrorStatus_e: error status
 *
 *
 **********************************************************************************************************************/

NrmErrorStatus_e cgm_get_group_processor_usage( const gchar * strCGroupName, uint64_t *pUserTime, uint64_t *pSystemTime)
{
  NrmErrorStatus_e eErrorStatus = NrmErrorStatus_Ok;
  gchar strFileName[MAX_FILENAME_SIZE];
  gchar strBuff[MAX_BUFF_SIZE] = {0};
  gchar strLog[ MAX_LOG_SIZE ];
  int nFileDescriptor = ERROR_HANDLE;
  const gchar * strLocalGroupName = (NULL != strCGroupName) ? strCGroupName : "";

  if( (NULL == pUserTime) || (NULL == pSystemTime) )
  {
    eErrorStatus = NrmErrorStatus_Error;
    nrm_log_str( "GetGroupProcessorUsage: NULL parameters not allowed", HDR, DLT_LOG_INFO );
  }
  else
  {
    (void)sprintf( strFileName, "%s%s/cpuacct.stat", CGROUPS_CPU_PATH,  strLocalGroupName );
    nFileDescriptor = open( strFileName,  O_RDONLY );
    if( ERROR_HANDLE == nFileDescriptor )
    {
      (void)snprintf( strLog, MAX_LOG_SIZE,  "failed to open file: %s", strFileName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
    }
    else
    {
      if( ERROR_HANDLE == read(nFileDescriptor, strBuff, sizeof(strBuff) ) )
      {
        (void)snprintf( strLog, MAX_LOG_SIZE, "failed to read from file: %s", strFileName );
        nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
        eErrorStatus = NrmErrorStatus_UnknownCgroup;
      }
      else
      {
        if( 2 == sscanf( strBuff, "user %lld\nsystem %lld", pUserTime, pSystemTime ) )
        {
          eErrorStatus = NrmErrorStatus_Ok;
        }
        else
        {
          (void)snprintf(strLog, MAX_LOG_SIZE, "failed to read integers from file: %s", strFileName );
          nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
        }
      }
      (void)close( nFileDescriptor );
    }
  }
  return eErrorStatus;
}

/**********************************************************************************************************************
 *
 * Starts a thread for monitoring  memory usage under a cgroup
 *
 * @param strCGroupName:    group name or null for entire node
 * @return:                 TRUE: thread created ok
 *
 *
 **********************************************************************************************************************/
static gboolean cgm_start_monitor_cgroup_memory_usage( const gchar * strCGroupName )
{
  pthread_t hThread = 0;
  gboolean bRet = FALSE;
  gchar * pTempStr = NULL;

  if( NULL == strCGroupName )
  {
    nrm_log_str( "StartMonitorCGroupMemoryUsg: NULL group name not allowed ", HDR, DLT_LOG_ERROR );
  }
  else
  {
    pTempStr = (gchar *) malloc( strlen(strCGroupName) + 1 );/* alloc this global in order to have the data in thread */
  }

  if( NULL != pTempStr)
  {
    gchar strLog[ MAX_LOG_SIZE ];
    (void)strcpy( pTempStr, strCGroupName );

    if( 0 != pthread_create(&hThread, NULL, &cgm_cgroup_memory_usage_thread, pTempStr) )
    {
      (void)snprintf(strLog, MAX_LOG_SIZE, "Failed to create thread for memory monitor (%s)", strCGroupName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );

      free( pTempStr );
      bRet = (gboolean)FALSE;
    }
    else
    {
      (void)snprintf(strLog, MAX_LOG_SIZE, "Successful thread creation for memory monitor (%s) ", strCGroupName);
      nrm_log_str( strLog, HDR, DLT_LOG_INFO );

      bRet = TRUE;
    }
  }
  return bRet;
}

/**********************************************************************************************************************
 *
 * Starts a thread for monitoring  entire node
 *
 * @return:                 TRUE: thread created ok
 *
 *
 **********************************************************************************************************************/
static gboolean cgm_start_monitor_node_memory_usage( void )
{
  pthread_t hThread = 0;
  gboolean bRet = TRUE;

  if( 0 != pthread_create(&hThread, NULL, &cgm_node_memory_usage_thread, NULL) )
  {
    nrm_log_str( "Failed to create thread for processor monitor", HDR, DLT_LOG_ERROR );
    bRet = (gboolean)FALSE;
  }
  return bRet;
}

/**********************************************************************************************************************
 *
 * callback function called on thread for memory monitor, it frees the pointer parameter
 *
 * @param lpParam:          pointer to pre-allocated group name (for data consistency).  cannot be NULL and it is freed here
 * @return:                 0
 *
 *
 **********************************************************************************************************************/
static void* cgm_cgroup_memory_usage_thread(void *lpParam)
{
  cgm_watch_for_mem_threshold( (const gchar *)lpParam );
  if( NULL != lpParam )/* check anyway */
  {
    free( lpParam );
  }
  return 0;
}

/**********************************************************************************************************************
 *
 * callback function called on thread for node memory monitor
 *
 * @param lpParam:          pointer NULL
 * @return:                 0
 *
 *
 **********************************************************************************************************************/

static void* cgm_node_memory_usage_thread(void *lpParam)
{
  cgm_watch_for_mem_threshold( NULL );
  return 0;
}

/**********************************************************************************************************************
 *
 * Gets MemoryUsage for a cgroup or NULL for entire node
 *
 * @param strCGroupName:    group name
 * @param puMemoryUsage:    out: memory usage read from memory.usage_in_bytes file
 * @return:                 TRUE: successful read
 *
 *
 **********************************************************************************************************************/
static gboolean cgm_get_group_memory_usage( const gchar * strCGroupName, uint64_t *puMemoryUsage )
{
  gchar strFileName[MAX_FILENAME_SIZE];
  gchar strBuff[MAX_BUFF_SIZE] = {0};
  gboolean bRet = FALSE;
  int nFileDescriptor = ERROR_HANDLE;
  gchar strLog[ MAX_LOG_SIZE ];

  const gchar * strLocalGroupName = (NULL != strCGroupName) ? strCGroupName : "";

  if( NULL != puMemoryUsage )
  {
    (void)sprintf( strFileName, "%s%s/memory.usage_in_bytes", CGROUPS_MEMORY_PATH,  strLocalGroupName );
    nFileDescriptor = open( strFileName,  O_RDONLY );
    if( ERROR_HANDLE == nFileDescriptor )
    {
      (void)snprintf(strLog, MAX_LOG_SIZE, "failed to open file: %s", strFileName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
    }
    else
    {
      if( ERROR_HANDLE == read(nFileDescriptor, strBuff, sizeof(strBuff) ) )
      {
        (void)snprintf(strLog, MAX_LOG_SIZE,  "failed to read from file: %s", strFileName );
        nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
      }
      else
      {
        if( 1 == sscanf( strBuff, "%lld", puMemoryUsage ) )
        {
          bRet = TRUE;
        }
        else
        {
          (void)snprintf(strLog, MAX_LOG_SIZE, "failed to read integer from file: %s", strFileName );
          nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
        }
      }
      (void)close( nFileDescriptor );
    }
  }
  return bRet;
}


/**********************************************************************************************************************
 *
 * Gets MemoryLimit for a cgroup or NULL for entire node
 *
 * @param strCGroupName:    group name
 * @param puMemoryUsage:    out: memory usage read from memory.limit_in_bytes file
 * @return:                 TRUE: successful read
 *
 *
 **********************************************************************************************************************/

static gboolean cgm_get_group_memory_limit( const gchar * strCGroupName, uint64_t *puMemoryLimit )
{
  gchar strFileName[MAX_FILENAME_SIZE];
  gchar strBuff[MAX_BUFF_SIZE] = {0};
  gboolean bRet = FALSE;
  int nFileDescriptor = ERROR_HANDLE;
  gchar strLog[ MAX_LOG_SIZE ];

  const gchar * strLocalGroupName = (NULL != strCGroupName) ? strCGroupName : "";

  if( NULL != puMemoryLimit )
  {
    (void)sprintf( strFileName, "%s%s/memory.limit_in_bytes", CGROUPS_MEMORY_PATH,  strLocalGroupName );
    nFileDescriptor = open( strFileName,  O_RDONLY );
    if( ERROR_HANDLE == nFileDescriptor )
    {
      (void)snprintf(strLog, MAX_LOG_SIZE, "failed to open file: %s", strFileName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
    }
    else
    {
      if( ERROR_HANDLE == read(nFileDescriptor, strBuff, sizeof(strBuff) ) )
      {
        (void)snprintf(strLog, MAX_LOG_SIZE, "failed to read from file: %s", strFileName );
        nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
      }
      else
      {
        if( 1 == sscanf( strBuff, "%lld", puMemoryLimit ) )
        {
          bRet = TRUE;
        }
        else
        {
          (void)snprintf(strLog, MAX_LOG_SIZE, "failed to read integer from file: %s", strFileName );
          nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
        }
      }
      (void)close( nFileDescriptor );
    }
  }
  return bRet;
}

/**********************************************************************************************************************
 *
 * loop for threshold monitoring
 *
 * @param strCGroupName:    group name

 * @return:                 void
 *
 *
 **********************************************************************************************************************/
static void cgm_watch_for_mem_threshold( const gchar * strCGroupName )
{
  gchar strFileName[MAX_FILENAME_SIZE];
  gchar strBuff[MAX_BUFF_SIZE] = {0};
  uint64_t lMemoryLimitInBytes = 0;
  uint64_t lSoftThresholdInBytes = 0;
  uint64_t lHardThresholdInBytes = 0;
  int nFileDescriptor = ERROR_HANDLE;
  int nEfd = ERROR_HANDLE;
  gboolean bOk = TRUE;
  const gchar * strLocalGroupName = (NULL != strCGroupName) ? strCGroupName : "";
  NrmMemStatus_e ePreviousMemoryStatus = NrmMemStatus_Normal;
  gchar strLog[ MAX_LOG_SIZE ];

  /* read max memory for group */
  bOk = cgm_get_group_memory_limit( strCGroupName, &lMemoryLimitInBytes );
  if( TRUE == bOk )
  {
    lSoftThresholdInBytes = (unsigned long long int)( g_MemSoftLimitPercent * ((long double)lMemoryLimitInBytes/100.0f) );
    lHardThresholdInBytes = (unsigned long long int)( g_MemHardLimitPercent * ((long double)lMemoryLimitInBytes/100.0f) );

    (void)snprintf(strLog, MAX_LOG_SIZE, "MaxMemory for: %s is %llu. Soft threshold %llu hard threshold %llu"
        , strLocalGroupName, (long long unsigned)lMemoryLimitInBytes, (long long unsigned)lSoftThresholdInBytes, (long long unsigned)lHardThresholdInBytes );
    nrm_log_str( strLog, HDR, DLT_LOG_INFO );
  }

  if( TRUE == bOk )
  {
    /* open memory usage */
    (void)sprintf( strFileName, "%s%s/memory.usage_in_bytes", CGROUPS_MEMORY_PATH, strLocalGroupName );

    nFileDescriptor = open( strFileName,  O_RDONLY );
    if( ERROR_HANDLE == nFileDescriptor )
    {
      (void)snprintf(strLog, MAX_LOG_SIZE, "failed to open file: %s", strFileName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
      bOk = (gboolean)FALSE;
    }
    else
    {
      /* create event handle */
      nEfd = eventfd(0, 0);
      if( ERROR_HANDLE == nEfd )
      {
        nrm_log_str( "failed to open event fd", HDR, DLT_LOG_ERROR );
        bOk = (gboolean)FALSE;
      }
    }
  }

  if( TRUE == bOk )
  {
    /* open control file */
    int control_file = 0;
    (void)sprintf( strFileName, "%s%s/cgroup.event_control", CGROUPS_MEMORY_PATH, strLocalGroupName );

    control_file = open( strFileName, O_WRONLY );
    if( ERROR_HANDLE == control_file )
    {
      (void)snprintf(strLog, MAX_LOG_SIZE,  "failed to open file: %s", strFileName );
      nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
      bOk = (gboolean)FALSE;
    }
    else
    {
      /* write for softlimit */
      (void)sprintf( strBuff, "%d %d %llu"
          , nEfd, nFileDescriptor,  (long long unsigned)lSoftThresholdInBytes
      );
      if( ERROR_HANDLE == write( control_file, strBuff, strlen(strBuff) ) )
      {
        (void)snprintf(strLog, MAX_LOG_SIZE,  "failed to write in SoftThr file: %s", strFileName );
        nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
        bOk = (gboolean)FALSE;
      }
      /* write again for hardlimit */
      if( TRUE == bOk )
      {
        (void)sprintf( strBuff, "\n%d %d %llu"
            , nEfd, nFileDescriptor,  (long long unsigned)lHardThresholdInBytes
        );
        if( ERROR_HANDLE == write( control_file, strBuff, strlen(strBuff) ) )
        {
          (void)snprintf(strLog, MAX_LOG_SIZE,  "failed to write HardThr in file: %s", strFileName );
          nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
          bOk = (gboolean)FALSE;
        }
      }
      (void)close( control_file );
    }
  }
  while( (FALSE == nrm_is_monitoring_done()) && (TRUE == bOk) )
  {
    uint64_t uRead = 0;
    guint nCurrentUsage = 0;

    nrm_log_str( "start waiting for Memory", HDR, DLT_LOG_DEBUG );
    if ( 0 < read(nEfd, &uRead, sizeof(uRead) ) )
    {

      NrmMemStatus_e eMemoryStatus = NrmMemStatus_Normal;
      NrmErrorStatus_e eErrorStatus = NrmErrorStatus_Ok;
      (void)snprintf(strLog, MAX_LOG_SIZE, "There was a Memory request %s", strLocalGroupName );
      nrm_log_str( strLog, HDR, DLT_LOG_INFO );

      eErrorStatus = cgm_get_group_memory_status( strLocalGroupName, &nCurrentUsage, &eMemoryStatus );

      (void)snprintf(strLog, MAX_LOG_SIZE, "Memory status %d usage %u", eMemoryStatus, (unsigned int)nCurrentUsage );
      nrm_log_str( strLog, HDR, DLT_LOG_INFO );


      if( (NrmErrorStatus_Ok == eErrorStatus) && (ePreviousMemoryStatus != eMemoryStatus) )
      {
        if( NULL == strCGroupName )
        {
          (void)nrm_send_node_usage_signal( eMemoryStatus );
        }
        else
        {
          (void)nrm_send_cgroup_memory_usage_signal( strCGroupName, eMemoryStatus );
        }
        ePreviousMemoryStatus = eMemoryStatus;
      }
      else if( NrmErrorStatus_Ok != eErrorStatus )
      {
        (void)snprintf( strLog, MAX_LOG_SIZE, "GetGroupMemoryStatus for %s error %d", strLocalGroupName, eErrorStatus );
        nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
      }
      else
      {
        /* do nothings: same status */
      }

    }
    else
    {
      bOk = (gboolean)FALSE;
      nrm_log_str( "Read failed", HDR, DLT_LOG_ERROR );
    }
  }
  if( ERROR_HANDLE != nEfd  )
  {
    (void)close( nEfd );
  }
  if( ERROR_HANDLE != nFileDescriptor  )
  {
    (void)close( nFileDescriptor );
  }
}

/**********************************************************************************************************************
 *
 * lists a folder with cgroups and starts monitoring for the cgrooups found
 *
 * @param strCGroupName:    strDirName
 * @return:                 void
 *
 *
 **********************************************************************************************************************/
static void cgm_start_monitor_cgroups_in_folder (const gchar * strDirName )
{
  DIR * d = NULL;
  gboolean bDone = FALSE;
  gchar strLog[ MAX_LOG_SIZE ];
  /* Open the directory specified by "dir_name". */
  d = opendir (strDirName);

  /* Check it was opened. */
  if ( NULL == d )
  {
    (void)snprintf(strLog, MAX_LOG_SIZE, "NRM: Cannot open folder '%s'", strDirName );
    nrm_log_str( strLog, HDR, DLT_LOG_ERROR );
    bDone = TRUE;
  }
  else
  {
      (void)snprintf(strLog, MAX_LOG_SIZE, "NRM: Start reading folder '%s'", strDirName );
      nrm_log_str( strLog, HDR, DLT_LOG_INFO );
  }
  while ( FALSE == bDone )
  {
    struct dirent * entry;
    const gchar * strDname;

    /* "Readdir" gets subsequent entries from "d". */
    entry = readdir (d);
    if ( NULL == entry)
    {
      /* There are no more entries in this directory, so break
               out of the while loop. */
      bDone = TRUE;
    }
    if( FALSE == bDone )
    {
      gboolean bEntryOK = FALSE;
      strDname = entry->d_name;
      /* See if "entry" is a subdirectory of "d". */
      if ( 0 != (entry->d_type & (unsigned char)DT_DIR) )
      {
        bEntryOK = TRUE;
        /* Check that the directory is not "d" or d's parent. */
        if ( (0 == strcmp (strDname, "..")) )
        {
          bEntryOK = (gboolean)FALSE;
        }
        if(0 == strcmp (strDname, "."))
        {
          bEntryOK = (gboolean)FALSE;
        }
      }
      if( TRUE == bEntryOK )
      {
        gchar path[PATH_MAX] = {0};
        guint nStart = strlen(CGROUPS_MEMORY_PATH);

        (void)snprintf (path, PATH_MAX,"%s/%s", strDirName, strDname);
        nrm_log_str( path, HDR, DLT_LOG_DEBUG );

        (void)cgm_start_monitor_cgroup_memory_usage( &path[ nStart ] );
        /* Recursively call "StartMonitorCGroupsInFolder" with the new path. */
        cgm_start_monitor_cgroups_in_folder (path);
      }
    }
  }
  /* After going through all the entries, close the directory. */
  if ( NULL != d )
  {
      (void)closedir ( d );
  }
}

/**********************************************************************************************************************
 *
 * set memory hardlimit threshold
 *
 * @param hardlim:    limit in percents
 * @return:           true if value is valid
 *
 *
 **********************************************************************************************************************/
gboolean cgm_mem_set_hard_limit(const guint32 hardlim)
{
    gboolean retVal = FALSE;

    /*check for valid percent*/
    if( (hardlim > 0U) && (hardlim <= 100U) )
    {
        g_MemHardLimitPercent = hardlim;
        retVal = TRUE;
    }

    return retVal;
}

/**********************************************************************************************************************
 *
 * set memory softlimit threshold
 *
 * @param hardlim:    limit in percents
 * @return:           true if value is valid
 *
 *
 **********************************************************************************************************************/
gboolean cgm_mem_set_soft_limit(const guint32 softlim)
{
    gboolean retVal = FALSE;

    /*check for valid percent*/
    if( (softlim > 0U) && (softlim <= 100U) )
    {
        g_MemSoftLimitPercent = softlim;
        retVal = TRUE;
    }

    return retVal;
}
