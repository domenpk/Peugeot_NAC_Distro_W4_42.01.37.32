/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Ionut.Ieremie@continental-corporation.com
*
* Implementation of persComDbAccess.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date          Author              Reason
* 2016.01.18    Cosmin Cernat       Initially it was thought that if SQLITE_OK it's not returned when executing PRAGMA integrity_check statement the sqlite database is corrupted.
*                                   It was identified later that SQLITE_BUSY is returned when the system is in Vlow and the file system it's not accessible for write operations
*                                   due to the fact that kernel Vlow driver sets access to NAND as RO. SQLITE_BUSY does not indicate that the sqlite database is corrupted.
*                                   To avoid such cases only error code SQLITE_CORRUPT will be considered as relevant for database corruption.
* 2015.07.15    Cosmin Cernat       Check the integrity of a database after it's opened. If the database is corrupted it will be removed and an empty one will be created.
* 2015.06.16    Cosmin Cernat       Call DLT_UNREGISTER_CONTEXT for persComLldbDLTCtx when all sqlite databases are closed
* 2015.04.21    Ionut Ieremie       CSP_WZ#15592: pers_lldb_open - if(false == bForceCreationIfNotPresent) then open the DB in RO mode
* 2014.04.02    Ionut Ieremie       CSP_WZ#8965:  Remove support for itzam/C
* 2014.03.07    Ionut Ieremie       CSP_WZ#9095:  The last completed transaction is lost in case of reset/power cut
* 2014.02.24    Ionut Ieremie       CSP_WZ#8872:  SQLITE_BUSY is returned after 5 seconds of attempts to lock the SQLite db
* 2014.02.22    Ionut Ieremie       CSP_WZ#8795:  Fix for deviations detected with valgrind
* 2014.02.21    Ionut Ieremie       CSP_WZ#8795:  Use log level VERBOSE in case of PERS_COM_ERR_NOT_FOUND
* 2013.12.11    Ionut Ieremie       CSP_WZ#6885:  Optimize Key-Data management  (SQLite instead of Itzam for RCTs)
* 2013.11.07    Ionut Ieremie       CSP_WZ#5747:  Some fixes after review  
* 2013.10.09    Ionut Ieremie       CSP_WZ#5747:  Persistence:Optimize Key-Data management  (SQLite instead of Itzam for local DBs)
* 2013.09.14    Ionut Ieremie       CSP_WZ#4872:  Improvements
*                                                   - synchronization between threads of the same process
*                                                   - number of maximum simultan open handles by a process is no longer limited
* 2013.08.30    Ionut Ieremie        CSP_WZ#5356:  persistency common library uses too much stack size 
* 2013.07.10    Ionut Ieremie        CSP_WZ#4586:  Add instrumentation for debug purposes
* 2013.03.21    Ionut Ieremie        CSP_WZ#3774:  Default error handler causes the termination of the calling process
* 2013.03.21    Ionut Ieremie        CSP_WZ#2798:  Workaround - reading from an emptied itzam db returns error
* 2013.02.05    Ionut Ieremie        CSP_WZ#2220:  Adaptation for open source
* 2013.01.03    Ionut Ieremie        CSP_WZ#2060:  Remove "cursor" interface
* 2012.12.17    Ionut Ieremie        CSP_WZ#2060:  Changes to allow optimized access to DB
* 2012.12.10    Ionut Ieremie        CSP_WZ#2060:  Created
*
**********************************************************************************************************************/

#include <pthread.h>
#include <stdio.h> /*DG C7MR2R-MISRA-C:2004 Rule 20.9-SSW_PersCommon_1003*/
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <libgen.h>
#include <errno.h>
#include <fcntl.h>

#include "persComTypes.h"

#include "sqlite3.h"

#include "persComErrors.h"
#include "persComDataOrg.h"
#include "persComDbAccess.h"
#include "persComRct.h"

#include "pers_low_level_db_access_if.h"

#include "dlt.h"
/* L&T context */
#define LT_HDR                          "[persComLLDB]"
DLT_DECLARE_CONTEXT                      (persComLldbDLTCtx);

/* ---------------------- local definition  ---------------------------- */
/* max number of open handlers per process */
#define PERS_LLDB_NO_OF_STATIC_HANDLES 16
#define PERS_LLDB_MAX_STATIC_HANDLES (PERS_LLDB_NO_OF_STATIC_HANDLES-1)

/* ---------------------- local types  --------------------------------- */
typedef enum {
  dbType_unknown = 0,
  dbType_sql
  /* TODO: Add here IDs for supported DB engines */
} dbType_e;

typedef struct
{
    bool_t              bIsAssigned ;
    sint_t              dbHandler ;
    pers_lldb_purpose_e ePurpose ;
    dbType_e            eDbType ;   /* now only dbType_sql is used (but kept for eventual extension) */
    sqlite3*            pSqlDB;     /* only for eDbType==dbType_sql */
    str_t               dbPathname[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
}lldb_handler_s ;

typedef struct lldb_handles_list_el_s_
{
    lldb_handler_s                   sHandle ;
    struct lldb_handles_list_el_s_ * pNext ;
}lldb_handles_list_el_s ;

typedef struct
{
    lldb_handler_s          asStaticHandles[PERS_LLDB_NO_OF_STATIC_HANDLES] ; /* static area should be enough for most of the processes*/
    lldb_handles_list_el_s* pListHead ; /* for the processes with a large number of threads which use Persistency */
}lldb_handlers_s ;

/* ---------------------- local variables  --------------------------------- */
static const char ListItemsSeparator = '\0';

/* shared by all the threads within a process */
static lldb_handlers_s g_sHandlers = {{{0}}} ;
static pthread_mutex_t g_mutexLldb = PTHREAD_MUTEX_INITIALIZER; /*DG C7MR2R-MISRA-C:2004 Rule 18.4-SSW_PersCommon_1013*/

static uint_t g_uOpenedDbCount = 0 ; /* This variable it's used to identify if the dlt context persComLldbDLTCtx it's needed or not */

/* ---------------------- local macros  --------------------------------- */
#define LLDB_SQL_TABLE_NAME "LocalDB"
#define LLDB_SQL_RESOURCEID_COLUMN_NAME "ResourceID"
#define LLDB_SQL_RESOURCEID_COLUMN_ID 0
#define LLDB_SQL_DATASIZE_COLUMN_NAME "DataSize"
#define LLDB_SQL_DATASIZE_COLUMN_ID 1
#define LLDB_SQL_DATA_COLUMN_NAME "Data"
#define LLDB_SQL_DATA_COLUMN_ID 2
#define LLDB_SQL_STATEMENT_MAX_SIZE 256
#define LLDB_SQL_MAX_BUSY_TIMEOUT_MS 5000 /* milliseconds */

/* ---------------------- local functions  --------------------------------- */
static sint_t   lldb_gen_deleteDataFromRCTorLocalDB( sint_t      dbHandler,      pconststr_t key );
static sint_t   lldb_gen_getKeysListFromRCTorLocalDB(sint_t      dbHandler,      pers_lldb_purpose_e ePurpose,   pstr_t      buffer,  sint_t      iBufSize );

static sint_t   lldb_gen_getKeySizeFromLocalDB( sint_t      dbHandler,      pconststr_t key) ;
static sint_t   lldb_gen_getDataFromLocalDB(    sint_t      dbHandler,      pconststr_t key,     pstr_t      buffer_out,   sint_t  iBufSize );
static sint_t   lldb_gen_setDataInLocalDB(      sint_t      dbHandler,      pconststr_t key,     pconststr_t data,         sint_t  iDataSize );

static sint_t   lldb_gen_getDataFromRCT(    sint_t      dbHandler,      pconststr_t key,     PersistenceConfigurationKey_s*        pConfig);
static sint_t   lldb_gen_setDataInRCT(      sint_t      dbHandler,      pconststr_t key,     PersistenceConfigurationKey_s const * pConfig);

/* ---------------- SQLite specific ---------------------------------------- */
static sint_t lldb_sql_open(       pconststr_t dbPathname, bool_t bReadOnly,      sqlite3**   ppSqlDB) ;
static sint_t lldb_sql_close(      sqlite3*    pSqlDB) ;
static sint_t lldb_sql_updateKey(  sqlite3*    pSqlDB,     pconststr_t key,       const void* data,       sint_t iDataSize) ;
static sint_t lldb_sql_readKey(    sqlite3*    pSqlDB,     pconststr_t key,       void*       buffer_out, sint_t iBufSize) ;
static sint_t lldb_sql_deleteKey(  sqlite3*    pSqlDB,     pconststr_t key) ;
static sint_t lldb_sql_getKeySize( sqlite3*    pSqlDB,     pconststr_t key) ;
static sint_t lldb_sql_getKeysList(sqlite3*    pSqlDB,     bool_t      bOnlySize, pstr_t      buffer,     sint_t iBufSize) ;


/* access to resources shared by the threads within a process */
static bool_t           lldb_handles_Lock(void);
static bool_t           lldb_handles_Unlock(void);
static lldb_handler_s*  lldb_handles_FindInUseHandle(   sint_t          dbHandler) ;
static lldb_handler_s*  lldb_handles_FindAvailableHandle(void) ;
static void             lldb_handles_InitHandle(        lldb_handler_s* psHandle_inout, dbType_e eDbType, pers_lldb_purpose_e ePurpose, pconststr_t dbPathname);
static bool_t           lldb_handles_DeinitHandle(      sint_t          dbHandler);

static bool_t   lldb_help_CheckIfFileExists(      pconststr_t pathname,       bool_t      bIsFolder);
static sint_t   lldb_help_GetDbTypeOfFile(        pconststr_t pathname,       dbType_e*   peDbType_out) ;
static sint_t   lldb_help_GetFolderPath(          pconststr_t pFilePathName,  sint_t      iLenOfFilePathName, pstr_t pFolderPath_out, sint_t iSizeOfFolderPathBuffer) ;
static void     lldb_help_SyncDirForFile(         pconststr_t pFilePathName);

/* functions definition */

static sint_t lldb_gen_getKeysListFromRCTorLocalDB( sint_t dbHandler, pers_lldb_purpose_e ePurpose, pstr_t buffer, sint_t iBufSize )
{
    bool_t          bCanContinue = true ;
    sint_t          iRetVal = 0 ;
    bool_t          bOnlySizeNeeded = (NIL == buffer) ;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING(PersLldbPurpose_RCT == ePurpose ? "RCT" : "DB");
            DLT_STRING("buffer="); DLT_UINT((uint_t)buffer);
            DLT_STRING("size="); DLT_INT(iBufSize); DLT_STRING("...")) ;

    if(dbHandler >= 0)
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iRetVal = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(ePurpose != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                    iRetVal = PERS_COM_FAILURE ;
                }
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
            iRetVal = PERS_COM_FAILURE ;
        }
    }
    else
    {
        bCanContinue = false ;
        iRetVal = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(bCanContinue)
    {
        iRetVal = lldb_sql_getKeysList(pLldbHandler->pSqlDB, bOnlySizeNeeded, buffer, iBufSize) ;
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, iRetVal < 0 ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING(PersLldbPurpose_RCT == ePurpose ? "RCT" : "DB");
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iRetVal); DLT_STRING(">")) ;

    return iRetVal;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/ /*DG C7MR2R-ISQP Metric 11-SSW_PersCommon_1001*/ /*DG C7MR2R-ISQP Metric 1-SSW_PersCommon_1006*/ /*DG C7MR2R-ISQP Metric 6-SSW_PersCommon_1007*/


