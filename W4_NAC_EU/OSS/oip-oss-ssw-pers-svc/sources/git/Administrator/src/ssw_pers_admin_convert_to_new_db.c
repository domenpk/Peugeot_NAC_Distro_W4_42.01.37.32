/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Ionut.Ieremie@continental-corporation.com
*
* Implementation of persadmin_convert_to_new_db functionality
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014-07-29 uid65835           OSRB_Dpk#257: OSRB findings
* 2014.05.27 uidu0250			OvipRbt#14411: Moved WDOG re-triggering to glib loop
* 2013.12.11 uidl9757           CSP_WZ#6885:  The RCTs also have to be converted
* 2013.11.04 uidl9757           CSP_WZ#1280:  Created
*
**********************************************************************************************************************/ 

/* ---------------------- include files  --------------------------------- */
#include "persComTypes.h"
#include "stdio.h" /*DG C8MR2R-MISRA-C:2004 Rule 20.9-SSW_Administrator_0007*/
#include "string.h"
#include "stdlib.h"
#include <stddef.h>
#include <unistd.h>
#include <sys/file.h>
#include "fcntl.h"
#include <errno.h>
#include <sys/stat.h>
#include <dlt.h>


#include "ssw_pers_admin_service.h"

#include "persComErrors.h"
#include "persComDataOrg.h"
#include "persComDbAccess.h"
#include "persComRct.h"

#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_common.h"
#include "persistence_admin_service.h"

#define LT_HDR "CONV>>"
DLT_IMPORT_CONTEXT(persAdminSvcDLTCtx);

/******************************************************************************************************
********************************   Local defines  *****************************************************
******************************************************************************************************/


/******************************************************************************************************
********************************   Local macros  ******************************************************
******************************************************************************************************/


/******************************************************************************************************
********************************   Local structures and enums  ****************************************
******************************************************************************************************/


/******************************************************************************************************
********************************   Local functions  ***************************************************
******************************************************************************************************/

static sint_t pas_conv_applications_all(void) ;
static sint_t pas_conv_groups_all(void) ;
static sint_t pas_conv_public(void) ;
static sint_t pas_conv_for_all_subfolders(char_t* folderPathname) ;
static sint_t pas_conv_for_folder(char_t* folderPathname) ;
static sint_t pas_conv_for_db(char_t* dbPathname) ;
static sint_t pas_conv_for_rct(char_t* rctPathname) ;
static sint_t pas_conv_for_db_copy_keys(sint_t dbHandleDest, sint_t dbHandleSrc) ;
static sint_t pas_conv_for_rct_copy_keys(sint_t rctHandleDest, sint_t rctHandleSrc) ;


/**
 * @brief Allows smooth transition to new DB format
 *
 * @param none
 *
 * @return positive value: number of converted DBs; negative value: error code
 */
long persadmin_convert_to_new_db(void)
{
    sint_t iNoOfConvertedDB = 0 ;

    sint_t iNoOfConvertedDBforPublic = pas_conv_public() ;

    if(iNoOfConvertedDBforPublic >= 0)
    {
        iNoOfConvertedDB += iNoOfConvertedDBforPublic ;
    }
    else
    {
        iNoOfConvertedDB = PAS_FAILURE ;
    }

    if(iNoOfConvertedDB >= 0)
    {
        sint_t iNoOfConvertedDBforGroups = pas_conv_groups_all();

        if(iNoOfConvertedDBforGroups >= 0)
        {
            iNoOfConvertedDB += iNoOfConvertedDBforGroups ;
        }
        else
        {
            iNoOfConvertedDB = PAS_FAILURE ;
        }
    }

    if(iNoOfConvertedDB >= 0)
    {
        sint_t iNoOfConvertedDBforApplications = pas_conv_applications_all();

        if(iNoOfConvertedDBforApplications >= 0)
        {
            iNoOfConvertedDB += iNoOfConvertedDBforApplications ;
        }
        else
        {
            iNoOfConvertedDB = PAS_FAILURE ;
        }
    }

    return iNoOfConvertedDB ;
}


