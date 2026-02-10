/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Liviu.Ciocanta@continental-corporation.com
*
* Implementation of import process
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014.02.04 uidl9757           CSP_WZ#8463:  Adapt to new backup approach
* 2013.12.05 uidl9757           CSP_WZ#5263:  Fix some lately observed issues
* 2012.11.15 uidn3504           CSP_WZ#1280:  Initial version
*
**********************************************************************************************************************/ 

#include <dirent.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>
#include <dlt.h>
#include <stdlib.h>

#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_common.h"
#include "ssw_pers_admin_service.h"
#include "persistence_admin_service.h"
#include "persComDataOrg.h"


#define USER_ALL    PERSIST_SELECT_ALL_USERS
#define SEAT_ALL    PERSIST_SELECT_ALL_SEATS
#define MAX_PATH    (PERS_ORG_MAX_LENGTH_PATH_FILENAME + 1)
#define MAX_APP_NO  256

#define LT_HDR ">>IMPORT"
static char_t g_msg[512] ;

DLT_IMPORT_CONTEXT(persAdminSvcDLTCtx);

static long pas_import_type_application(pconststr_t src_folder, pconststr_t tmp_backup) ;

/**
 * \brief Allow the import of data from specified folder to the system respecting different level (application, user or complete)
 *
 * \param type represent the quality of the data to backup: all, application, user
 * \param src_folder name of the source folder of the data
 *
 * \return positive value: number of bytes imported; negative value: error code
 */
long persadmin_data_folder_import(PersASSelectionType_e type, pconststr_t src_folder)
{
    long result = 0 ;
    char  srcFolder[PERSADMIN_MAX_PATH_LENGHT] ={0} ;
    char* pTmpBackupFile = IMPORT_TMP_FOLDER "/backup.tar.gz" ;
    sint_t  iErrCode ;    
    int lenSrcFolder = strlen(src_folder) ;

    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO,
                    DLT_STRING("->persadmin_data_folder_import : type = "), DLT_INT(type),
                    DLT_STRING(" , src_folder = "), DLT_STRING(src_folder));

    /* if src_folder does not end with '/' */
    if('/' == *(src_folder+lenSrcFolder))
    {
        snprintf(srcFolder, sizeof(srcFolder), "%s", src_folder) ;
    }
    else
    {
        snprintf(srcFolder, sizeof(srcFolder), "%s/", src_folder) ;
    }

    /* persadmin_data_backup_recovery expects a compressed file, so let's create it in the temp folder */
    iErrCode = persadmin_create_folder(IMPORT_TMP_FOLDER) ;
    if(iErrCode >= 0)
    {
        iErrCode = persadmin_compress(pTmpBackupFile, srcFolder) ;
        snprintf(g_msg, sizeof(g_msg), "persadmin_compress(<%s>, <%s>) returned <%d>", pTmpBackupFile, srcFolder, iErrCode) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR) ; DLT_STRING(__FUNCTION__); DLT_STRING(g_msg)) ;
        if(iErrCode < 0)
        {
            result = PAS_FAILURE;
        }
    }
    else
    {
        result = iErrCode ;
    }

    if(0 == result)
    {
        switch (type)
        {
            case PersASSelectionType_Application:
            {
                result = pas_import_type_application(srcFolder, pTmpBackupFile) ;
                break;
            }
            case PersASSelectionType_All:/* fall-through */
            case PersASSelectionType_User:
            {
                snprintf(g_msg, sizeof(g_msg), "persadmin_data_backup_recovery(%s)...", 
                        PersASSelectionType_All == type ? "All" : "User") ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR) ; DLT_STRING(__FUNCTION__); DLT_STRING(g_msg)) ;
                result = persadmin_data_backup_recovery(type, pTmpBackupFile, "", USER_ALL, SEAT_ALL);
                snprintf(g_msg, sizeof(g_msg), "persadmin_data_backup_recovery(%s)...returned <%ld>",
                        PersASSelectionType_All == type ? "All" : "User", result) ;                
                break;
            }
            default:
            {
                result = PAS_FAILURE;
                break;
            }
        }
    }

    /* delete the temporary data */
    persadmin_delete_folder(IMPORT_TMP_FOLDER);
    
    return result;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


static long pas_import_type_application(pconststr_t src_folder, pconststr_t tmp_backup)
{
    /* get the list of applications from src_folder
     * then each application is individually imported(recovered) from tmp_backup */
    long result = 0 ;
    pstr_t pBufAppsList = NIL ;
    
    int appListSize = persadmin_list_application_folders_get_size(src_folder);
    if(appListSize > 0)
    {
        pBufAppsList = (pstr_t)malloc(appListSize);/*DG C8MR2R-MISRA-C:2004 Rule 20.4-SSW_Administrator_0002*/
        if(NIL != pBufAppsList)
        {
            sint_t iErrCode = persadmin_list_application_folders(src_folder, pBufAppsList, appListSize) ;
            if(iErrCode < 0)
            {
                result = iErrCode ;
            }
        }
        else
        {
            result = PAS_FAILURE_OUT_OF_MEMORY;
        }
    }
    else
    {
        if(appListSize < 0)
        {
            result = appListSize ;
        }
    }

    if((0 == result) && (appListSize > 0))
    {
        int iCurSize = 0 ;
        int iTotalSize = 0;
        char * pCurApp = pBufAppsList;

        while ((*pCurApp != '\0') && (iCurSize >=0))
        {            
            snprintf(g_msg, sizeof(g_msg), "persadmin_data_backup_recovery(%s)...", pCurApp) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR) ; DLT_STRING(__FUNCTION__); DLT_STRING(g_msg)) ;
            iCurSize = persadmin_data_backup_recovery(PersASSelectionType_Application, tmp_backup, pCurApp, USER_ALL, SEAT_ALL);
            iTotalSize += iCurSize;
            pCurApp += strlen(pCurApp) + 1; /* 1 <=> '\0' */
            snprintf(g_msg, sizeof(g_msg), "persadmin_data_backup_recovery(%s)...returned <%d>", pCurApp, iCurSize) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR) ; DLT_STRING(__FUNCTION__); DLT_STRING(g_msg)) ;
        }
        /* add last result */
        if(iCurSize >= 0)
        {
            result = iTotalSize ;
        }
    }

    if(NIL != pBufAppsList)
    {
        free(pBufAppsList) ;
    }

    return result ;
}