static sint_t lldb_gen_deleteDataFromRCTorLocalDB( sint_t dbHandler, pconststr_t key ) 
{
    bool_t          bCanContinue = true ;
    sint_t          iBytesDeleted = PERS_COM_FAILURE ;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("handlerDB="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>...")) ;

    if( (dbHandler >= 0) && (NIL != key))
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
            }
            else
            {
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
    }


    if(bCanContinue)
    {
        iBytesDeleted = lldb_sql_deleteKey(pLldbHandler->pSqlDB, key) ;
        /* it seems that SQLite does not sync the directory in which it performs the changes,
         * So, in case of power loss short after update, in the next lifecycle 
         * the rollback file is found => the last completed transaction is lost*/
        lldb_help_SyncDirForFile(pLldbHandler->dbPathname);
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, (iBytesDeleted < 0) && (PERS_COM_ERR_NOT_FOUND != iBytesDeleted) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("handlerDB="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iBytesDeleted); DLT_STRING(">")) ;

    return iBytesDeleted;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

/* return no of bytes written, or negative value in case of error */
static sint_t lldb_gen_setDataInLocalDB(sint_t dbHandler, pconststr_t key, pconststr_t data, sint_t iDataSize)
{
    bool_t          bCanContinue = true ;
    sint_t          iBytesWritten = PERS_COM_FAILURE;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("size<<"); DLT_INT(iDataSize); DLT_STRING(">> ...")) ;

    if((    dbHandler >= 0)
        &&  (NIL != key)
        &&  (NIL != data)
        &&  (iDataSize > 0) )
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iBytesWritten = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(PersLldbPurpose_DB != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                }
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
        iBytesWritten = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(bCanContinue)
    {
        sint_t iErrCode ;

        iErrCode = lldb_sql_updateKey(pLldbHandler->pSqlDB, key, data, iDataSize) ;
        /* it seems that SQLite does not sync the directory in which it performs the changes,
         * So, in case of power loss short after update, in the next lifecycle 
         * the rollback file is found => the last completed transaction is lost*/
        lldb_help_SyncDirForFile(pLldbHandler->dbPathname);


        if(iErrCode >= 0)
        {
            iBytesWritten = iDataSize ;
        }
        else
        {
            bCanContinue = false ;
        }
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, iBytesWritten < 0 ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("size<<"); DLT_INT(iDataSize); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iBytesWritten); DLT_STRING(">")) ;
    
    return iBytesWritten;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

static sint_t lldb_gen_setDataInRCT( sint_t dbHandler, pconststr_t key, PersistenceConfigurationKey_s const * pConfig)
{
    bool_t          bCanContinue = true ;
    sint_t          iBytesWritten = PERS_COM_FAILURE;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>...")) ;

    if(     (dbHandler >= 0)
        &&  (NIL != key)
        &&  (NIL != pConfig) )
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iBytesWritten = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(PersLldbPurpose_RCT != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                }                
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
        iBytesWritten = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(bCanContinue)
    {
        sint_t iErrCode ;

        iErrCode = lldb_sql_updateKey(pLldbHandler->pSqlDB, key, pConfig, sizeof(PersistenceConfigurationKey_s)) ;
        /* it seems that SQLite does not sync the directory in which it performs the changes,
         * So, in case of power loss short after update, in the next lifecycle 
         * the rollback file is found => the last completed transaction is lost*/
        lldb_help_SyncDirForFile(pLldbHandler->dbPathname);


        if(iErrCode >= 0)
        {
            iBytesWritten = sizeof(PersistenceConfigurationKey_s) ;
        }
        else
        {
            bCanContinue = false ;
        }
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, iBytesWritten < 0 ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iBytesWritten); DLT_STRING(">")) ;
    
    return iBytesWritten;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

/* return size of key, or negative value in case of error */
static sint_t lldb_gen_getKeySizeFromLocalDB(sint_t dbHandler, pconststr_t key)
{
    bool_t          bCanContinue = true ;
    sint_t          iSizeOfKey = PERS_COM_FAILURE ;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">> ...")) ;

    if((dbHandler >= 0) && (NIL != key))
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iSizeOfKey = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(PersLldbPurpose_DB != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                }
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
        iSizeOfKey = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(bCanContinue)
    {
        iSizeOfKey = lldb_sql_getKeySize(pLldbHandler->pSqlDB, key) ;
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, (iSizeOfKey < 0) && (PERS_COM_ERR_NOT_FOUND != iSizeOfKey) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iSizeOfKey); DLT_STRING(">")) ;
    
    return iSizeOfKey;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

/* return no of bytes read, or negative value in case of error */
static sint_t lldb_gen_getDataFromLocalDB(sint_t dbHandler, pconststr_t key, pstr_t buffer_out, sint_t iBufSize)
{
    bool_t          bCanContinue = true ;
    sint_t          iBytesRead = PERS_COM_FAILURE ;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);;
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("bufsize=<<"); DLT_INT(iBufSize); DLT_STRING(">> ... ")) ;

    if(     (dbHandler >= 0)
        &&  (NIL != key)
        &&  (NIL != buffer_out)
        &&  (iBufSize > 0) )
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iBytesRead = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(PersLldbPurpose_DB != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                }
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
        iBytesRead = PERS_COM_ERR_INVALID_PARAM ;
    }
    
    if(bCanContinue)
    {
        iBytesRead = lldb_sql_readKey(pLldbHandler->pSqlDB, key, buffer_out, iBufSize) ;
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, (iBytesRead < 0) && (PERS_COM_ERR_NOT_FOUND != iBytesRead) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("bufsize=<<"); DLT_INT(iBufSize); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iBytesRead); DLT_STRING(">")) ;
    
    return iBytesRead;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