static sint_t pas_conv_public(void)
{
    sint_t iNoOfConvertedDB = 0 ;
    
    iNoOfConvertedDB = pas_conv_for_folder(PERS_ORG_SHARED_PUBLIC_WT_PATH) ;

    return iNoOfConvertedDB ;
}

static sint_t pas_conv_groups_all(void)
{
    sint_t iNoOfConvertedDB = pas_conv_for_all_subfolders(PERS_ORG_SHARED_GROUP_WT_PATH_) ;

    return iNoOfConvertedDB ;
}

static sint_t pas_conv_applications_all()
{
    sint_t iNoOfConvertedDB = pas_conv_for_all_subfolders(PERS_ORG_LOCAL_APP_WT_PATH_) ;

    return iNoOfConvertedDB ;
}

static sint_t pas_conv_for_all_subfolders(char_t* folderPathname)
{
    sint_t      iNoOfConvertedDB = 0 ;
    sint_t      iReturnValue = PAS_SUCCESS;
    char_t*     pListBuf = NIL ;
    sint_t      iListSize = 0 ;

    if(0 <= persadmin_check_if_file_exists(folderPathname, true))
    {
        /* folderPathname exists */
        iListSize = persadmin_list_folder_get_size(folderPathname, PersadminFilterFolders, false) ;
        if(iListSize > 0)
        {
            pListBuf = (char_t*)malloc(iListSize) ;
            if(NIL != pListBuf)
            {
                sint_t iListSizeTemp = persadmin_list_folder(folderPathname, pListBuf, iListSize, PersadminFilterFolders, false) ;
                if(iListSizeTemp != iListSize)
                {
                    iReturnValue = PAS_FAILURE ;
                }
            }
            else
            {
                iReturnValue = PAS_FAILURE_OUT_OF_MEMORY ;
            }
        }
        else
        {
            if(iListSize < 0)
            {
                /* error */
                iReturnValue = iListSize ;
            }
        }
    }

    if((PAS_SUCCESS == iReturnValue) && (iListSize > 0))
    {
        /* we have a non-empty list of subfolders =>
           for each subfolder convert the DBs to new format */
        char_t      subfolderPathname[PERSADMIN_MAX_PATH_LENGHT] ;
        sint_t      iCurPosInList = 0 ;
        char_t*     pCurSubfolderName = pListBuf ;
        sint_t      iNoOfConvertedDBforFolder ;
        while((PAS_SUCCESS == iReturnValue) && (iCurPosInList < iListSize))
        {
            (void)snprintf(subfolderPathname, sizeof(subfolderPathname), "%s%s", folderPathname, pCurSubfolderName) ;
            iNoOfConvertedDBforFolder = pas_conv_for_folder(subfolderPathname) ;

            if(iNoOfConvertedDBforFolder >= 0)
            {
                iNoOfConvertedDB += iNoOfConvertedDBforFolder ;
            }
            else
            {
                iReturnValue = iNoOfConvertedDBforFolder ;
            }

            iCurPosInList += strlen(pCurSubfolderName) + 1 ; /* 1 <=> '\0' */
            pCurSubfolderName = pListBuf+iCurPosInList ;
        }
    }

    if(NIL != pListBuf)
    {
        free(pListBuf);
    }

    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                            DLT_STRING("::<"); DLT_STRING(folderPathname); DLT_STRING("> returned <") ; DLT_INT((PAS_SUCCESS == iReturnValue) ? iNoOfConvertedDB : iReturnValue) ; 
                            DLT_STRING(">"));

    return (PAS_SUCCESS == iReturnValue) ? iNoOfConvertedDB : iReturnValue ;
}


