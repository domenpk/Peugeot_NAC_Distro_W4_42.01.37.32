/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Authors: Petrica.Manoila@continental-corporation.com
*          Ionut.Ieremie@continental-corporation.com
*
* Implementation of recovery process
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2015-07-11 Cosmin Cernat      Call persComDbOpen() in pas_resDef_deleteAllKeysFromDB() with the second parameter
*                               as true in order to open the sqlite database in RW mode. Change needed when using PCO Version 2.0.1.
* 2014-07-29 Ursula Hartwich    OSRB_Dpk#257: OSRB findings
* 2014.07.18 Ionut Ieremie      CSP_WZ#10330: Reset to default to consider also data inside custom plugins
* 2014.03.13 Ionut Ieremie      OvipRbt#9251: Use only writethrough paths
* 2014.02.07 Ionut Ieremie      CSP_WZ#8463:  Actually restore to factory default is not supported for user type restore
* 2014.02.04 Ionut Ieremie      CSP_WZ#8463:  Adjust some prototypes (parameters are pointer to const)
* 2014.02.01 Ionut Ieremie      CSP_WZ#8463:  Restore to factory default was disabled (by mistake)
* 2013.04.15 Petrica Manoila    CSP_WZ#3424:  Initial version
*
**********************************************************************************************************************/ 

/* ---------------------- include files  --------------------------------- */
#include "persComTypes.h"
#include "string.h"
#include "stdlib.h"
#include <dlt.h>

#include "persComDataOrg.h"
#include "persComDbAccess.h"
#include "persistence_admin_service.h"
#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_database_helper.h"
#include "ssw_pers_admin_common.h"
#include "ssw_pers_admin_service.h"
#include "ssw_pers_admin_custom_plugins.h"


/* ---------- local defines, macros, constants and type definitions ------------ */

#define LT_HDR                                              "RESET TO DEFAULT>>"

#define PAS_RES_DEF_ALL_APPLICATIONS_IDENTIFIER ""

typedef enum pas_resDef_affectedData_e_
{
    pas_resDef_affectedData_one_user = 0,
    pas_resDef_affectedData_all_users,
    pas_resDef_affectedData_all         /* node and all users */
}pas_resDef_affectedData_e ;

typedef struct pas_resDef_resetType_s_
{
    PersASDefaultSource_e           eDefaultSource ;    /* configurable/factory default */
    pas_resDef_affectedData_e       eAffectedData ;
    sint_t                          user_no ;           /* relevant only if eAffectedData=pas_resDef_affectedData_one_user */
    sint_t                          seat_no ;           /* relevant only if eAffectedData=pas_resDef_affectedData_one_user */
}pas_resDef_resetType_s ;

/* ---------------------- local functions ---------------------------------- */

