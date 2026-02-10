/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Authors: Alin.Liteanu@continental-corporation.com
*          Ionut.Ieremie@continental-corporation.com
*
* Implementation of delete user data process
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014-07-29 uid65835           OSRB_Dpk#257: OSRB findings
* 2014.03.13 uidl9757           OvipRbt#9251: Use only writethrough paths
* 2013.11.12 uidl9757           CSP_WZ#5747:  code cleaning and support for uncontrolledData
* 2012.12.22 uidv2833           CSP_WZ#1280:  Corrected value if directory is missing
* 2012.12.21 uidv2833           CSP_WZ#1280:  Initial version
*
**********************************************************************************************************************/

#include "persComTypes.h"
#include "string.h"
#include "stdio.h"
#include <stdlib.h>
#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_database_helper.h"
#include "ssw_pers_admin_service.h"
#include "persComDataOrg.h"
#include "persistence_admin_service.h"

#include <dlt.h>

#define LT_HDR                          "USRDEL >> "
DLT_IMPORT_CONTEXT                      (persAdminSvcDLTCtx);
static char_t g_msg[512] ; /* 512 bytes should be enough for a message, any way snprintf is used */

/*----------------------    local defines   --------------------------------------- */

/*----------------------    local functions   --------------------------------------- */
static sint_t persadmin_usrdel_priv_DeleteKeyTypeUserDataForFolder(pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder_core(pconststr_t pUserFolderPathname, unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder(pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteUserDataForFolder(pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteUserDataForPublic(unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteUserDataForGroups(unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteUserDataForApplications(unsigned int user_no, unsigned int seat_no) ;
static sint_t persadmin_usrdel_priv_DeleteUserDataForMountPath(unsigned int user_no, unsigned int seat_no) ;

static sint_t persadmin_usrdel_priv_DeleteKeyTypeUserDataForFolder(pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;
    pstr_t dbList[] =
    {
        PERS_ORG_LOCAL_CACHE_DB_NAME,
        PERS_ORG_LOCAL_WT_DB_NAME
    };
    sint_t iIndexInDbList = 0 ;
    str_t  dbPathName[PERSADMIN_MAX_PATH_LENGHT];

    for(iIndexInDbList = 0 ; iIndexInDbList < (sizeof(dbList)/sizeof(dbList[0])); iIndexInDbList++)
    {
        (void)snprintf(dbPathName, sizeof(dbPathName), "%s%s", pFolderPath, dbList[iIndexInDbList]) ;
        if(0 <= persadmin_check_if_file_exists(dbPathName, false))
        {/* db found */
            iBytesDeletedPerStep = persadmin_delete_keys_by_filter(PersASSelectionType_User, dbPathName, user_no, seat_no) ;
            if(iBytesDeletedPerStep >= 0)
            {
                iBytesDeletedTotal += iBytesDeletedPerStep ;
            }
            else
            {
                bEverythingOK = false ;
                iErrCode = iBytesDeletedPerStep ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_keys_by_filter(%s) failed err=%d", dbPathName, iBytesDeletedPerStep) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                break ;
            }
        }
    }

    return bEverythingOK ? iBytesDeletedTotal : iErrCode ;
}

static sint_t persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder_core(pconststr_t pUserFolderPathname, unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;
    str_t  currentFolderPathname[PERSADMIN_MAX_PATH_LENGHT] ;

    if(PERSIST_SELECT_ALL_SEATS == seat_no)
    {
        if(PERSIST_SELECT_ALL_USERS == user_no)
        {/* this is simple - delete the entire content of "user" folder */
            strcpy(currentFolderPathname, pUserFolderPathname) ;
        }
        else
        {
            (void)snprintf(currentFolderPathname, sizeof(currentFolderPathname), "%s/%d/", pUserFolderPathname, user_no);
        }
        iBytesDeletedPerStep = persadmin_delete_folder_content(currentFolderPathname) ;
        
        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) returned=%d", currentFolderPathname, iBytesDeletedPerStep) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

        if(iBytesDeletedPerStep >= 0)
        {
            iBytesDeletedTotal += iBytesDeletedPerStep ;
        }
        else
        {
            bEverythingOK = false ;
            iErrCode = iBytesDeletedPerStep ;
        }
    }
    else
    {
        if(PERSIST_SELECT_ALL_USERS != user_no)
        {
            (void)snprintf(currentFolderPathname, sizeof(currentFolderPathname), "%s/%d/%s/%d/", pUserFolderPathname, user_no, PERS_ORG_SEAT_FOLDER_NAME, seat_no);
            iBytesDeletedPerStep = persadmin_delete_folder_content(currentFolderPathname) ;
            
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) returned=%d", currentFolderPathname, iBytesDeletedPerStep) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

            if(iBytesDeletedPerStep >= 0)
            {
                iBytesDeletedTotal += iBytesDeletedPerStep ;
            }
            else
            {
                bEverythingOK = false ;
                iErrCode = iBytesDeletedPerStep ;
            }
        }
        else
        {
            sint_t iUserNo = 0 ;
            for(iUserNo = PERSADMIN_MIN_USER_NO ; iUserNo <= PERSADMIN_MAX_USER_NO ; iUserNo++)
            {
                (void)snprintf(currentFolderPathname, sizeof(currentFolderPathname), "%s/%d/%s/%d/", pUserFolderPathname, iUserNo, PERS_ORG_SEAT_FOLDER_NAME, seat_no);
                iBytesDeletedPerStep = persadmin_delete_folder_content(currentFolderPathname) ;
                
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_folder_content(%s) returned=%d", currentFolderPathname, iBytesDeletedPerStep) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

                if(iBytesDeletedPerStep >= 0)
                {
                    iBytesDeletedTotal += iBytesDeletedPerStep ;
                }
                else
                {
                    bEverythingOK = false ;
                    iErrCode = iBytesDeletedPerStep ;
                    break ;
                }
            }
        }
    }

    return bEverythingOK ? iBytesDeletedTotal : iErrCode ;
}

static sint_t persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder(pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;
    str_t  regularUserFolderPathname[PERSADMIN_MAX_PATH_LENGHT] ;
    str_t  uncontrolledUserFolderPathname[PERSADMIN_MAX_PATH_LENGHT] ;
    sint_t iIndex = 0 ;
    pstr_t userFolders[]=
    {
        regularUserFolderPathname,
        uncontrolledUserFolderPathname
    };

    (void)snprintf(regularUserFolderPathname, sizeof(regularUserFolderPathname), "%s%s", pFolderPath, PERS_ORG_USER_FOLDER_NAME);
    (void)snprintf(uncontrolledUserFolderPathname, sizeof(uncontrolledUserFolderPathname), "%s%s/%s", pFolderPath, PERS_ORG_UNCONTROLLED_DATA_FOLDER_NAME,PERS_ORG_USER_FOLDER_NAME);

    for(iIndex = 0 ; iIndex < (sizeof(userFolders)/sizeof(userFolders[0])); iIndex++)
    {
        iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder_core(userFolders[iIndex], user_no, seat_no) ;

        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder_core(<%s>, %d, %d) returned=%d", 
                    userFolders[iIndex],user_no, seat_no, iBytesDeletedPerStep) ;
        DLT_LOG(persAdminSvcDLTCtx, ((iBytesDeletedPerStep >= 0) ? DLT_LOG_VERBOSE : DLT_LOG_ERROR), DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

        if(iBytesDeletedPerStep >= 0)
        {
            iBytesDeletedTotal += iBytesDeletedPerStep ;
        }
        else
        {
            bEverythingOK = false ;
            iErrCode = iBytesDeletedPerStep ;
            break ;
        }
    }        

    return bEverythingOK ? iBytesDeletedTotal : iErrCode ;
}

static sint_t persadmin_usrdel_priv_DeleteUserDataForFolder (pconststr_t pFolderPath, unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;

    iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteKeyTypeUserDataForFolder(pFolderPath, user_no, seat_no) ;

    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteKeyTypeUserDataForFolder(<%s>, %d, %d) returned=%d", 
            pFolderPath, user_no, seat_no, iBytesDeletedPerStep) ;
    DLT_LOG(persAdminSvcDLTCtx, (iBytesDeletedPerStep >= 0) ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    if(iBytesDeletedPerStep >= 0)
    {
        iBytesDeletedTotal += iBytesDeletedPerStep ;
    }
    else
    {
        bEverythingOK = false ;
        iErrCode = iBytesDeletedPerStep ;
    }

    if(bEverythingOK)
    {
        iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder(pFolderPath, user_no, seat_no) ;

        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteFileTypeUserDataForFolder(<%s>, %d, %d) returned=%d", 
                pFolderPath, user_no, seat_no, iBytesDeletedPerStep) ;
        DLT_LOG(persAdminSvcDLTCtx, (iBytesDeletedPerStep >= 0) ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

        if(iBytesDeletedPerStep >= 0)
        {
            iBytesDeletedTotal += iBytesDeletedPerStep ;
        }
        else
        {
            bEverythingOK = false ;
            iErrCode = iBytesDeletedPerStep ;
        }
    }
    
    return bEverythingOK ? iBytesDeletedTotal : iErrCode ;
}


static sint_t persadmin_usrdel_priv_DeleteUserDataForPublic(unsigned int user_no, unsigned int seat_no)
{
    sint_t  iRetVal = PAS_FAILURE ;
    bool_t  bEverythingOK = true ;
    pstr_t  pAbsPathPublicFolder = PERS_ORG_SHARED_PUBLIC_WT_PATH_ ;

    if(bEverythingOK)
    {
        iRetVal = persadmin_usrdel_priv_DeleteUserDataForFolder(pAbsPathPublicFolder, user_no, seat_no);
        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForFolder(%s, %d, %d) returned %d", 
                pAbsPathPublicFolder, user_no, seat_no, iRetVal) ;
        DLT_LOG(persAdminSvcDLTCtx, bEverythingOK ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    
    return iRetVal ;
}

static sint_t persadmin_usrdel_priv_DeleteUserDataForGroups(unsigned int user_no, unsigned int seat_no)
{
    sint_t  iRetVal = PAS_FAILURE ;
    bool_t  bEverythingOK = true ;
    pstr_t  pAbsPathGroupsFolder = PERS_ORG_SHARED_GROUP_WT_PATH ;
    str_t   absPathnameCurrentGroupFolder[PERSADMIN_MAX_PATH_LENGHT] ;
    pstr_t  pListOfGroups = NIL ;
    sint_t  iSizeOfListOfGroups = 0 ;

    /* get the list of groups */
    iSizeOfListOfGroups = persadmin_list_folder_get_size(pAbsPathGroupsFolder, PersadminFilterFolders, false) ;
    if(iSizeOfListOfGroups > 0)
    {
        pListOfGroups = (pstr_t)malloc(iSizeOfListOfGroups) ;
        if(NIL != pListOfGroups)
        {
            sint_t iSizeOfListOfGroups_temp = persadmin_list_folder(pAbsPathGroupsFolder, pListOfGroups, iSizeOfListOfGroups, PersadminFilterFolders, false) ;
            if(iSizeOfListOfGroups != iSizeOfListOfGroups_temp)
            {
                /* this would be strange */
                bEverythingOK = false ;
            }
        }
        else
        {
            bEverythingOK = false ;
            iRetVal = PAS_FAILURE_OUT_OF_MEMORY ;
        }
    }
    else
    {
        if(iSizeOfListOfGroups < 0)
        {
            bEverythingOK = false ;
        }
    }


    if(bEverythingOK && (iSizeOfListOfGroups > 0))
    {
        /* so we have some folders */
        sint_t iPosInList = 0 ;
        pstr_t pCurrentGroup = NIL ;
        sint_t iBytesDeleted = 0 ;
        sint_t iBytesDeletedLoop = 0 ;
        while(iPosInList < iSizeOfListOfGroups)
        {
            pCurrentGroup = pListOfGroups + iPosInList ;
            snprintf(absPathnameCurrentGroupFolder, sizeof(absPathnameCurrentGroupFolder), "%s/%s/", pAbsPathGroupsFolder, pCurrentGroup) ;
            iBytesDeletedLoop = persadmin_usrdel_priv_DeleteUserDataForFolder(absPathnameCurrentGroupFolder, user_no, seat_no);
            if(iBytesDeletedLoop >= 0)
            {
                iBytesDeleted += iBytesDeletedLoop ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForFolder(%s, %d, %d) returned %d", 
                        absPathnameCurrentGroupFolder, user_no, seat_no, iBytesDeletedLoop) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
            else
            {
                bEverythingOK = false ;
                iRetVal = iBytesDeletedLoop ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForFolder(%s, %d, %d) returned %d", 
                        absPathnameCurrentGroupFolder, user_no, seat_no, iBytesDeletedLoop) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
            iPosInList += (strlen(pCurrentGroup) + 1) ; /* 1 <=> '\0' */
        }
        if(bEverythingOK)
        {
            iRetVal = iBytesDeleted ;
        }
    }

    if(NIL != pListOfGroups)
    {
        free(pListOfGroups);
    }
    
    return iRetVal ;
}

static sint_t persadmin_usrdel_priv_DeleteUserDataForApplications(unsigned int user_no, unsigned int seat_no)
{
    sint_t  iRetVal = PAS_FAILURE ;
    bool_t  bEverythingOK = true ;
    pstr_t  pAbsPathApplicationsFolder = PERS_ORG_LOCAL_APP_WT_PATH ;
    str_t   absPathnameCurrentApplicationFolder[PERSADMIN_MAX_PATH_LENGHT] ;
    pstr_t  pListOfApplications = NIL ;
    sint_t  iSizeOfListOfApplications = 0 ;

    /* get the list of applications */
    iSizeOfListOfApplications = persadmin_list_folder_get_size(pAbsPathApplicationsFolder, PersadminFilterFolders, false) ;
    if(iSizeOfListOfApplications > 0)
    {
        pListOfApplications = (pstr_t)malloc(iSizeOfListOfApplications) ;
        if(NIL != pListOfApplications)
        {
            sint_t iSizeOfListOfApplications_temp = persadmin_list_folder(pAbsPathApplicationsFolder, pListOfApplications, iSizeOfListOfApplications, PersadminFilterFolders, false) ;
            if(iSizeOfListOfApplications != iSizeOfListOfApplications_temp)
            {
                /* this would be strange */
                bEverythingOK = false ;
            }
        }
        else
        {
            bEverythingOK = false ;
            iRetVal = PAS_FAILURE_OUT_OF_MEMORY ;
        }
    }
    else
    {
        if(iSizeOfListOfApplications < 0)
        {
            bEverythingOK = false ;
        }
    }

    if(bEverythingOK && (iSizeOfListOfApplications > 0))
    {
        /* so we have some folders */
        sint_t iPosInList = 0 ;
        pstr_t pCurrentApplication = NIL ;
        sint_t iBytesDeleted = 0 ;
        sint_t iBytesDeletedLoop = 0 ;
        while(iPosInList < iSizeOfListOfApplications)
        {
            pCurrentApplication = pListOfApplications + iPosInList ;
            if(0 != strcmp(pCurrentApplication, PERS_ORG_SHARED_FOLDER_NAME))
            {/* "shared" folder is not an application folder */
                snprintf(absPathnameCurrentApplicationFolder, sizeof(absPathnameCurrentApplicationFolder), "%s/%s/", pAbsPathApplicationsFolder, pCurrentApplication) ;
                iBytesDeletedLoop = persadmin_usrdel_priv_DeleteUserDataForFolder(absPathnameCurrentApplicationFolder, user_no, seat_no);
                if(iBytesDeletedLoop >= 0)
                {
                    iBytesDeleted += iBytesDeletedLoop ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForFolder(%s, %d, %d) returned %d", 
                            absPathnameCurrentApplicationFolder, user_no, seat_no, iBytesDeletedLoop) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
                else
                {
                    bEverythingOK = false ;
                    iRetVal = iBytesDeletedLoop ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForFolder(%s, %d, %d) returned %d", 
                            absPathnameCurrentApplicationFolder, user_no, seat_no, iBytesDeletedLoop) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            iPosInList += (strlen(pCurrentApplication) + 1) ; /* 1 <=> '\0' */
        }
        if(bEverythingOK)
        {
            iRetVal = iBytesDeleted ;
        }
    }

    if(NIL != pListOfApplications)
    {
        free(pListOfApplications);
    }
    
    return iRetVal ;
}

static sint_t persadmin_usrdel_priv_DeleteUserDataForMountPath(unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;

    iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteUserDataForPublic(user_no, seat_no) ;
    if(iBytesDeletedPerStep >= 0)
    {
        iBytesDeletedTotal += iBytesDeletedPerStep ;
    }
    else
    {
        bEverythingOK = false ;
        iErrCode = iBytesDeletedPerStep ;
    }
    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForPublic(%d, %d) returned %d", 
            user_no, seat_no, iBytesDeletedPerStep) ;
    DLT_LOG(persAdminSvcDLTCtx, bEverythingOK ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    if(bEverythingOK)
    {
        iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteUserDataForGroups(user_no, seat_no) ;
        if(iBytesDeletedPerStep >= 0)
        {
            iBytesDeletedTotal += iBytesDeletedPerStep ;
        }
        else
        {
            bEverythingOK = false ;
            iErrCode = iBytesDeletedPerStep ;
        }
        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForGroups(%d, %d) returned %d", 
                user_no, seat_no, iBytesDeletedPerStep) ;
        DLT_LOG(persAdminSvcDLTCtx, bEverythingOK ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    
    if(bEverythingOK)
    {
        iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteUserDataForApplications(user_no, seat_no) ;
        if(iBytesDeletedPerStep >= 0)
        {
            iBytesDeletedTotal += iBytesDeletedPerStep ;
        }
        else
        {
            bEverythingOK = false ;
            iErrCode = iBytesDeletedPerStep ;
        }
        (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForApplications(%d, %d) returned %d", 
                user_no, seat_no, iBytesDeletedPerStep) ;
        DLT_LOG(persAdminSvcDLTCtx, bEverythingOK ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return bEverythingOK ? iBytesDeletedTotal : iErrCode;
}

/**
 * @brief Delete the user related data from persistency containers
 *
 * @param user_no the user ID
 * @param seat_no the seat number (seat 1 to 4)
 *
 * @return positive value: number of bytes deleted; negative value: error code
 */
long persadmin_user_data_delete (unsigned int user_no, unsigned int seat_no)
{
    sint_t iErrCode = PAS_FAILURE ;
    bool_t bEverythingOK = true;
    sint_t iBytesDeletedTotal = 0 ;
    sint_t iBytesDeletedPerStep = 0 ;

    iBytesDeletedPerStep = persadmin_usrdel_priv_DeleteUserDataForMountPath(user_no, seat_no) ;
    if(iBytesDeletedPerStep >= 0)
    {
        iBytesDeletedTotal += iBytesDeletedPerStep ;
    }
    else
    {
        bEverythingOK = false ;
        iErrCode = iBytesDeletedPerStep ;
    }
    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_usrdel_priv_DeleteUserDataForMountPath(%d, %d) returned %d", 
            user_no, seat_no, iBytesDeletedPerStep) ;
    DLT_LOG(persAdminSvcDLTCtx, bEverythingOK ? DLT_LOG_VERBOSE : DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    return bEverythingOK ? iBytesDeletedTotal : iErrCode ;
}