static sint_t lldb_gen_getDataFromRCT( sint_t dbHandler, pconststr_t key, PersistenceConfigurationKey_s* pConfig)
{
    bool_t          bCanContinue = true ;
    sint_t          iBytesRead = PERS_COM_FAILURE ;
    lldb_handler_s* pLldbHandler = NIL ;
    bool_t          bLocked = false ;
    str_t           dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">> ...")) ;

    if(     (dbHandler >= 0)
        &&  (NIL != key)
        &&  (NIL != pConfig) )
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(dbHandler) ;
            if(NIL == pLldbHandler)
            {
                bCanContinue = false ;
                iBytesRead = PERS_COM_ERR_INVALID_PARAM ;
            }
            else
            {
                if(PersLldbPurpose_RCT != pLldbHandler->ePurpose)
                {/* this would be very bad */
                    bCanContinue = false ;
                }
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            bCanContinue = false ;
        }
    }
    else
    {
        bCanContinue = false ;
        iBytesRead = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(bCanContinue)
    {
        iBytesRead = lldb_sql_readKey(pLldbHandler->pSqlDB, key, pConfig, sizeof(PersistenceConfigurationKey_s)) ;
    }

    if(bLocked)
    {
        (void)lldb_handles_Unlock() ;
    }

    DLT_LOG(persComLldbDLTCtx, (iBytesRead < 0) && (PERS_COM_ERR_NOT_FOUND != iBytesRead) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("dbHandler="); DLT_INT(dbHandler);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("key=<<"); DLT_STRING(key); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iBytesRead); DLT_STRING(">")) ;
    
    return iBytesRead;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

static bool_t lldb_handles_Lock(void)
{
    bool_t  bEverythingOK = true ;
    sint_t  iErrCode = pthread_mutex_lock(&g_mutexLldb) ;
    if(0 != iErrCode)
    {
        bEverythingOK = false ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("pthread_mutex_lock failed with error=<"); DLT_INT(iErrCode); DLT_STRING(">")) ;
    }

    return bEverythingOK ;
}

static bool_t lldb_handles_Unlock(void)
{
    bool_t  bEverythingOK = true ;
    sint_t  iErrCode = pthread_mutex_unlock (&g_mutexLldb) ;
    if(0 != iErrCode)
    {
        bEverythingOK = false ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("pthread_mutex_unlock failed with error=<"); DLT_INT(iErrCode); DLT_STRING(">")) ;
    }

    return bEverythingOK ;
}

/* it is assumed dbHandler is checked by the caller */
static lldb_handler_s* lldb_handles_FindInUseHandle(sint_t dbHandler)
{
    lldb_handler_s* pHandler = NIL ;
    
    if(dbHandler <= PERS_LLDB_MAX_STATIC_HANDLES)
    {
        if(g_sHandlers.asStaticHandles[dbHandler].bIsAssigned)
        {
            pHandler = &g_sHandlers.asStaticHandles[dbHandler] ;
        }
    }
    else
    {
        lldb_handles_list_el_s* pListElemCurrent = g_sHandlers.pListHead ;
        while(NIL != pListElemCurrent)
        {
            if(dbHandler == pListElemCurrent->sHandle.dbHandler)
            {
                pHandler = &pListElemCurrent->sHandle;             
                break ;
            }
            pListElemCurrent = pListElemCurrent->pNext ;
        }
    }

    DLT_LOG(persComLldbDLTCtx, (NIL==pHandler) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
        DLT_STRING((NIL!=pHandler) ? "Found handler <" : "ERROR can't find handler <"); DLT_INT(dbHandler); DLT_STRING(">");
        DLT_STRING((NIL!=pHandler) ? (dbHandler <= PERS_LLDB_MAX_STATIC_HANDLES ? "in static area" : "in dynamic list") : "")) ;

    return pHandler ;
}

static lldb_handler_s* lldb_handles_FindAvailableHandle(void)
{
    bool_t                  bCanContinue = true ;
    lldb_handler_s*         pHandler = NIL ;
    lldb_handles_list_el_s* psListElemNew = NIL ;
    sint_t                  iIndex = 0 ;

    /* first try to find an available handle in the static area */
    for(iIndex = 0 ; iIndex <= PERS_LLDB_MAX_STATIC_HANDLES ; iIndex++)
    {
        if( ! g_sHandlers.asStaticHandles[iIndex].bIsAssigned)
        {
            /* index setting should be done only once at the initialization of the static array
             * Anyway, doing it here is more consistent  */
            g_sHandlers.asStaticHandles[iIndex].dbHandler = iIndex ;
            pHandler = &g_sHandlers.asStaticHandles[iIndex] ;
            break ;
        }
    }

    if(NIL == pHandler)
    {
        /* no position available in the static array => we have to use the list
         * allocate memory for the new element and process the situation when the list is headless */

        psListElemNew = (lldb_handles_list_el_s*)malloc(sizeof(lldb_handles_list_el_s)) ; /*DG C7MR2R-MISRA-C:2004 Rule 20.4-SSW_PersCommon_1010*/
        if(NIL == psListElemNew)
        {
            bCanContinue = false ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
                DLT_STRING("malloc failed")) ;
        }
        else
        {
            if(NIL == g_sHandlers.pListHead)
            {
                /* the list not yet used/created, so use the new created element as the head */
                g_sHandlers.pListHead = psListElemNew ;
                g_sHandlers.pListHead->pNext = NIL ;
                g_sHandlers.pListHead->sHandle.dbHandler = PERS_LLDB_MAX_STATIC_HANDLES + 1 ;
                /* the rest of the members will be set by lldb_handles_InitHandle */
                pHandler = &psListElemNew->sHandle;
            }
        }
    }

    if((NIL == pHandler) && bCanContinue)
    {
        /* no position available in the static array => we have to use the list
         * the memory for psListElemNew has been allocated and the list has a head
         * The new element has to get the smallest index 
         * Now lets consider the situation when the head of the list has an index higher than (PERS_LLDB_MAX_STATIC_HANDLES + 1)
         * => the list will have a new head !!! */
        if(g_sHandlers.pListHead->sHandle.dbHandler > (PERS_LLDB_MAX_STATIC_HANDLES + 1))
        {
            psListElemNew->pNext = g_sHandlers.pListHead ;
            psListElemNew->sHandle.dbHandler = PERS_LLDB_MAX_STATIC_HANDLES + 1 ;
            /* the rest of the members will be set by lldb_handles_InitHandle */
            g_sHandlers.pListHead = psListElemNew ;
            pHandler = &psListElemNew->sHandle;
        }
    }

    if((NIL == pHandler) && bCanContinue)
    {
        /* no position available in the static array => we have to use the list
         * the memory for psListElemNew has been allocated and the list has a head (with the smallest index)
         * The new element has to get the smallest available index 
         * So will search for the first gap between two consecutive elements of the list and will introduce the new element between */
        lldb_handles_list_el_s* pListElemCurrent1 = g_sHandlers.pListHead ;
        lldb_handles_list_el_s* pListElemCurrent2 = pListElemCurrent1->pNext;
        while(NIL != pListElemCurrent2)
        {
            if(pListElemCurrent2->sHandle.dbHandler - pListElemCurrent1->sHandle.dbHandler > 1)
            {
                /* found a gap => insert the element between and use the index next to pListElemCurrent1's */
                psListElemNew->pNext = pListElemCurrent2 ;
                psListElemNew->sHandle.dbHandler = pListElemCurrent1->sHandle.dbHandler + 1 ;
                pListElemCurrent1->pNext = psListElemNew ;
                pHandler = &psListElemNew->sHandle;
                break ;
            }
            else
            {
                pListElemCurrent1 = pListElemCurrent2 ;
                pListElemCurrent2 = pListElemCurrent2->pNext ;
            }
        }
        if(NIL == pListElemCurrent2)
        {
            /* reached the end of the list => the list will have a new end */
            psListElemNew->pNext = NIL ;
            psListElemNew->sHandle.dbHandler = pListElemCurrent1->sHandle.dbHandler + 1 ;
            pListElemCurrent1->pNext = psListElemNew ;
            pHandler = &psListElemNew->sHandle;
        }        
    }

    DLT_LOG(persComLldbDLTCtx, (NIL==pHandler) ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
        DLT_STRING((NIL!=pHandler) ? "Found availble handler <" : "ERROR can't find available handler <"); 
        DLT_INT((NIL!=pHandler) ? pHandler->dbHandler : (-1)); DLT_STRING(">");
        DLT_STRING((NIL!=pHandler) ? (pHandler->dbHandler <= PERS_LLDB_MAX_STATIC_HANDLES ? "in static area" : "in dynamic list") : "") ) ;

    return pHandler ;
}/*DG C7MR2R-ISQP Metric 6-SSW_PersCommon_1011*/

static void lldb_handles_InitHandle(lldb_handler_s* psHandle_inout, dbType_e eDbType, pers_lldb_purpose_e ePurpose, pconststr_t dbPathname)
{
    psHandle_inout->bIsAssigned = true ;
    psHandle_inout->eDbType = eDbType ;
    psHandle_inout->ePurpose = ePurpose ;
    (void)strncpy(psHandle_inout->dbPathname, dbPathname, sizeof(psHandle_inout->dbPathname)) ;
}