static sint_t pas_conv_for_folder(char_t* folderPathname)
{
    sint_t                  iErrCode = PAS_SUCCESS ;
    sint_t                  iNoOfConvertedFiles = 0 ;
    char_t                  filePathname[PERS_ORG_MAX_LENGTH_PATH_FILENAME] ;
    static const char_t*    apDatabasesToBeConverted[] =
    {
        PERS_ORG_LOCAL_FACTORY_DEFAULT_DB_NAME_,
        PERS_ORG_LOCAL_CONFIGURABLE_DEFAULT_DB_NAME_,
        PERS_ORG_LOCAL_WT_DB_NAME_,
        PERS_ORG_LOCAL_CACHE_DB_NAME_
    } ;
    sint_t iIndexDB = 0 ;

    /* first convert the key-values databases */
    for(    iIndexDB = 0 ; 
            (iIndexDB < sizeof(apDatabasesToBeConverted)/sizeof(apDatabasesToBeConverted[0])) 
                && (PAS_SUCCESS == iErrCode) ; 
            iIndexDB++)
    {        
        sint_t iErrCodeLocal ;
        (void)snprintf(filePathname, sizeof(filePathname), "%s%s", folderPathname, apDatabasesToBeConverted[iIndexDB]) ;
        iErrCodeLocal = persadmin_check_if_file_exists(filePathname, false) ;
        if(iErrCodeLocal >= 0)
        {
            iErrCodeLocal = pas_conv_for_db(filePathname) ;
            if(iErrCodeLocal >= 0)
            {
                iNoOfConvertedFiles++ ;
            }
            else
            {
                iErrCode = iErrCodeLocal ;
            }
        }
    }

    if(PAS_SUCCESS == iErrCode)
    {/* now convert the resource config table */
        sint_t iErrCodeLocal ;
        (void)snprintf(filePathname, sizeof(filePathname), "%s%s", folderPathname, PERS_ORG_RCT_NAME_) ;
        iErrCodeLocal = persadmin_check_if_file_exists(filePathname, false) ;
        if(iErrCodeLocal >= 0)
        {
            iErrCodeLocal = pas_conv_for_rct(filePathname) ;
            if(iErrCodeLocal >= 0)
            {
                iNoOfConvertedFiles++ ;
            }
            else
            {
                iErrCode = iErrCodeLocal ;
            }
        }
    }

    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                            DLT_STRING("::<"); DLT_STRING(folderPathname); DLT_STRING("> returned <") ; DLT_INT((PAS_SUCCESS == iErrCode) ? iNoOfConvertedFiles : iErrCode) ; 
                            DLT_STRING(">"));

    return (PAS_SUCCESS == iErrCode) ? iNoOfConvertedFiles : iErrCode ;
}

static sint_t pas_conv_for_db(char_t* dbPathname)
{
    sint_t      iReturnValue = PAS_SUCCESS ;
    char_t      PATHNAME_TEMP_SUFIX[] = "_tmp" ;
    char_t      dbPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME + sizeof(PATHNAME_TEMP_SUFIX)] ;
    sint_t      iHandleOldFormatDB = -1 ;
    sint_t      iHandleNewFormatDB = -1 ;

    (void)snprintf(dbPathnameTemp, sizeof(dbPathnameTemp), "%s%s", dbPathname, PATHNAME_TEMP_SUFIX) ;

    iHandleOldFormatDB = persComDbOpen(dbPathname, false) ;
    if(iHandleOldFormatDB >= 0)
    {
        iHandleNewFormatDB = persComDbOpen(dbPathnameTemp, true) ;
        if(iHandleNewFormatDB < 0)
        {
            iReturnValue = iHandleNewFormatDB ;
        }
    }
    else
    {
        iReturnValue = iHandleOldFormatDB ;
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        sint_t iErrCode = pas_conv_for_db_copy_keys(iHandleNewFormatDB, iHandleOldFormatDB) ;
        if(iErrCode < 0)
        {
            iReturnValue = iErrCode ;
        }
    }

    if(iHandleOldFormatDB >= 0)
    {
        (void)persComDbClose(iHandleOldFormatDB) ;
    }
    if(iHandleNewFormatDB >= 0)
    {
        (void)persComDbClose(iHandleNewFormatDB) ;
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        /* delete the old DB
           and rename the new db to dbPathname*/

        iReturnValue = persadmin_delete_file(dbPathname) ;
        if(iReturnValue >= 0)
        {
            if(0 > rename(dbPathnameTemp, dbPathname))
            {
                iReturnValue = PAS_FAILURE ;
            }
        }
    }

    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                            DLT_STRING("::<"); DLT_STRING(dbPathname); DLT_STRING(">...") ;DLT_STRING((iReturnValue>=0 ? "OK" : "FAILED")));

    return iReturnValue ;
}