static sint_t pas_resDef_oneApplication(pconststr_t pAppName, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_allApplications(const pas_resDef_resetType_s* psResetType);

static sint_t pas_resDef_sharedOneGroup(pconststr_t pGroupName, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_sharedAllGroups(const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_sharedPublic(const pas_resDef_resetType_s* psResetType);

static sint_t pas_resDef_system(const pas_resDef_resetType_s* psResetType);

static sint_t pas_resDef_installationFolder(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_installationFolderKeys(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_installationFolderKeysRegular(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_installationFolderCustomKeysNode(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_installationFolderCustomOneKeyNode(pconststr_t pResourceID, PersistenceConfigurationKey_s* psKeyConfig);
static sint_t pas_resDef_installationFolderFiles(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType);
static sint_t pas_resDef_installationFolderFilesNode(pconststr_t pFolderPathname);
static sint_t pas_resDef_installationFolderFilesOneUserOneSeat(pconststr_t pFolderPathname, uint_t user_no, uint_t seat_no);
static sint_t pas_resDef_installationFolderFilesOneUserAllSeats(pconststr_t pFolderPathname, uint_t user_no);
static sint_t pas_resDef_installationFolderFilesOneUserNotSeat(pconststr_t pFolderPathname, uint_t user_no);

static sint_t pas_resDef_deleteAllKeysFromDB(pconststr_t dbPathname) ;



/* ----------global variables. initialization of global contexts ------------ */
DLT_IMPORT_CONTEXT(persAdminSvcDLTCtx);


str_t g_msg[256] ;


/* -------------------------------- implementation -------------------------- */


/**
* \brief Allows restore of default values on different level (application, user or complete)
*
* \param type represents the quality of the data to backup: all, application, user
* \param defaultSource source of the default to allow reset
* \param applicationID the application identifier
* \param user_no the user ID
* \param seat_no the seat number (seat 0 to 3)
*
* \return positive value: number of bytes restored; negative value: error code (\ref PAS_RETURNS)
*/
long persadmin_data_restore_to_default( PersASSelectionType_e   type,
                                        PersASDefaultSource_e   defaultSource,
                                        pconststr_t             applicationID,
                                        unsigned int            user_no,
                                        unsigned int            seat_no)
{
    sint_t                  iRetVal = 0 ;
    sint_t                  iBytesDeleted = 0 ;
    pas_resDef_resetType_s  sResetType = {0} ;


    sResetType.eDefaultSource = defaultSource ;
    sResetType.user_no = user_no ;
    sResetType.seat_no = seat_no ;

    snprintf(g_msg, sizeof(g_msg), ": <%d> <%d> <%s> <%X> <%X>", 
        type, defaultSource, (NIL == applicationID) ? "null" : applicationID, user_no, seat_no);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    if(     (NIL == applicationID)
        ||  ( (PersASDefaultSource_Configurable !=  defaultSource) && (PersASSelectionType_User ==  type) )
      )
    {
        iRetVal = PAS_FAILURE_INVALID_PARAMETER;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(": invalid param"));
    }
    else
    {
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(": load custom plugins ..."));
        iRetVal = pas_custPlug_loadPlugins();
    }


    if(iRetVal >= 0)
    {
        switch(type)
        {
            case PersASSelectionType_All:
            {
                sResetType.eAffectedData = pas_resDef_affectedData_all ;
                iRetVal = pas_resDef_system(&sResetType) ;
                
                break;
            }
            case PersASSelectionType_User:
            {
                if(PERSIST_SELECT_ALL_USERS == user_no)
                {
                    sResetType.eAffectedData = pas_resDef_affectedData_all_users ;
                }
                else
                {
                    sResetType.eAffectedData = pas_resDef_affectedData_one_user ;
                }
                if(0 == strcmp(PAS_RES_DEF_ALL_APPLICATIONS_IDENTIFIER, applicationID))
                {
                    iRetVal = pas_resDef_system(&sResetType) ;
                }
                else
                {
                    iRetVal = pas_resDef_oneApplication(applicationID, &sResetType) ;
                }
                
                break ;
            }
            case PersASSelectionType_Application:
            {
                sResetType.eAffectedData = pas_resDef_affectedData_all ;
                iRetVal = pas_resDef_oneApplication(applicationID, &sResetType) ;

                break;
            }
            default:
            {
                iRetVal = PAS_FAILURE_INVALID_PARAMETER ;

                break;
            }
        }
        iBytesDeleted = iRetVal ;
        snprintf(g_msg, sizeof(g_msg), ": ... bytes deleted <%d> ... <%s>", iBytesDeleted, iBytesDeleted >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal >= 0)
    {
        /* the modifications of data inside custom plugins are persisted only after the synchronization is performed */
        iRetVal = pas_custPlug_syncPlugins() ;

        snprintf(g_msg, sizeof(g_msg), ": pas_custPlug_syncPlugins() ... <%s>", iRetVal >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

        (void)pas_custPlug_unloadPlugins() ;
    }

    return iRetVal >= 0 ? iBytesDeleted : iRetVal ;
}


/* local function => do not check for params
 * reset to default the settings for an application  */
static sint_t pas_resDef_oneApplication(pconststr_t pAppName, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;

    snprintf(g_msg, sizeof(g_msg), ": <%s>  ...", pAppName);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", PERS_ORG_LOCAL_APP_WT_PATH, pAppName);

    iRetVal = pas_resDef_installationFolder(pathBuffer, psResetType) ;

    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pAppName, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return iRetVal ;
}


/* local function => do not check for params
 * for each folder in /Data/mnt-wt/, call pas_resDef_oneApplication */
static sint_t pas_resDef_allApplications(const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    sint_t  iErrCode ;
    pstr_t  pListBuffer = NIL ;
    sint_t  iListSize = 0 ;

    snprintf(g_msg, sizeof(g_msg), ": <%d> <%d> <%d> <%d>  ...", 
            psResetType->eDefaultSource, psResetType->eAffectedData, psResetType->user_no, psResetType->seat_no);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    /* get the list of folders in /Data/mnt-wt/ */
    iListSize = persadmin_list_folder__dyn(PERS_ORG_LOCAL_APP_WT_PATH, &pListBuffer, PersadminFilterFolders, false) ;

    if( iListSize > 0 )
    {
        sint_t iOffset = 0 ;
        pstr_t pCurrentFolder = NIL ;
        
        iErrCode = 0 ;
        while( (iErrCode >= 0) && (iOffset < iListSize) )
        {
            pCurrentFolder = (pListBuffer + iOffset) ;
            iErrCode = pas_resDef_oneApplication(pCurrentFolder, psResetType) ;
            iBytesReseted += iErrCode ;

            iOffset += strlen(pCurrentFolder) + 1 ; /* 1 <=> '\0' */
        }
        if(iErrCode < 0)
        {
            iRetVal = iErrCode ;
        }
    }
    else
    {
        if(iListSize < 0)
        {
            iRetVal = iListSize ;
        }
    }


    if(NIL != pListBuffer)
    {
        free(pListBuffer);
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * reset to default the settings for a group  */
static sint_t pas_resDef_sharedOneGroup(pconststr_t pGroupName, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;

    snprintf(g_msg, sizeof(g_msg), ": <%s>  ...", pGroupName);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", PERS_ORG_SHARED_GROUP_WT_PATH, pGroupName);

    iRetVal = pas_resDef_installationFolder(pathBuffer, psResetType) ;


    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pGroupName, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return iRetVal ;
}


/* local function => do not check for params
 * for each folder in /Data/mnt-wt/shared/group, call pas_resDef_oneGroup */
static sint_t pas_resDef_sharedAllGroups(const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    sint_t  iErrCode ;
    pstr_t  pListBuffer = NIL ;
    sint_t  iListSize = 0 ;

    snprintf(g_msg, sizeof(g_msg), ": <%d> <%d> <%d> <%d>  ...", 
            psResetType->eDefaultSource, psResetType->eAffectedData, psResetType->user_no, psResetType->seat_no);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    /* get the list of folders in /Data/mnt-wt/shared/group/ */
    iListSize = persadmin_list_folder__dyn(PERS_ORG_SHARED_GROUP_WT_PATH, &pListBuffer, PersadminFilterFolders, false) ;

    if( (iListSize > 0) && (NIL != pListBuffer) )
    {
        sint_t iOffset = 0 ;
        pstr_t pCurrentFolder = NIL ;
        
        iErrCode = 0 ;
        while( (iErrCode >= 0) && (iOffset < iListSize) )
        {
            pCurrentFolder = (pListBuffer + iOffset) ;
            iErrCode = pas_resDef_sharedOneGroup(pCurrentFolder, psResetType) ;
            iBytesReseted += iErrCode ;

            iOffset += strlen(pCurrentFolder) + 1 ; /* 1 <=> '\0' */
        }
        if(iErrCode < 0)
        {
            iRetVal = iErrCode ;
        }
    }
    else
    {
        if(iListSize < 0)
        {
            iRetVal = iListSize ;
        }
    }


    if(NIL != pListBuffer)
    {
        free(pListBuffer);
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * reset to default shared public data */
static sint_t pas_resDef_sharedPublic(const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;

    snprintf(g_msg, sizeof(g_msg), ": <%s>  ...", PERS_ORG_SHARED_PUBLIC_WT_PATH);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    iRetVal = pas_resDef_installationFolder(PERS_ORG_SHARED_PUBLIC_WT_PATH, psResetType) ;


    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", PERS_ORG_SHARED_PUBLIC_WT_PATH, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return iRetVal ;
}


/* local function => do not check for params
 * reset to default overall data (public, groups and applications) */
static sint_t pas_resDef_system(const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;

    snprintf(g_msg, sizeof(g_msg), ": ...");
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    iRetVal = pas_resDef_sharedPublic(psResetType) ;
    iBytesReseted += iRetVal ;

    if(iRetVal >= 0)
    {
        iRetVal = pas_resDef_sharedAllGroups(psResetType) ;
        iBytesReseted += iRetVal ;
    }

    if(iRetVal >= 0)
    {
        iRetVal = pas_resDef_allApplications(psResetType) ;
        iBytesReseted += iRetVal ;
    }

    snprintf(g_msg, sizeof(g_msg), ": ... <%s>", iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * reset to default overall data inside an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolder(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    sint_t  iErrCode ;
    bool_t  bNothingToDo = false ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;

    snprintf(g_msg, sizeof(g_msg), ": <%s>  ...", pFolderPathname);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    /* first check if the folder is actually an install folder 
     * this means that at least the resource config table should be available */
    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", pFolderPathname, PERS_ORG_RCT_NAME);
    iErrCode = persadmin_check_if_file_exists(pathBuffer, false) ;
    if(iErrCode < 0)
    {
        bNothingToDo = true ;
        snprintf(g_msg, sizeof(g_msg), ": <%s> not found ... <%s> skipped ...", pathBuffer, pFolderPathname);
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(false == bNothingToDo)
    {
        iRetVal = pas_resDef_installationFolderKeys(pFolderPathname, psResetType) ;
        iBytesReseted += iRetVal ;
        if(iRetVal >= 0)
        {
            iRetVal = pas_resDef_installationFolderFiles(pFolderPathname, psResetType) ;
            iBytesReseted += iRetVal ;
        }
    }

    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pFolderPathname, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}

/* local function => do not check for params
 * reset to default data for the key type resources associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderKeys(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
    sint_t  iBytesReseted = 0 ;

    /* first process the data inside the regular databases */
    iRetVal = pas_resDef_installationFolderKeysRegular(pFolderPathname, psResetType) ;

    if(iRetVal >= 0)
    {
        iBytesReseted += iRetVal ;
        /* then process the data inside custom plugins */
        if(pas_resDef_affectedData_all == psResetType->eAffectedData)
        {
            /* for now, only node type custom keys are processed */
            iRetVal = pas_resDef_installationFolderCustomKeysNode(pFolderPathname, psResetType) ;
        }        
    }

    if( (iRetVal >= 0) && (PersASDefaultSource_Factory == psResetType->eDefaultSource) )
    {
        iBytesReseted += iRetVal ;
        /* in case of reset to factory, we have to delete the keys inside configurable default db */
        snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", pFolderPathname, PERS_ORG_LOCAL_CONFIGURABLE_DEFAULT_DB_NAME) ;
        if(0 <= persadmin_check_if_file_exists(pathBuffer, false))
        {
            iRetVal = pas_resDef_deleteAllKeysFromDB(pathBuffer) ;            
            snprintf(g_msg, sizeof(g_msg), ": pas_resDef_deleteAllKeysFromDB(%s) ... <%d> ...%s", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
            DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            iBytesReseted += iRetVal ;
        }
    }

    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pFolderPathname, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}

/* local function => do not check for params
 * reset to default data for the regular (i.e. stored inside data bases) key type resources 
 * associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderKeysRegular(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType)
{
    sint_t                  iRetVal = 0 ;
    sint_t                  iBytesReseted = 0 ;
    str_t                   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
    pconststr_t             regularDBs[] = {PERS_ORG_LOCAL_CACHE_DB_NAME, PERS_ORG_LOCAL_WT_DB_NAME} ;    
    sint_t                  i = 0 ;
    uint_t                  user_no = 0, seat_no = 0 ;
    PersASSelectionType_e   eType = PersASSelectionType_All ;
    
    switch(psResetType->eAffectedData)
    {
        case pas_resDef_affectedData_one_user:
        {
            eType = PersASSelectionType_User ;
            user_no = psResetType->user_no ;
            seat_no = psResetType->seat_no ;
            break ;
        }
        case pas_resDef_affectedData_all_users:
        {
            eType = PersASSelectionType_User ;
            user_no = PERSIST_SELECT_ALL_USERS ;
            seat_no = PERSIST_SELECT_ALL_SEATS ;
            break ;
        }
        case pas_resDef_affectedData_all:
        {
            eType = PersASSelectionType_All ;
            user_no = PERSIST_SELECT_ALL_USERS ;
            seat_no = PERSIST_SELECT_ALL_SEATS ;
            break ;
        }
        default:
        {
            iRetVal = PAS_FAILURE ;
            break ;
        }
    }
    
    for(i = 0 ; (iRetVal >= 0) && (i < sizeof(regularDBs)/sizeof(regularDBs[0])) ; i++)
    {
        snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", pFolderPathname, regularDBs[i]);
        iRetVal = persadmin_delete_keys_by_filter(eType, pathBuffer, user_no, seat_no) ;
        iBytesReseted += iRetVal ;

        snprintf(g_msg, sizeof(g_msg), ": <%s> ...<%d> ... <%s>", pathBuffer, iBytesReseted, iRetVal >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * Search RCT inside pFolderPathname for the resources (key type) that are stored in custom plugins
 * and request deletion of the data for that key  */
static sint_t pas_resDef_installationFolderCustomKeysNode(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = PAS_SUCCESS ;
    sint_t  iBytesReseted = 0 ;
    int     hRCT = -1 ; /* don't forget to close me */
    char*   pListOfResources = NIL ; /* don't forget to free me */
    sint_t  iSizeOfList = 0 ;
    str_t   rctPathname[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
    sint_t  iErrCode ;

    snprintf(g_msg, sizeof(g_msg), ": for <%s> <%08X> <%08X>", pFolderPathname, psResetType->user_no, psResetType->seat_no);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    snprintf(rctPathname, sizeof(rctPathname), "%s/%s", pFolderPathname, PERS_ORG_RCT_NAME);

    /* get the list of reasources in resource config table */
    hRCT = persComRctOpen(rctPathname, false) ;
    if(hRCT >= 0)
    {
        iSizeOfList = persComRctGetSizeResourcesList(hRCT) ;
        if(iSizeOfList > 0)
        {
            pListOfResources = (char*)malloc(iSizeOfList) ;
            if(NIL != pListOfResources)
            {
                iErrCode = persComRctGetResourcesList(hRCT, pListOfResources, iSizeOfList);
                if(iErrCode != iSizeOfList)
                {
                    iRetVal = PAS_FAILURE ;
                }
            }
            else
            {
                iRetVal = PAS_FAILURE_OUT_OF_MEMORY ;
            }
        }
        else
        {
            if(iSizeOfList < 0)
            {
                iRetVal = PAS_FAILURE ;
            }
        }
    }
    else
    {            
        iRetVal = PAS_FAILURE ;
    }        

    if( (iRetVal >= 0) && (iSizeOfList > 0) )
    {
        /* we have the list of resources, so we can process those in custom plugins */
        sint_t  iOffsetInList = 0 ;
        pstr_t  pCurResource = NIL ;
        PersistenceConfigurationKey_s sKeyConfig ;
        while( (iRetVal >= 0) && (iOffsetInList < iSizeOfList) )
        {
            pCurResource = pListOfResources + iOffsetInList ;
            iErrCode = persComRctRead(hRCT, pCurResource, &sKeyConfig) ;
            if(sizeof(sKeyConfig) == iErrCode)
            {
                if(PersistenceStorage_custom == sKeyConfig.storage)
                {
                    iRetVal = pas_resDef_installationFolderCustomOneKeyNode(pCurResource, &sKeyConfig) ;
                    iBytesReseted += iRetVal ;
                }
            }
            else
            {
                iRetVal = PAS_FAILURE ;
            }

            iOffsetInList += (strlen(pCurResource) + 1) ; /* 1 <=> '\0' */
        }
    }

    if(hRCT >= 0)
    {
        persComRctClose(hRCT) ;
    }

    if(NIL != pListOfResources)
    {
        free(pListOfResources);
    }

    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pFolderPathname, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    
    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}

/* local function => do not check for params
 * For a resource, check if the resource is stored inside a custom plugin
 * if so, the node type data for that resource is deleted  */
static sint_t pas_resDef_installationFolderCustomOneKeyNode(pconststr_t pResourceID, PersistenceConfigurationKey_s* psKeyConfig)
{
    sint_t  iRetVal = PAS_SUCCESS ;
    sint_t  iBytesReseted = 0 ;
    sint_t  iErrCode ;

    snprintf(g_msg, sizeof(g_msg), ": for <%s> ...", pResourceID);
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    if(PersistenceResourceType_key == psKeyConfig->type)
    {
        pas_custPlug_keyID_s sKeyIdentifier = {0} ; /* this initialize ldbid, user_no and seat_no with 0 and pAppName with NULL */
        pas_custPlug_plugins_e ePluginID = pas_custPlug_pluginNameToID(psKeyConfig->custom_name);

        sKeyIdentifier.pKeyName = psKeyConfig->customID ;

        iErrCode = pas_custPlug_deleteData(ePluginID, &sKeyIdentifier) ;
        if(iErrCode < 0)
        {            
            switch(iErrCode)
            {
                case PAS_CUST_PLUG_ERR_ACCESS_DENIED: /* fall through */
                case PAS_CUST_PLUG_ERR_UNKNOWN_PLUGIN: /* fall through */
                case PAS_CUST_PLUG_ERR_KEY_ID_FORMAT_NOT_SUPPORTED: /* fall through */
                case PAS_CUST_PLUG_ERR_NO_DATA_FOR_KEY_ID: /* fall through */
                case PAS_CUST_PLUG_ERR_NOT_LOADED: /* fall through */
                {
                    /* these are not critical errors (e.g. it is not allowed to erase data in normal session) */
                    snprintf(g_msg, sizeof(g_msg), ": WARN: pas_custPlug_deleteData(<%s>, <%s>) failed err=<%d>", 
                        psKeyConfig->custom_name, pResourceID, PAS_ERROR_CODE-iErrCode);
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                    break ;
                }
                default:
                {
                    /* unexpected error => can not continue */
                    iRetVal = iErrCode ;
                    snprintf(g_msg, sizeof(g_msg), ": ERROR: pas_custPlug_deleteData(<%s>, <%s>) failed err=<%d> => can not continue", 
                        psKeyConfig->custom_name, pResourceID, PAS_ERROR_CODE-iErrCode);
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                    break ;
                }
            }
        }
        else
        {
            snprintf(g_msg, sizeof(g_msg), ": pas_custPlug_deleteData(<%s>, <%s>) ... OK", psKeyConfig->custom_name, pResourceID);
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            iBytesReseted += iErrCode ;
        }
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * reset to default data for the file type resources associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderFiles(pconststr_t pFolderPathname, const pas_resDef_resetType_s* psResetType)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = {0};

    switch(psResetType->eAffectedData)
    {
        case pas_resDef_affectedData_one_user:
        {
            if(PERSIST_SELECT_ALL_SEATS == psResetType->seat_no)
            {
                iRetVal = pas_resDef_installationFolderFilesOneUserAllSeats(pFolderPathname, psResetType->user_no) ;
                iBytesReseted += iRetVal ;
                if(iRetVal >= 0)
                {
                    iRetVal = pas_resDef_installationFolderFilesOneUserNotSeat(pFolderPathname, psResetType->user_no) ;
                    iBytesReseted += iRetVal ;
                }
            }
            else
            {
                iRetVal = pas_resDef_installationFolderFilesOneUserOneSeat(pFolderPathname, psResetType->user_no, psResetType->seat_no) ;
                iBytesReseted += iRetVal ;
            }
            break ;
        }
        case pas_resDef_affectedData_all_users: /* fall through */
        case pas_resDef_affectedData_all:
        {
            sint_t iUserNo ;

            for(iUserNo = PERSADMIN_MIN_USER_NO ; (iRetVal >= 0) && (iUserNo <= PERSADMIN_MAX_USER_NO) ; iUserNo++)
            {
                iRetVal = pas_resDef_installationFolderFilesOneUserAllSeats(pFolderPathname, iUserNo) ;
                iBytesReseted += iRetVal ;
                if(iRetVal >= 0)
                {
                    iRetVal = pas_resDef_installationFolderFilesOneUserNotSeat(pFolderPathname, iUserNo) ;
                    iBytesReseted += iRetVal ;
                }
            }
            /* specific for pas_resDef_affectedData_all */
            if( (iRetVal >= 0) && (pas_resDef_affectedData_all == psResetType->eAffectedData) )
            {
                iRetVal = pas_resDef_installationFolderFilesNode(pFolderPathname);
                iBytesReseted += iRetVal ;
            }
            break ;
        }
        default:
        {
            iRetVal = PAS_FAILURE ;
            break ;
        }
    }

    if( (iRetVal >= 0) && (PersASDefaultSource_Factory == psResetType->eDefaultSource) )
    {
        /* in case of reset to factory, we have to delete the content of configurable default folder */
        snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", pFolderPathname, PERS_ORG_CONFIG_DEFAULT_DATA_FOLDER_NAME) ;
        if(0 <= persadmin_check_if_file_exists(pathBuffer, true))
        {
            iRetVal =  persadmin_delete_folder_content(pathBuffer);
            snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) ... <%d> ... %s", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
            DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            iBytesReseted += iRetVal ;
        }
    }

    snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pFolderPathname, iRetVal >=0 ? "OK" : "FAILED");
    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* local function => do not check for params
 * reset to default the non-user specific data for the file type resources
 * associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderFilesNode(pconststr_t pFolderPathname)
{
    sint_t  iRetVal = 0 ;
    sint_t  iErrCode ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = {0};

    /* <pFolderPathname>/node */
    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s", 
                pFolderPathname, PERS_ORG_NODE_FOLDER_NAME);
    
    iErrCode = persadmin_check_if_file_exists(pathBuffer, true) ;
    if(iErrCode >= 0)
    {
        iRetVal = persadmin_delete_folder_content(pathBuffer) ;
        snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) ... <%d> ... <%s> ", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        snprintf(g_msg, sizeof(g_msg), ": <%s> not found ... skip it ", pathBuffer);
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal < 0)
    {
        snprintf(g_msg, sizeof(g_msg), ": <%s> ... <%s>", pFolderPathname, iRetVal >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return iRetVal ;
}


/* local function => do not check for params
 * reset to default the user-seat specific data for the file type resources
 * associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderFilesOneUserOneSeat(pconststr_t pFolderPathname, uint_t user_no, uint_t seat_no)
{
    sint_t  iRetVal = 0 ;
    sint_t  iErrCode ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = {0};

    /* <pFolderPathname>/user/<user_no>/seat/<seat_no> */
    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s/%d/%s/%d", 
                pFolderPathname, PERS_ORG_USER_FOLDER_NAME, user_no, PERS_ORG_SEAT_FOLDER_NAME, seat_no);
    
    iErrCode = persadmin_check_if_file_exists(pathBuffer, true) ;
    if(iErrCode >= 0)
    {
        iRetVal = persadmin_delete_folder_content(pathBuffer) ;
        snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) ... <%d> ... <%s> ", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
        DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        snprintf(g_msg, sizeof(g_msg), ": <%s> not found ... skip it ", pathBuffer);
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal < 0)
    {
        snprintf(g_msg, sizeof(g_msg), ": <%s> user=<0x%08X> seat=<0x%08X>", pFolderPathname, user_no, seat_no);
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG , DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return iRetVal ;
}


/* local function => do not check for params
 * reset to default the user specific data for the file type resources
 * associated with an installation folder (public, group or application) */
static sint_t pas_resDef_installationFolderFilesOneUserAllSeats(pconststr_t pFolderPathname, uint_t user_no)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    sint_t  iSeatNo = 0 ;

    for(iSeatNo = PERSADMIN_MIN_SEAT_NO ; (iRetVal >=0) && (iSeatNo <= PERSADMIN_MAX_SEAT_NO) ; iSeatNo++)
    {
        iRetVal = pas_resDef_installationFolderFilesOneUserOneSeat(pFolderPathname, user_no, iSeatNo) ;
        iBytesReseted += iRetVal ;
    }

    if(iRetVal < 0)
    {
        snprintf(g_msg, sizeof(g_msg), ": <%s> user=<0x%08X>", pFolderPathname, user_no);
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}


/* delete the content common to all the seats 
 * erase all from <pFolderPathname>/user/<user_no>/ , except the content of <pFolderPathname>/user/<user_no>/seat/ */
static sint_t pas_resDef_installationFolderFilesOneUserNotSeat(pconststr_t pFolderPathname, uint_t user_no)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesReseted = 0 ;
    str_t   pathBuffer[PERS_ORG_MAX_LENGTH_PATH_FILENAME] = {0};
    pstr_t  pListBuffer = NIL ;
    sint_t  iListSize = 0 ;

    snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s/%d/", 
               pFolderPathname, PERS_ORG_USER_FOLDER_NAME, user_no);

    iListSize = persadmin_list_folder__dyn(pathBuffer, &pListBuffer, PersadminFilterAll, false) ;

    if( (iListSize > 0) && (NIL != pListBuffer) )
    {
        sint_t iOffset = 0 ;
        pstr_t pCurrentFile = NIL ;
        
        while( (iRetVal >= 0) && (iOffset < iListSize) )
        {
            pCurrentFile = (pListBuffer + iOffset) ;
            if(0 != strcmp(PERS_ORG_SEAT_FOLDER_NAME, pCurrentFile))
            {
                snprintf(pathBuffer, sizeof(pathBuffer), "%s/%s/%d/%s", 
                    pFolderPathname, PERS_ORG_USER_FOLDER_NAME, user_no, pCurrentFile);
                if(0 <= persadmin_check_if_file_exists(pathBuffer, true))
                {
                    /* it is a folder */
                    iRetVal = persadmin_delete_folder(pathBuffer) ;
                    iBytesReseted += iRetVal ;
                    snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder(%s) ... <%d> ... <%s> ", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
                    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
                else
                {
                    /* it is a file */
                    iRetVal = persadmin_delete_file(pathBuffer) ;
                    iBytesReseted += iRetVal ;
                    snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_file(%s) ... <%d> ... <%s> ", pathBuffer, iRetVal, iRetVal >=0 ? "OK" : "FAILED");
                    DLT_LOG(persAdminSvcDLTCtx, iRetVal >=0 ? DLT_LOG_DEBUG : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }

            iOffset += strlen(pCurrentFile) + 1 ; /* 1 <=> '\0' */
        }
    }

    if(NIL != pListBuffer)
    {
        free(pListBuffer);
    }

    return (iRetVal >= 0) ? iBytesReseted : iRetVal ;
}

/* it is assume that the file indicated by dbPathname exists (check done by the caller) */
static sint_t pas_resDef_deleteAllKeysFromDB(pconststr_t dbPathname)
{
    sint_t  iRetVal = 0 ;
    sint_t  iBytesDeleted = 0 ;
    sint_t  handleDB = -1 ;
    pstr_t  pListBuffer = NIL ;
    sint_t  iListSize = 0 ;

    handleDB = persComDbOpen(dbPathname, true) ;
    if(handleDB < 0)
    {
        iRetVal = handleDB ;
    }
    else
    {
        iListSize = persComDbGetSizeKeysList(handleDB) ;
        if(iListSize > 0)
        {
            pListBuffer = (pstr_t)malloc(iListSize) ;
            if(NIL != pListBuffer)
            {
                sint_t iErrCode = persComDbGetKeysList(handleDB, pListBuffer, iListSize);
                if(iErrCode != iListSize)
                {
                    iRetVal = PAS_FAILURE ;
                }
            }
            else
            {
                iRetVal = PAS_FAILURE_OUT_OF_MEMORY ;
            }
        }
        else
        {
            if(iListSize < 0)
            {
                iRetVal = iListSize ;
            }
        }
    }
    
    if( (iRetVal >= 0) && (iListSize > 0) )
    {
        sint_t iOffsetInList = 0 ;
        pstr_t pCurrentKey = NIL ;
        sint_t iKeySize = 0 ;
        while( (iOffsetInList < iListSize) && (iRetVal >= 0) )
        {
            pCurrentKey = pListBuffer + iOffsetInList ;
            iKeySize = persComDbGetKeySize(handleDB, pCurrentKey) ;
            if(iKeySize > 0)
            {
                sint_t iErrCode = persComDbDeleteKey(handleDB, pCurrentKey) ;
                if(iErrCode >= 0)
                {
                    iBytesDeleted += iKeySize ;
                }
                else
                {
                    iRetVal = iErrCode ;
                }
            }

            iOffsetInList += strlen(pCurrentKey) + 1 ; /* 1 <=> '\0' */
        }
    }

    if(handleDB >= 0)
    {
        persComDbClose(handleDB) ;
    }

    return (iRetVal >= 0) ? iBytesDeleted : iRetVal ;
}