static bool_t lldb_handles_DeinitHandle(sint_t dbHandler)
{
    bool_t bEverythingOK = true ;
    bool_t bHandlerFound = false ;        

    if(dbHandler <= PERS_LLDB_MAX_STATIC_HANDLES)
    {
        bHandlerFound = true ;
        g_sHandlers.asStaticHandles[dbHandler].bIsAssigned = false ;
    }
    else
    {
        /* consider the situation when the handle is the head of the list */
        if(NIL != g_sHandlers.pListHead)
        {
            if(dbHandler == g_sHandlers.pListHead->sHandle.dbHandler)
            {
                lldb_handles_list_el_s* pListElemTemp = NIL ;
                
                bHandlerFound = true ;
                pListElemTemp = g_sHandlers.pListHead ;
                g_sHandlers.pListHead = g_sHandlers.pListHead->pNext ;
                free(pListElemTemp) ; /*DG C7MR2R-MISRA-C:2004 Rule 20.4-SSW_PersCommon_1012*/
            }
        }
        else
        {
            bEverythingOK = false ;
        }
    }

    if(bEverythingOK && ( ! bHandlerFound))
    {
        /* consider the situation when the handle is in the list (but not the head) */
        lldb_handles_list_el_s* pListElemCurrent1 = g_sHandlers.pListHead ;
        lldb_handles_list_el_s* pListElemCurrent2 = pListElemCurrent1->pNext;
        while(NIL != pListElemCurrent2)
        {
            if(dbHandler == pListElemCurrent2->sHandle.dbHandler)
            {
                /* found the handle */
                bHandlerFound = true ;
                pListElemCurrent1->pNext = pListElemCurrent2->pNext ;
                free(pListElemCurrent2) ; /*DG C7MR2R-MISRA-C:2004 Rule 20.4-SSW_PersCommon_1013*/
                break ;
            }
            else
            {
                pListElemCurrent1 = pListElemCurrent2 ;
                pListElemCurrent2 = pListElemCurrent2->pNext ;
            }
        }
        if(NIL == pListElemCurrent2)
        {
            /* reached the end of the list without finding the handle */
            bEverythingOK = false ;
        }   
    }

    DLT_LOG(persComLldbDLTCtx, bEverythingOK ? DLT_LOG_DEBUG : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
        DLT_STRING("dbHandler=<"); DLT_INT(dbHandler); DLT_STRING("> ");
        DLT_STRING(bEverythingOK ? (dbHandler <= PERS_LLDB_MAX_STATIC_HANDLES ? "deinit handler in static area" : "deinit handler in dynamic list") : "ERROR - handler not found") ) ;

    return bEverythingOK ;
}


/**
 * \brief write a key-value pair into database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param dbPathname                    [in] absolute path to DB
 * \param ePurpose                      [in] see pers_lldb_purpose_e
 * \param bForceCreationIfNotPresent    [in] if true, the DB is created if it does not exist
 *
 * \return >=0 for success, negative value otherway (see pers_error_codes.h)
 */
sint_t pers_lldb_open(pconststr_t dbPathname, pers_lldb_purpose_e ePurpose, bool_t bForceCreationIfNotPresent)
{
    sint_t              iRetVal = PERS_COM_FAILURE ;
    bool_t              bCanContinue = true ;
    lldb_handler_s*     pLldbHandler = NIL ;
    bool_t              bLocked = false ;
    bool_t              bDBexists = false ;
    sint_t              iErrCode ;
    dbType_e            eDbType = dbType_unknown ;

    if(lldb_handles_Lock())
    {
        bLocked = true ;

        if(0 == g_uOpenedDbCount)
        {
            /* init DLT */
            DLT_REGISTER_CONTEXT(persComLldbDLTCtx, "lldb", "PersCommonLLDB");
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
                DLT_STRING("register context PersCommonLLDB ContextID=lldb"));
        }
    }
    else
    {
        bCanContinue = false ;
    }

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("<<"); DLT_STRING(dbPathname); DLT_STRING(">>, ");
            ((PersLldbPurpose_RCT == ePurpose) ? DLT_STRING("RCT, ") : DLT_STRING("DB, "));
            ((true == bForceCreationIfNotPresent) ? DLT_STRING("RW, ") : DLT_STRING("RO, "));
            DLT_STRING(" ... ")) ;

    if(bCanContinue)
    {
        /* first check that the file's path is created */
        str_t filepath[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
        sint_t iLenDbPathname = strlen(dbPathname) ;
        if(0 <= lldb_help_GetFolderPath(dbPathname, iLenDbPathname, filepath, sizeof(filepath)))
        {
            /* we have the filepath, let's check if it is created */
            if(false == lldb_help_CheckIfFileExists(filepath, true))
            {
                /* the filepath is not created */
                bCanContinue = false ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                        DLT_STRING(":ERROR <"); DLT_STRING(filepath); DLT_STRING("> not found")) ;
            }
        }
        else
        {
            bCanContinue = false ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                    DLT_STRING(":ERROR <"); DLT_STRING(dbPathname); DLT_STRING("> is invalid pathname")) ;
        }
    }

    if(bCanContinue)
    {
        bDBexists = lldb_help_CheckIfFileExists(dbPathname, false) ;
        if( (! bForceCreationIfNotPresent) && (! bDBexists))
        {
            bCanContinue = false ;
            iRetVal = PERS_COM_ERR_NOT_FOUND ;
        }
    }

    if(bCanContinue)
    {
        if(bDBexists)
        {
            iErrCode = lldb_help_GetDbTypeOfFile(dbPathname, &eDbType) ;
            if( (iErrCode < 0) || (dbType_sql != eDbType) )
            { /* only SQLite supported */
                bCanContinue = false ;
            }
        }
        else
        {
            /* all new DBs are SQL */
            eDbType = dbType_sql ;
        }
    }

    if(bCanContinue)
    {
        pLldbHandler = lldb_handles_FindAvailableHandle() ;
        if(NIL == pLldbHandler)
        {
            bCanContinue = false ;
            iRetVal = PERS_COM_ERR_OUT_OF_MEMORY ;
        }
    }

    if(bCanContinue)
    {
        iErrCode = lldb_sql_open(dbPathname, (false == bForceCreationIfNotPresent) ? true : false, &pLldbHandler->pSqlDB) ;

        if(iErrCode >= 0)
        {
            lldb_handles_InitHandle(pLldbHandler, eDbType, ePurpose, dbPathname) ;
            iRetVal = pLldbHandler->dbHandler;
        }
        else
        {
            /* clean up */            
            iRetVal = PERS_COM_FAILURE ;
            (void)lldb_handles_DeinitHandle(pLldbHandler->dbHandler) ;
        }
    }

    DLT_LOG(persComLldbDLTCtx, iRetVal < 0 ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("<<"); DLT_STRING(dbPathname); DLT_STRING(">>, ");
            ((PersLldbPurpose_RCT == ePurpose) ? DLT_STRING("RCT, ") : DLT_STRING("DB, "));
            ((true == bForceCreationIfNotPresent) ? DLT_STRING("RW, ") : DLT_STRING("RO, "));
            DLT_STRING("retval=<"); DLT_INT(iRetVal); DLT_STRING(">")) ;

    if(bLocked)
    {
        if(iRetVal >= 0)
        {
            /* This variable is decremented when calling pers_lldb_close() */
            g_uOpenedDbCount++;
        }
        else
        {
            if(0 == g_uOpenedDbCount)
            {
                /* There is no sqlite database opened. Unregister the dlt context */
                DLT_UNREGISTER_CONTEXT(persComLldbDLTCtx);
            }
        }

        (void)lldb_handles_Unlock() ;
    }

    return iRetVal ;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/ /*DG C7MR2R-ISQP Metric 6-SSW_PersCommon_1005*/


/**
 * \brief write a key-value pair into database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param handlerDB     [in] handler obtained with pers_lldb_open
 *
 * \return 0 for success, negative value otherway (see pers_error_codes.h)
 */
sint_t pers_lldb_close(sint_t handlerDB)
{
    sint_t              iRetVal = PERS_COM_SUCCESS ;
    lldb_handler_s*     pLldbHandler = NIL ;
    bool_t              bLocked = false ;
    str_t               dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = "invalid path" ;

    DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("handlerDB="); DLT_INT(handlerDB); DLT_STRING("...")) ;

    if(handlerDB >= 0)
    {
        if(lldb_handles_Lock())
        {
            bLocked = true ;
            pLldbHandler = lldb_handles_FindInUseHandle(handlerDB) ;
            if(NIL == pLldbHandler)
            {
                iRetVal = PERS_COM_FAILURE ;
            }
            else
            {
                /* to not use DLT while mutex locked */
                (void)strncpy(dbPathnameTemp, pLldbHandler->dbPathname, sizeof(dbPathnameTemp)) ;
            }
        }
        else
        {
            iRetVal = PERS_COM_FAILURE ;
        }
    }
    else
    {
        iRetVal = PERS_COM_ERR_INVALID_PARAM ;
    }

    if(PERS_COM_SUCCESS == iRetVal)
    {
        sint_t iErrCode ;
        
        iErrCode = lldb_sql_close(pLldbHandler->pSqlDB) ;

        if(iErrCode >= 0)
        {
            if( ! lldb_handles_DeinitHandle(pLldbHandler->dbHandler))
            {
                iRetVal = PERS_COM_FAILURE ;
            }
        }
        else
        {
            iRetVal = PERS_COM_FAILURE ;
        }
    }

    DLT_LOG(persComLldbDLTCtx, iRetVal < 0 ? DLT_LOG_ERROR : DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":");
            DLT_STRING("handlerDB="); DLT_INT(handlerDB);
            DLT_STRING("<<"); DLT_STRING(dbPathnameTemp); DLT_STRING(">>, ");
            DLT_STRING("retval=<"); DLT_INT(iRetVal); DLT_STRING(">")) ;

    if(bLocked)
    {
        if((iRetVal >= 0) && (g_uOpenedDbCount > 0))
        {
            g_uOpenedDbCount--;

            if(0 == g_uOpenedDbCount)
            {
                /* There is no sqlite database opened. Unregister the DLT context */
                DLT_UNREGISTER_CONTEXT(persComLldbDLTCtx);
            }
        }

        (void)lldb_handles_Unlock() ;
    }

    return iRetVal ;
}/*DG C7MR2R-ISQP Metric 10-SSW_PersCommon_0001*/