static sint_t pas_conv_for_rct(char_t* rctPathname)
{
    sint_t      iReturnValue = PAS_SUCCESS ;
    char_t      PATHNAME_TEMP_SUFIX[] = "_tmp" ;
    char_t      rctPathnameTemp[PERS_ORG_MAX_LENGTH_PATH_FILENAME + sizeof(PATHNAME_TEMP_SUFIX)] ;
    sint_t      iHandleOldFormatRCT = -1 ;
    sint_t      iHandleNewFormatRCT = -1 ;

    (void)snprintf(rctPathnameTemp, sizeof(rctPathnameTemp), "%s%s", rctPathname, PATHNAME_TEMP_SUFIX) ;

    iHandleOldFormatRCT = persComRctOpen(rctPathname, false) ;
    if(iHandleOldFormatRCT >= 0)
    {
        iHandleNewFormatRCT = persComRctOpen(rctPathnameTemp, true) ;
        if(iHandleNewFormatRCT < 0)
        {
            iReturnValue = iHandleNewFormatRCT ;
        }
    }
    else
    {
        iReturnValue = iHandleOldFormatRCT ;
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        sint_t iErrCode = pas_conv_for_rct_copy_keys(iHandleNewFormatRCT, iHandleOldFormatRCT) ;
        if(iErrCode < 0)
        {
            iReturnValue = iErrCode ;
        }
    }

    if(iHandleOldFormatRCT >= 0)
    {
        (void)persComRctClose(iHandleOldFormatRCT) ;
    }
    if(iHandleNewFormatRCT >= 0)
    {
        (void)persComRctClose(iHandleNewFormatRCT) ;
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        /* delete the old DB
           and rename the new db to dbPathname*/

        iReturnValue = persadmin_delete_file(rctPathname) ;
        if(iReturnValue >= 0)
        {
            if(0 > rename(rctPathnameTemp, rctPathname))
            {
                iReturnValue = PAS_FAILURE ;
            }
        }
    }

    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                            DLT_STRING("::<"); DLT_STRING(rctPathname); DLT_STRING(">...") ;DLT_STRING((iReturnValue>=0 ? "OK" : "FAILED")));

    return iReturnValue ;
}

