/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Marian.Nestor@continental-corporation.com
*
* Implementation of export process
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014.02.04 uidl9757           CSP_WZ#8463:  Adapt to new backup approach
* 2013.12.05 uidl9757           CSP_WZ#5263:  Small non-functional modifications
* 2012.11.16 uidn3565           CSP_WZ#1280:  Initial version
*
**********************************************************************************************************************/ 
 
#include <string.h>
#include <malloc.h>

#include "persistence_admin_service.h"
#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_common.h"
#include "ssw_pers_admin_service.h"

static long pas_export_type_application(pconststr_t dst_folder) ;

long persadmin_data_folder_export(PersASSelectionType_e type, pconststr_t dst_folder)
{
    long result = 0;
    char  destFolderLocal[PERSADMIN_MAX_PATH_LENGHT] ={0} ;

    /* if dst_folder does not end with '/' */
    int lenDstFolder = strlen(dst_folder) ;
    if('/' == *(dst_folder+lenDstFolder))
    {
        snprintf(destFolderLocal, sizeof(destFolderLocal), "%s", dst_folder) ;
    }
    else
    {
        snprintf(destFolderLocal, sizeof(destFolderLocal), "%s/", dst_folder) ;
    }


    /* create the temp folder */
    persadmin_create_folder(EXPORT_TMP_FOLDER) ;

    if ( type == PersASSelectionType_Application )
    {
        result = pas_export_type_application(destFolderLocal) ;
    }
    else
    {
        int tmpResult = 0 ;
        char* pTempBackupFile = EXPORT_TMP_FOLDER "/backup.tar.gz" ;
        
        result = persadmin_data_backup_create( type, pTempBackupFile, "", PERSIST_SELECT_ALL_USERS, PERSIST_SELECT_ALL_SEATS );

        if(result >= 0)
        {
            tmpResult = persadmin_uncompress(pTempBackupFile, destFolderLocal) ;
            if(tmpResult < 0)
            {
                result = tmpResult ;
            }
        }
    }

    /* clean the temporary data */
    persadmin_delete_folder(EXPORT_TMP_FOLDER) ;
    
    return result;

} /* data_folder_export() */


static long pas_export_type_application(pconststr_t dst_folder)
{
    long result = 0 ;
    int listSize = persadmin_list_application_folders_get_size( "" );
    char* pAppListBuf = NULL ;

    if(listSize > 0)
    {
        pAppListBuf = (char*)malloc(listSize) ;
        if(NULL != pAppListBuf)
        {
            int listSizeTemp = persadmin_list_application_folders( "", pAppListBuf, listSize );
            if(listSizeTemp < 0)
            {
                result = PAS_FAILURE ;
            }
        }
        else
        {
            result = PAS_FAILURE_OUT_OF_MEMORY ;
        }
    }
    else
    {
        if(listSize < 0)
        {
            result = PAS_FAILURE ;
        }
    }

    if( (0 == result) && (listSize > 0))
    {
        char * crtApp = pAppListBuf;
        char* tempBackupFile = EXPORT_TMP_FOLDER "/backup.tar.gz" ;

        while ( ( ( * crtApp ) != 0 ) && ( result >= 0 ) )
        {
            int tmpResult = 0 ;
            int crtAppLen = strlen( crtApp );
            /* don't care if it fails */
            persadmin_delete_file(tempBackupFile) ;
            
            tmpResult = persadmin_data_backup_create(PersASSelectionType_Application, tempBackupFile, crtApp, PERSIST_SELECT_ALL_USERS, PERSIST_SELECT_ALL_SEATS );
            result += tmpResult ;
            
            if(tmpResult >= 0)
            {
                tmpResult = persadmin_uncompress(tempBackupFile, dst_folder) ;
                if(tmpResult < 0)
                {
                    result = tmpResult ;
                }
            }
            
            crtApp += crtAppLen + 1 ; /* 1 <=> '\0' */
        }
    }

    if(NULL != pAppListBuf)
    {
        free(pAppListBuf) ;
    }

    return result ;
}