/**
 * \brief write a key-value pair into database
 * \note : DB type is identified from dbPathname (based on extension)
 * \note : DB is created if it does not exist
 *
 * \param handlerDB     [in] handler obtained with pers_lldb_open
 * \param ePurpose      [in] see pers_lldb_purpose_e
 * \param key           [in] key's name
 * \param data          [in] buffer with key's data
 * \param dataSize      [in] size of key's data
 *
 * \return 0 for success, negative value otherway (see pers_error_codes.h)
 */
sint_t pers_lldb_write_key(sint_t handlerDB, pers_lldb_purpose_e ePurpose, pconststr_t key, pconststr_t data, sint_t dataSize)
{
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB:
        {
            iErrorCode = lldb_gen_setDataInLocalDB(handlerDB, key, data, dataSize) ;
            break ;
        }
        case PersLldbPurpose_RCT:
        {
            iErrorCode = lldb_gen_setDataInRCT(handlerDB, key, (PersistenceConfigurationKey_s const *)data) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}


/**
 * \brief read a key's value from database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param handlerDB         [in] handler obtained with pers_lldb_open
 * \param ePurpose          [in] see pers_lldb_purpose_e
 * \param key               [in] key's name
 * \param dataBuffer_out    [out]buffer where to return the read data
 * \param iBufSize           [in] size of dataBuffer_out
 *
 * \return read size, or negative value in case of error (see pers_error_codes.h)
 */
sint_t pers_lldb_read_key(sint_t handlerDB, pers_lldb_purpose_e ePurpose, pconststr_t key, pstr_t dataBuffer_out, sint_t iBufSize)
{
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB:
        {
            iErrorCode = lldb_gen_getDataFromLocalDB(handlerDB, key, dataBuffer_out, iBufSize) ;
            break ;
        }
        case PersLldbPurpose_RCT:
        {
            /* the cast is safe - see the call from persComRctRead() */            
            iErrorCode = lldb_gen_getDataFromRCT(handlerDB, key, (PersistenceConfigurationKey_s*)dataBuffer_out) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}

/**
 * \brief read a key's value from database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param handlerDB         [in] handler obtained with pers_lldb_open
 * \param ePurpose          [in] see pers_lldb_purpose_e
 * \param key               [in] key's name
 * \return key's size, or negative value in case of error (see pers_error_codes.h)
 */
sint_t pers_lldb_get_key_size(sint_t handlerDB, pers_lldb_purpose_e ePurpose, pconststr_t key)
{
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB:
        {
            iErrorCode = lldb_gen_getKeySizeFromLocalDB(handlerDB, key) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}

/**
 * \brief delete key from database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param handlerDB         [in] handler obtained with pers_lldb_open
 * \param ePurpose          [in] see pers_lldb_purpose_e
 * \param key               [in] key's name
 *
 * \return 0 for success, negative value otherway (see pers_error_codes.h)
 */
sint_t pers_lldb_delete_key(sint_t handlerDB, pers_lldb_purpose_e ePurpose, pconststr_t key)
{
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB:  /* it works for both purposes */
        case PersLldbPurpose_RCT:
        {
            iErrorCode = lldb_gen_deleteDataFromRCTorLocalDB(handlerDB, key) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}


/**
 * \brief Find the buffer's size needed to accomodate the listing of keys' names in database
 * \note : DB type is identified from dbPathname (based on extension)
 *
 * \param handlerDB         [in] handler obtained with pers_lldb_open
 * \param ePurpose          [in] see pers_lldb_purpose_e
 *
 * \return needed size, or negative value in case of error (see pers_error_codes.h)
 */
sint_t pers_lldb_get_size_keys_list(sint_t handlerDB, pers_lldb_purpose_e ePurpose)
{
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB: /* fall through */
        case PersLldbPurpose_RCT:
        {
            iErrorCode = lldb_gen_getKeysListFromRCTorLocalDB(handlerDB, ePurpose, NIL, 0) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}


/**
 * \brief List the keys' names in database
 * \note : DB type is identified from dbPathname (based on extension)
 * \note : keys are separated by '\0'
 *
 * \param handlerDB         [in] handler obtained with pers_lldb_open
 * \param ePurpose          [in] see pers_lldb_purpose_e
 * \param listingBuffer_out [out]buffer where to return the listing
 * \param iBufSize           [in] size of listingBuffer_out
 *
 * \return listing size, or negative value in case of error (see pers_error_codes.h)
 */
 sint_t pers_lldb_get_keys_list(sint_t handlerDB, pers_lldb_purpose_e ePurpose, pstr_t listingBuffer_out, sint_t iBufSize)
 {
    sint_t iErrorCode = PERS_COM_SUCCESS ;

    switch(ePurpose)
    {
        case PersLldbPurpose_DB: /* fall through */
        case PersLldbPurpose_RCT:
        {
            iErrorCode = lldb_gen_getKeysListFromRCTorLocalDB(handlerDB, ePurpose, listingBuffer_out, iBufSize) ;
            break ;
        }
        default:
        {
            iErrorCode = PERS_COM_ERR_INVALID_PARAM ;
            break ;
        }
    }

    return iErrorCode ;
}


/**
 * \brief open an SQLite DB
 *
 * \param dbPathname        [in] absolute path to the DB
 * \param bReadOnly         [in] if true, the DB is open in read only mode
 * \param ppSqlDB           [out]SQLite db handle
 *
 * \return PERS_COM_SUCCESS, or negative value in case of error (see pers_error_codes.h)
 */
static sint_t lldb_sql_open(pconststr_t dbPathname, bool_t bReadOnly, sqlite3** ppSqlDB)
{
    sint_t  iRetVal = PERS_COM_SUCCESS;
    char_t  msg[256]; /* enough for a normal message, any way snprintf is used */
    sint_t  iSqlErr;
    char_t* pErrMsg = NIL; /* in case of error, pErrMsg has to be manually freed with sqlite3_free */
    char_t  sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE];
    bool_t  bCanContinue = true;

    if(false == bReadOnly)
    {
        iSqlErr = sqlite3_open_v2(dbPathname, ppSqlDB, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    }
    else
    {
        iSqlErr = sqlite3_open_v2(dbPathname, ppSqlDB, SQLITE_OPEN_READONLY, NULL);
    }

    if(SQLITE_OK != iSqlErr) 
    {
        bCanContinue = false;
        iRetVal = PERS_COM_FAILURE ;
        (void)snprintf(msg, sizeof(msg), "sqlite3_open_v2(<%s>, %s) failed with  err=(%i): <<%s>>", 
            dbPathname, (true == bReadOnly) ? "RO" : "RW", iSqlErr, sqlite3_errmsg(*ppSqlDB)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        /* according to SQLite's documentation, resources associated with the database connection handle should be released even when open failed */
        iSqlErr = sqlite3_close(*ppSqlDB);
        if(SQLITE_OK != iSqlErr)
        {
            (void)snprintf(msg, sizeof(msg), "sqlite3_close failed with err=(%d)", iSqlErr) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }
    else
    {
        /* sqlite3_busy_timeout() sets a busy handler that sleeps for a specified amount of time when a table is locked. 
         * The handler will sleep multiple times until at least LLDB_SQL_MAX_BUSY_TIMEOUT_MS milliseconds of sleeping have accumulated. 
         * After at least LLDB_SQL_MAX_BUSY_TIMEOUT_MS milliseconds of sleeping, 
         * the handler returns 0 which causes sqlite3_step() to return SQLITE_BUSY or SQLITE_IOERR_BLOCKED. 
         * The return value is not checked because sqlite3_busy_timeout() always returns SQLITE_OK */
        sqlite3_busy_timeout(*ppSqlDB, LLDB_SQL_MAX_BUSY_TIMEOUT_MS);
    }

    if((true == bCanContinue) && (false == bReadOnly))
    {
        /* This integrity_check pragma does an integrity check of the entire database. The integrity_check pragma looks for
         * out-of-order records, missing pages, malformed records, missing index entries, and UNIQUE and NOT
         * NULL constraint errors. If the integrity_check pragma finds problems, strings are returned (as multiple
         * rows with a single column per row) which describe the problems. Pragma integrity_check will return at most
         * N errors before the analysis quits, with N defaulting to 100. If pragma integrity_check finds no errors, a
         * single row with the value 'ok' is returned. */

        (void)snprintf(sqlStatement, sizeof(sqlStatement), "PRAGMA integrity_check");
        iSqlErr = sqlite3_exec(*ppSqlDB, sqlStatement, NIL, NIL, &pErrMsg);

        /* The SQLITE_CORRUPT result code indicates that the database file has been corrupted */
        if (SQLITE_CORRUPT == iSqlErr)
        {
            (void)snprintf(msg, sizeof(msg), "PRAGMA integrity_check for database %s failed with  err=(%i): <<%s>>",
                           dbPathname, iSqlErr, (NIL != pErrMsg) ? pErrMsg : "!! null !!");
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            sqlite3_free(pErrMsg); /* safe even if pErrMsg is NULL */

            iSqlErr = sqlite3_close(*ppSqlDB);

            if(SQLITE_OK != iSqlErr)
            {
                (void)snprintf(msg, sizeof(msg), "sqlite3_close failed with err=(%d)", iSqlErr);
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }

            /* Remove corrupted database */
            if(remove(dbPathname) < 0)
            {
                bCanContinue = false;
                iRetVal = PERS_COM_FAILURE;
                (void)snprintf(msg, sizeof(msg), "Failed to delete corrupted database %s . Error :(%s)", dbPathname, strerror(errno));
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }
            else
            {
                iSqlErr = sqlite3_open_v2(dbPathname, ppSqlDB, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);

                if(SQLITE_OK != iSqlErr)
                {
                    bCanContinue = false;
                    iRetVal = PERS_COM_FAILURE ;
                    (void)snprintf(msg, sizeof(msg), "sqlite3_open_v2(<%s>, %s) failed with  err=(%i): <<%s>>",
                                   dbPathname, "RW", iSqlErr, sqlite3_errmsg(*ppSqlDB)) ;
                    DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));

                    /* according to SQLite's documentation, resources associated with the database connection handle should be released even when open failed */
                    iSqlErr = sqlite3_close(*ppSqlDB);
                    if(SQLITE_OK != iSqlErr)
                    {
                        (void)snprintf(msg, sizeof(msg), "sqlite3_close failed with err=(%d)", iSqlErr) ;
                        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                    }
                }
                else
                {
                    sqlite3_busy_timeout(*ppSqlDB, LLDB_SQL_MAX_BUSY_TIMEOUT_MS);
                }
            }
        }
    }

    if (true == bCanContinue)
    {
        /* create the table if not exist. TODO: how to not check every time ?*/
        (void)snprintf(sqlStatement, sizeof(sqlStatement), "CREATE TABLE IF NOT EXISTS %s (%s TEXT PRIMARY KEY, %s INTEGER, %s BLOB)", 
            LLDB_SQL_TABLE_NAME, LLDB_SQL_RESOURCEID_COLUMN_NAME, LLDB_SQL_DATASIZE_COLUMN_NAME, LLDB_SQL_DATA_COLUMN_NAME);
        iSqlErr = sqlite3_exec(*ppSqlDB, sqlStatement, NIL, NIL, &pErrMsg);
        if(SQLITE_OK != iSqlErr) 
        {
            iRetVal = PERS_COM_FAILURE ;
            (void)snprintf(msg, sizeof(msg), "Can't create table err=(%i): <<%s>>", 
                    iSqlErr, (NIL != pErrMsg) ? pErrMsg : "!! null !!") ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            sqlite3_free(pErrMsg); /* safe even if pErrMsg is NULL */
            iSqlErr = sqlite3_close(*ppSqlDB);
            if(SQLITE_OK != iSqlErr)
            {
                (void)snprintf(msg, sizeof(msg), "sqlite3_close failed with err=(%d)", iSqlErr) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }
        }
    }

    return iRetVal ;
}

static sint_t lldb_sql_close(sqlite3* pSqlDB)
{
    sint_t  iRetVal = PERS_COM_SUCCESS ;
    char_t  msg[256] ; /* enough for a normal message, any way snprintf is used */

    sint_t iSqlErr = sqlite3_close(pSqlDB) ;
    if(SQLITE_OK != iSqlErr)
    {
        iRetVal = PERS_COM_FAILURE ;
        (void)snprintf(msg, sizeof(msg), "sqlite3_close failed with err=(%d)", iSqlErr) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }

    return iRetVal ;
}

static sint_t lldb_sql_readKey(sqlite3* pSqlDB, pconststr_t key, void* buffer_out, sint_t iBufSize)
{
    bool_t          bCanContinue = true ;
    sint_t          iRetVal = PERS_COM_FAILURE ;
    sqlite3_stmt *  pStmt = NIL;
    char_t          sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE] ;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */
    sint_t          iSqlErr = SQLITE_OK ;
    sint_t          iLenSqlStatement ;

    iLenSqlStatement = snprintf(sqlStatement, sizeof(sqlStatement), "SELECT * FROM %s WHERE %s='%s';", 
        LLDB_SQL_TABLE_NAME, LLDB_SQL_RESOURCEID_COLUMN_NAME, key) ;
    if(iLenSqlStatement < sizeof(sqlStatement))
    {/* the actual length of sqlStatement is (iLenSqlStatement+1) because of the ending '\0' */
        iSqlErr = sqlite3_prepare(pSqlDB, sqlStatement, iLenSqlStatement+1, &pStmt, NIL);
        if(SQLITE_OK != iSqlErr)
        {
            bCanContinue = false ;
            (void)snprintf(msg, sizeof(msg), "ERORR sqlite3_prepare failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg (pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }
    else
    {
        bCanContinue = false ;
        iRetVal = PERS_COM_ERR_SIZE_TOO_LARGE ;
    }


    if(bCanContinue)
    {
        iSqlErr = sqlite3_step(pStmt);
        switch(iSqlErr)
        {
            case SQLITE_ROW:
            {
                sint_t iSizeActual = sqlite3_column_bytes(pStmt, LLDB_SQL_DATA_COLUMN_ID);
                sint_t iSizeRecorded = sqlite3_column_int(pStmt, LLDB_SQL_DATASIZE_COLUMN_ID) ;

                if(iSizeActual == iSizeRecorded)
                {
                    if(iSizeActual <= iBufSize)
                    {
                        iRetVal = iSizeActual ;
                        (void)memcpy(buffer_out, sqlite3_column_blob(pStmt, LLDB_SQL_DATA_COLUMN_ID), iSizeActual);
                    }
                    else
                    {
                        bCanContinue = false ;
                        iRetVal = PERS_COM_ERR_BUFFER_TOO_SMALL ;
                        (void)snprintf(msg, sizeof(msg), "ERROR buffer too small <%d> expected <%d>", iBufSize, iSizeActual) ;
                        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                    }
                }
                else
                {
                    /* how did it happen ??? */
                    bCanContinue = false ;
                    (void)snprintf(msg, sizeof(msg), "ERROR iSizeActual=<%d> iSizeRecorded=<%d>", iSizeActual, iSizeRecorded) ;
                    DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                }
                break ;
            }
            case SQLITE_DONE:
            {
                bCanContinue = false ;
                iRetVal = PERS_COM_ERR_NOT_FOUND ;
                (void)snprintf(msg, sizeof(msg), "<<%s>> not found in DB", key) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                break; 
            }
            default:
            {
                bCanContinue = false ;
                (void)snprintf(msg, sizeof(msg), "sqlite3_step failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                break; 
            }
        }
    }    

    iSqlErr = sqlite3_finalize(pStmt) ;
    if(SQLITE_OK != iSqlErr) 
    {
        (void)snprintf(msg, sizeof(msg), "sqlite3_finalize failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }

    return iRetVal ;
}


static sint_t lldb_sql_deleteKey(sqlite3* pSqlDB, pconststr_t key)
{
    bool_t          bCanContinue = true ;
    sqlite3_stmt*   pStmt = NIL;
    char_t          sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE] ;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */
    sint_t          iBytesDeleted = PERS_COM_FAILURE ;
    sint_t          iSqlErr = SQLITE_OK ;

    sint_t          iKeySize = lldb_sql_getKeySize(pSqlDB, key) ;

    if(iKeySize < 0)
    {
        bCanContinue = false ;
        iBytesDeleted = iKeySize ;
        (void)snprintf(msg, sizeof(msg), "lldb_sql_getKeySize(%s) failed", key) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }

    if(bCanContinue)
    {
        /* found key to be deleted - it will be deleted here (SCC) */
        sint_t iLenSqlStatement = snprintf(sqlStatement, sizeof(sqlStatement), "DELETE FROM %s WHERE %s='%s';", 
                LLDB_SQL_TABLE_NAME, LLDB_SQL_RESOURCEID_COLUMN_NAME, key) ;

        if(iLenSqlStatement < sizeof(sqlStatement))
        {/* the actual length of sqlStatement is (iLenSqlStatement+1) because of the ending '\0' */
            iSqlErr = sqlite3_prepare(pSqlDB, sqlStatement, iLenSqlStatement+1, &pStmt, NIL);
            if(SQLITE_OK != iSqlErr)
            {
                bCanContinue = false ;
                (void)snprintf(msg, sizeof(msg), "sqlite3_prepare failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }
        }
        else
        {
            bCanContinue = false ;
            iBytesDeleted = PERS_COM_ERR_SIZE_TOO_LARGE ;
        }

        if(bCanContinue)
        {
            iSqlErr = sqlite3_step(pStmt);
            if(SQLITE_DONE == iSqlErr) 
            {
                iBytesDeleted = iKeySize ;
            }
            else
            {
                bCanContinue = false ;
                (void)snprintf(msg, sizeof(msg), "sqlite3_step failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }            
        }

        iSqlErr = sqlite3_finalize(pStmt) ;
        if(SQLITE_OK != iSqlErr) 
        {
            (void)snprintf(msg, sizeof(msg), "WARNING!!! sqlite3_finalize failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }

    return iBytesDeleted;
}

static sint_t lldb_sql_getKeySize(sqlite3* pSqlDB, pconststr_t key)
{
    bool_t          bCanContinue = true ;
    sint_t          iRetVal = PERS_COM_FAILURE ;
    sqlite3_stmt*   pStmt = NIL;
    char_t          sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE] ;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */
    sint_t          iSqlErr = SQLITE_OK ;
    sint_t          iLenSqlStatement ;

    iLenSqlStatement = snprintf(sqlStatement, sizeof(sqlStatement), "SELECT * FROM %s WHERE %s='%s';", 
            LLDB_SQL_TABLE_NAME, LLDB_SQL_RESOURCEID_COLUMN_NAME, key) ;
    if(iLenSqlStatement < sizeof(sqlStatement))
    {/* the actual length of sqlStatement is (iLenSqlStatement+1) because of the ending '\0' */
        iSqlErr = sqlite3_prepare(pSqlDB, sqlStatement, iLenSqlStatement+1, &pStmt, NIL);
        if(SQLITE_OK != iSqlErr)
        {
            bCanContinue = false ;
            (void)snprintf(msg, sizeof(msg), "sqlite3_prepare failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg (pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }
    else
    {
        bCanContinue = false ;
        iRetVal = PERS_COM_ERR_SIZE_TOO_LARGE ;
    }

    if(bCanContinue)
    {
        iSqlErr = sqlite3_step(pStmt);
        switch(iSqlErr)
        {
            case SQLITE_ROW:
            {
                sint_t iSizeActual = sqlite3_column_bytes(pStmt, LLDB_SQL_DATA_COLUMN_ID);
                sint_t iSizeRecorded = sqlite3_column_int(pStmt, LLDB_SQL_DATASIZE_COLUMN_ID) ;

                if(iSizeActual == iSizeRecorded)
                {
                    iRetVal = iSizeActual ;
                }
                else
                {
                    /* how did it happen ??? */
                    bCanContinue = false ;
                    (void)snprintf(msg, sizeof(msg), "ERROR iSizeActual=<%d> iSizeRecorded=<%d>", iSizeActual, iSizeRecorded) ;
                    DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                }
                break ;
            }
            case SQLITE_DONE:
            {
                bCanContinue = false ;
                iRetVal = PERS_COM_ERR_NOT_FOUND ;
                (void)snprintf(msg, sizeof(msg), "<<%s>> not found in DB", key) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                break; 
            }
            default:
            {
                bCanContinue = false ;
                (void)snprintf(msg, sizeof(msg), "sqlite3_step failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                break; 
            }
        }
    }    

    iSqlErr = sqlite3_finalize(pStmt) ;
    if(SQLITE_OK != iSqlErr) 
    {
        (void)snprintf(msg, sizeof(msg), "sqlite3_finalize failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }

    return iRetVal ;
}

static sint_t lldb_sql_updateKey(sqlite3* pSqlDB, pconststr_t key, const void* data, sint_t iDataSize)
{
    sint_t          iRetVal = PERS_COM_FAILURE ;
    bool_t          bEverythingOK = true ;
    sqlite3_stmt*   pStmt = NIL;
    char_t          sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE] ;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */
    sint_t          iSqlErr = SQLITE_OK ;
    sint_t          iLenSqlStatement ;

    iLenSqlStatement = snprintf(sqlStatement, sizeof(sqlStatement), "INSERT OR REPLACE INTO %s (%s, %s, %s) VALUES('%s', %d, ?);",
            LLDB_SQL_TABLE_NAME, LLDB_SQL_RESOURCEID_COLUMN_NAME, LLDB_SQL_DATASIZE_COLUMN_NAME, LLDB_SQL_DATA_COLUMN_NAME, key, iDataSize) ;

    if(iLenSqlStatement < sizeof(sqlStatement))
    {/* the actual length of sqlStatement is (iLenSqlStatement+1) because of the ending '\0' */
        iSqlErr = sqlite3_prepare(pSqlDB, sqlStatement, iLenSqlStatement+1, &pStmt, NIL);
        if(SQLITE_OK != iSqlErr)
        {
           bEverythingOK = false ;
            (void)snprintf(msg, sizeof(msg), "sqlite3_prepare failed with err=(%i):<<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
        else
        {
            iSqlErr = sqlite3_bind_blob(pStmt, 1, data, iDataSize, SQLITE_STATIC);
            if(SQLITE_OK != iSqlErr)
            {
                bEverythingOK = false ;
                (void)snprintf(msg, sizeof(msg), "sqlite3_bind_blob failed with err=(%i):<<%s>>", iSqlErr, sqlite3_errmsg (pSqlDB)) ;
                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
            }
        }
    }
    else
    {
        bEverythingOK = false ;
        iRetVal = PERS_COM_ERR_SIZE_TOO_LARGE ;
    }

    if(bEverythingOK)
    {
        iSqlErr = sqlite3_step(pStmt);
        if(SQLITE_DONE == iSqlErr)
        {
            iRetVal = iDataSize ;
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(msg, sizeof(msg), "sqlite3_step failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }

    iSqlErr = sqlite3_finalize(pStmt) ;
    if(SQLITE_OK != iSqlErr) 
    {
        (void)snprintf(msg, sizeof(msg), "sqlite3_finalize failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }
    
    if(!bEverythingOK)
    {
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":ERROR :"));
    }
    
    return iRetVal ;
}

static sint_t lldb_sql_getKeysList(sqlite3* pSqlDB, bool_t bOnlySize, pstr_t buffer, sint_t iBufSize)
{
    bool_t          bCanContinue = true ;
    sqlite3_stmt*   pStmt = NIL;
    char_t          sqlStatement[LLDB_SQL_STATEMENT_MAX_SIZE] ;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */
    sint_t          iRetVal = PERS_COM_FAILURE ;
    sint_t          iSqlErr = SQLITE_OK ;
    sint_t          iLenSqlStatement ;

    iLenSqlStatement = snprintf(sqlStatement, sizeof(sqlStatement), "SELECT * FROM %s ;", 
            LLDB_SQL_TABLE_NAME) ;
    if(iLenSqlStatement < sizeof(sqlStatement))
    {/* the actual length of sqlStatement is (iLenSqlStatement+1) because of the ending '\0' */
        iSqlErr = sqlite3_prepare(pSqlDB, sqlStatement, iLenSqlStatement+1, &pStmt, NIL);
        if(SQLITE_OK != iSqlErr)
        {
            bCanContinue = false ;
            (void)snprintf(msg, sizeof(msg), "sqlite3_prepare failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg (pSqlDB)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }
    else
    {
        bCanContinue = false ;
        iRetVal = PERS_COM_ERR_SIZE_TOO_LARGE ;
    }

    if(bCanContinue)
    {
        bool_t  bParseCompleted = false ;
        sint_t  iAvailableSizeInBuf = iBufSize ;
        sint_t  iListSize = 0 ;
        while(bCanContinue && (!bParseCompleted))
        {
            iSqlErr = sqlite3_step(pStmt);
            switch(iSqlErr)
            {
                case SQLITE_ROW:
                {
                    pconststr_t resID = (pconststr_t)sqlite3_column_text(pStmt, LLDB_SQL_RESOURCEID_COLUMN_ID) ;                    
                    sint_t iKeyLen = strlen(resID) ;
                    if(iKeyLen > 0)
                    {
                        if(! bOnlySize)
                        {
                            if((sint_t)(iKeyLen+sizeof(ListItemsSeparator)) <= iAvailableSizeInBuf)
                            {
                                (void)strncpy( buffer, resID, iKeyLen);
                                *(buffer+iKeyLen) = ListItemsSeparator; /*DG C7MR2R-MISRA-C:2004 Rule 17.4-SSW_PersCommon_1004*/
                                buffer += (iKeyLen + sizeof(ListItemsSeparator)) ; /*DG C7MR2R-MISRA-C:2004 Rule 17.4-SSW_PersCommon_1004*/
                                iAvailableSizeInBuf -= (sint_t)(iKeyLen + sizeof(ListItemsSeparator));
                            }
                            else
                            {
                                bCanContinue = false ;
                                iRetVal = PERS_COM_ERR_SIZE_TOO_LARGE ;
                                (void)snprintf(msg, sizeof(msg), "ERORR buffer too small. Needed <%d> available <%d>", iKeyLen, iAvailableSizeInBuf) ;
                                DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                            }
                        }
                        /* Add the length of the key separator to the count */
                        iListSize += (sint_t)(iKeyLen + sizeof(ListItemsSeparator));
                    }  
                    break ;
                }
                case SQLITE_DONE:
                {
                    bParseCompleted = true ;
                    iRetVal = iListSize ;
                    break ;
                }
                default:
                {
                    bCanContinue = false ;
                    (void)snprintf(msg, sizeof(msg), "sqlite3_step failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
                    DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
                    break ;
                }
                
            }
        }
    }

    iSqlErr = sqlite3_finalize(pStmt);
    if(SQLITE_OK != iSqlErr) 
    {
        (void)snprintf(msg, sizeof(msg), "sqlite3_finalize failed with err=(%i): <<%s>>", iSqlErr, sqlite3_errmsg(pSqlDB)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }
    
    return iRetVal;
}


/*
* pFilePathName - absolute pathname
* it is not checked if the file indicated by pFilePathName actually exists
* pFolderPath_out - here it is copied the part of pFilePathName before (and including) the last '/'
* returns no of bytes copied (including ending '\0') into pFolderPath_out, or negative number in case of error
*/
static sint_t lldb_help_GetFolderPath(pconststr_t pFilePathName, sint_t iLenOfFilePathName, pstr_t pFolderPath_out, sint_t iSizeOfFolderPathBuffer)
{
    sint_t iBytesCopied = PERS_COM_FAILURE ;

    /* get the last occurence in '/' */
    char_t* pLastFolderSeparator = strrchr (pFilePathName, '/');
    
    if(NIL != pLastFolderSeparator)
    {
        sint_t iLenOfFolderPath = strlen(pFilePathName) - strlen(pLastFolderSeparator) + 1 ; /* 1 <=> to include the last '/' */
        if(iLenOfFolderPath < iSizeOfFolderPathBuffer) /* '<' because of space needed to accomodate the ending '\0' */
        {
            memcpy(pFolderPath_out, pFilePathName, iLenOfFolderPath) ;
            pFolderPath_out[iLenOfFolderPath] = '\0' ;
            iBytesCopied = iLenOfFolderPath + 1 ;
        }
        else
        {
            iBytesCopied = PERS_COM_ERR_BUFFER_TOO_SMALL ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                        DLT_STRING(": PERS_COM_ERR_BUFFER_TOO_SMALL: "); DLT_INT(iLenOfFolderPath+1) ; DLT_STRING(" vs available "); DLT_INT(iSizeOfFolderPathBuffer));
        }
    }
    else
    {
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                        DLT_STRING(" No occurence of '/' in <<"); DLT_STRING(pFilePathName); DLT_STRING(">>"));
    }

    return iBytesCopied ;
}

/*
* check if file/folder indicated by pathname exist
* if (bIsFolder==true) it is checked the existence of the folder, otherway the existence of the file
* returns 0 if the file/folder exist, a negative value other way
*/
static bool_t lldb_help_CheckIfFileExists(pconststr_t pathname, bool_t bIsFolder)
{
    bool_t  bEverythingOK = true ;
    char_t  msg[256] ; /* enough for a normal message, any way snprintf is used */
    if(NIL == pathname)
    {
        bEverythingOK = false ;
        (void)snprintf(msg, sizeof(msg), "%s: NIL pathname", __FUNCTION__) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(msg));
    }
    else
    {
        if('/' != pathname[0])
        {
            bEverythingOK = false ;
            (void)snprintf(msg, sizeof(msg), "%s: not an absolute path(%s)", __FUNCTION__, pathname) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(msg));
        }
    }

    if(bEverythingOK)
    {
        struct stat sb;

        if (0 == lstat(pathname, &sb))
        {
            /* pathname exist*/
            if(bIsFolder)
            {
                /* check if it is a foler */
                if( ! S_ISDIR(sb.st_mode))
                {
                    /* not a folder */
                    bEverythingOK = false ;
                }
            }
            else
            {
                /* check if it is a file */
                if(S_ISDIR(sb.st_mode))
                {
                    /* it is a folder */
                    bEverythingOK = false ;
                }
            }
        }
        else
        {
            bEverythingOK = false ;
        }
    }

    if(!bEverythingOK)
    {
        (void)snprintf(msg, sizeof(msg), "%s: FAILED for <<%s>>)", __FUNCTION__, (NIL != pathname) ? pathname : "null pathname") ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(msg));
    }

    return bEverythingOK ;
}

/* Get the DB type (itzam or sqlite) of the file indicated by pathname
 * the caller it is responsible to check that the file indicated by pathname already exists */
static sint_t   lldb_help_GetDbTypeOfFile(pconststr_t pathname, dbType_e* peDbType_out)
{
    sint_t          iErrCode = PERS_COM_SUCCESS ;
    const char_t    SQL_MARKER[] = "SQLite format 3" ;
    char_t          readBuf[sizeof(SQL_MARKER)] ;
    sint_t          iBytesRead = 0;
    char_t          msg[256] ; /* enough for a normal message, any way snprintf is used */

    FILE* pFile = fopen(pathname, "rb") ;
    if(NIL != pFile)
    {
        iBytesRead = fread(readBuf, sizeof(readBuf[0]), sizeof(readBuf), pFile) ;
        if(iBytesRead < 0)
        {
            iErrCode = PERS_COM_FAILURE;
            (void)snprintf(msg, sizeof(msg), "fread err=<%d>", iBytesRead) ;
        }
        else
        {
            if(iBytesRead < sizeof(SQL_MARKER))
            {/* less than the minim expected size */
                iErrCode = PERS_COM_FAILURE;
                (void)snprintf(msg, sizeof(msg), "unknown DB type iBytesRead=<%d> -> <%s>", iBytesRead, iBytesRead > 0 ? readBuf : "null") ;
            }
        }
    }
    else
    {
        iErrCode = PERS_COM_ERR_NOT_FOUND ;
        (void)snprintf(msg, sizeof(msg), "fopen(<%s>, rb)", pathname) ;
    }

    if(PERS_COM_SUCCESS == iErrCode)
    {
        if(0 == strncmp(readBuf, SQL_MARKER, sizeof(SQL_MARKER)))
        {
            *peDbType_out = dbType_sql;
        }
        else
        {
            iErrCode = PERS_COM_FAILURE;
            (void)snprintf(msg, sizeof(msg), "unknown DB type <%s> iBytesRead=<%d>", readBuf, iBytesRead) ;
        }
    }

    if(NIL != pFile)
    {
        fclose(pFile) ;
    }

    if(PERS_COM_SUCCESS != iErrCode)
    {
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(":ERROR :"); DLT_STRING(msg));
    }

    return iErrCode ;
}

/* - extracts the path from filepathname
 * - open a file handler to path 
 * - performs an fsync() on the file handler*/
static void lldb_help_SyncDirForFile(pconststr_t pFilePathName)
{
    char_t      filePathName_clone[PERS_ORG_MAX_LENGTH_PATH_FILENAME];
    char_t*     dirpathname = NULL ;
    sint_t      fdDir = -1 ;
    char_t      msg[256] ; /* enough for a normal message, any way snprintf is used */

    snprintf(filePathName_clone, sizeof(filePathName_clone), "%s", pFilePathName);
    dirpathname = dirname(filePathName_clone);

    fdDir = open(dirpathname, O_RDONLY | O_DIRECTORY);
    if(fdDir >= 0)
    {
        if(0 != fsync(fdDir))
        {
            snprintf(msg, sizeof(msg), ":fsync(%d) errno=<%s>", fdDir, strerror(errno)) ;
            DLT_LOG(persComLldbDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
        }
    }
    else
    {
        snprintf(msg, sizeof(msg), ":open(%s) errno=<%s>", dirpathname, strerror(errno)) ;
        DLT_LOG(persComLldbDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(msg));
    }

    if(fdDir >= 0)
    {
        close(fdDir);
    }
}