static sint_t pas_conv_for_db_copy_keys(sint_t dbHandleDest, sint_t dbHandleSrc)
{
    sint_t      iReturnValue = PAS_SUCCESS ;
    char_t*     pListKeysSrc = NIL ;
    sint_t      iListKeysSrcSize = 0 ;
    char_t      keyValue[PERS_DB_MAX_SIZE_KEY_DATA] ;

    iListKeysSrcSize = persComDbGetSizeKeysList(dbHandleSrc) ;
    if(iListKeysSrcSize > 0)
    {
        pListKeysSrc = (char_t*)malloc(iListKeysSrcSize) ;
        if(NIL != pListKeysSrc)
        {
            sint_t iListKeysSrcSizeTmp = persComDbGetKeysList(dbHandleSrc, pListKeysSrc, iListKeysSrcSize) ;
            if(iListKeysSrcSizeTmp != iListKeysSrcSize)
            {
                iReturnValue = PAS_FAILURE ;
            }
        }
        else
        {
            iReturnValue = PAS_FAILURE_OUT_OF_MEMORY ;
        }
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        sint_t      iCurPosInBuf = 0 ;
        char_t*     pCurKey = NIL ;
        sint_t      iCurKeyDataSize = 0 ;
        while((iCurPosInBuf < iListKeysSrcSize) && (PAS_SUCCESS == iReturnValue))
        {
            pCurKey = pListKeysSrc + iCurPosInBuf ;
            iCurKeyDataSize = persComDbReadKey(dbHandleSrc, pCurKey, keyValue, sizeof(keyValue)) ;
            
            if(iCurKeyDataSize > 0)
            {
                sint_t iErrCode = persComDbWriteKey(dbHandleDest, pCurKey, keyValue, iCurKeyDataSize) ;
                if(iErrCode < 0)
                {
                    iReturnValue = iErrCode ;
                }
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                        DLT_STRING("::<"); DLT_STRING(pCurKey); DLT_STRING(">...") ;DLT_STRING((iReturnValue>=0 ? "OK" : "FAILED")));
            }
            else
            {
                iReturnValue = iCurKeyDataSize ;
            }
            
            iCurPosInBuf += strlen(pCurKey) + 1 ; /* 1 <=> '\0'*/
        }
    }

    if(NIL != pListKeysSrc)
    {
        free(pListKeysSrc) ;
    }
    
    return iReturnValue ;
}

static sint_t pas_conv_for_rct_copy_keys(sint_t rctHandleDest, sint_t rctHandleSrc)
{
    sint_t      iReturnValue = PAS_SUCCESS ;
    char_t*     pListKeysSrc = NIL ;
    sint_t      iListKeysSrcSize = 0 ;
    PersistenceConfigurationKey_s sConfig ;

    iListKeysSrcSize = persComRctGetSizeResourcesList(rctHandleSrc) ;
    if(iListKeysSrcSize > 0)
    {
        pListKeysSrc = (char_t*)malloc(iListKeysSrcSize) ;
        if(NIL != pListKeysSrc)
        {
            sint_t iListKeysSrcSizeTmp = persComRctGetResourcesList(rctHandleSrc, pListKeysSrc, iListKeysSrcSize) ;
            if(iListKeysSrcSizeTmp != iListKeysSrcSize)
            {
                iReturnValue = PAS_FAILURE ;
            }
        }
        else
        {
            iReturnValue = PAS_FAILURE_OUT_OF_MEMORY ;
        }
    }

    if(PAS_SUCCESS == iReturnValue)
    {
        sint_t      iCurPosInBuf = 0 ;
        char_t*     pCurKey = NIL ;
        sint_t      iCurReadSize = 0;

        while((iCurPosInBuf < iListKeysSrcSize) && (PAS_SUCCESS == iReturnValue))
        {
            pCurKey = pListKeysSrc + iCurPosInBuf ;
            iCurReadSize = persComRctRead(rctHandleSrc, pCurKey, &sConfig) ;
            
            if(sizeof(PersistenceConfigurationKey_s) == iCurReadSize)
            {
                sint_t iErrCode = persComRctWrite(rctHandleDest, pCurKey, &sConfig) ;
                if(iErrCode < 0)
                {
                    iReturnValue = iErrCode ;
                }
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__);
                        DLT_STRING("::<"); DLT_STRING(pCurKey); DLT_STRING(">...") ;DLT_STRING((iReturnValue>=0 ? "OK" : "FAILED")));
            }
            else
            {
                iReturnValue = (iCurReadSize < 0) ? iCurReadSize : PAS_FAILURE ;
            }
            
            iCurPosInBuf += strlen(pCurKey) + 1 ; /* 1 <=> '\0'*/
        }
    }

    if(NIL != pListKeysSrc)
    {
        free(pListKeysSrc) ;
    }
    
    return iReturnValue ;
}
