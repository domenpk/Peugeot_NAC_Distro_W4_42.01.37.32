/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Authors: Ionut.Ieremie@continental-corporation.com
*          Petrica.Manoila@continental-corporation.com
*          Alin.Liteanu@continental-corporation.com
*          Danut.Hurjui@continental-corporation.com
*
* Implementation of functions declared in ssw_pers_admin_files_helper.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2016-04-26 Cosmin Cernat      CSP_WZ#21096: Add support for application folders ownership configuration.
* 2015-04-29 Danut Hurjui       CSP_WZ#15328: Added the function persadmin_syncFile
* 2014-07-29 Ursula Hartwich    OSRB_Dpk#257: OSRB findings
* 2014.07.23 Ionut Ieremie      CSP_WZ#10330: Added persadmin_list_folder__dyn
* 2014.04.07 Ionut Ieremie      CSP_WZ#9629:  Added access rights related functions
* 2014.02.04 Ionut Ieremie      CSP_WZ#8463:  Some parameters are pointer to constant
* 2013.11.27 Ionut Ieremie      Joem_Sgp#22:  Fix a bug in persadmin_check_for_same_file_content
* 2013.11.16 Ionut Ieremie      CSP_WZ#5747:  Force synchronous I/O
* 2013.11.04 Ionut Ieremie      CSP_WZ#5747:  some fixes for issues discovered during regression tests
* 2013.05.30 Ionut Ieremie      CSP_WZ#12188: Rework persadmin_get_folder_size()
* 2013.02.07 Petrica Manoila    CSP_WZ#2220:  Added persadmin_check_for_same_file_content to check for identical file content
* 2012.11.16 Alin Liteanu       CSP_WZ#1280:  persadmin_delete_folder and persadmin_delete_file return the number of bytes deleted
* 2012.11.15 Ionut Ieremie      CSP_WZ#1280:  Some extensions:
                                 - persadmin_copy_folder and persadmin_copy_file return the number of bytes copied
                                 - added persadmin_check_if_file_exist and persadmin_check_if_file_exist
                                 - fixed some bugs
* 2012.11.12 Ionut Ieremie      CSP_WZ#1280:  Created
*
**********************************************************************************************************************/ 

/* ---------------------- include files  --------------------------------- */
#include "persComTypes.h"
#include <stddef.h>
#include <stdio.h> //TODO: use correct grant
#include <string.h>
#include <sys/types.h>
#include <pwd.h> /* for user related */
#include <grp.h> /* for group related */
#include <sys/stat.h>
#include <libgen.h>
#include <dirent.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>

#include "persistence_admin_service.h"
#include "ssw_pers_admin_files_helper.h"
#include "ssw_pers_admin_common.h"

#include <dlt.h>

#define LT_HDR                          "FILE >> "
DLT_IMPORT_CONTEXT                      (persAdminSvcDLTCtx);


#define GetApplicationRootPath( RootPath, FullPath )                                            \
  int pathLength = strlen( RootPath );                                                          \
  char FullPath[ strlen( gLocalCachePath ) + pathLength + sizeof( StringTerminator ) ];         \
  (void)snprintf( FullPath, sizeof( FullPath ), "%s", RootPath );                                     \
  (void)snprintf( FullPath + pathLength, sizeof( FullPath ) - pathLength, gLocalCachePath, "", "" )

const char PathSeparator = '/';
const char StringTerminator = '\0';

/* ---------------------- local types -------------------------------------- */
typedef struct
{
    pstr_t pRootPath ;
    pstr_t pAbsPath ;
    sint_t iStartOfRelativePath ;
}folder_path_s ;

/* ---------------------- local functions ---------------------------------- */
static bool_t persadmin_check_dir_entry_against_filter(struct stat *psb, PersadminFilterMode_e eFilter) ;
static sint_t persadmin_list_subfolder(folder_path_s* psFolderPath, pstr_t buffer_out, sint_t bufSize, sint_t * posInBuffer, PersadminFilterMode_e eFilter, bool_t bRecursive, sint_t posInCompletePath, sint_t nestingLevel) ;
static sint_t persadmin_copy_subfolders(pstr_t absPathSource, sint_t posInSourcePath, pstr_t absPathDestination, sint_t posInDestPath, sint_t nestingCounter, PersadminFilterMode_e eFilter, bool_t bRecursive) ;
static sint_t persadmin_delete_subfolders(pstr_t folderPath, sint_t posInFolderPath, sint_t nestingLevel) ;
static sint_t persadmin_priv_get_file_size( pconststr_t absPathFileName );
static sint_t persadmin_priv_copy_symlink(pconststr_t absPathSource, pconststr_t absPathDestination) ;
static sint_t persadmin_priv_copy_regular_file(pconststr_t absPathSource, pconststr_t absPathDestination) ;
static sint_t persadmin_priv_create_folder_path_local(pconststr_t pFolderPath, pstr_t pFolderPathLocal_out, sint_t iSizeOfFolderPathLocal);
static sint_t persadmin_priv_duplicate_access_rights(pconststr_t absPathSource, pconststr_t absPathDestination);

/* ---------------------- local variables ---------------------------------- */
static str_t g_msg[512] ; 

static bool_t persadmin_check_dir_entry_against_filter(struct stat *psb, PersadminFilterMode_e eFilter)
{
    bool_t bFileMatchesFilter = false ;
    
    switch(eFilter)
    {
        case PersadminFilterAll:
        {
            bFileMatchesFilter = ( (S_ISREG(psb->st_mode)) || (S_ISDIR(psb->st_mode)) || (S_ISLNK(psb->st_mode)) ) ;
            break ;
        }
        case PersadminFilterFilesAll:
        {
            bFileMatchesFilter = ( (S_ISREG(psb->st_mode))  || (S_ISLNK(psb->st_mode)) ) ;
            break ;
        }
        case PersadminFilterFilesRegular:
        {
            bFileMatchesFilter = (S_ISREG(psb->st_mode)) ;
            break ;
        }
        case PersadminFilterFilesLink:
        {
            bFileMatchesFilter = (S_ISLNK(psb->st_mode)) ;
            break ;
        }
        case PersadminFilterFoldersAndRegularFiles:
        {
            bFileMatchesFilter = ( (S_ISREG(psb->st_mode)) || (S_ISDIR(psb->st_mode)) ) ;
            break ;
        }
        case PersadminFilterFoldersAndLinkFiles:
        {
            bFileMatchesFilter = ( (S_ISLNK(psb->st_mode)) || (S_ISDIR(psb->st_mode)) ) ;
            break ;
        }
        case PersadminFilterFolders:
        {
            bFileMatchesFilter = (S_ISDIR(psb->st_mode)) ;
            break ;
        }
        default:
        {
            break ;
        }
    }

    return bFileMatchesFilter ;
}


/*
* filePath can be absolute or relative
* it is not checked if the file indicated by filePath actually exist
* returns in fileName_out the part of filePath after the last '/' (or the complete filePath if there is no '/') 
*/
sint_t persadmin_get_filename(pconststr_t filePath, pstr_t fileName_out, sint_t size)
{
    bool_t bEverythingOK = true ;
    bool_t bFilenameFound = false ;
    sint_t filePathSize = 0 ;

    if( (NIL == filePath) || (NIL == fileName_out))
    {
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        bEverythingOK = false ;
    }
    else
    {
        filePathSize = (sint_t)strlen(filePath) ;
    }

    if(bEverythingOK)
    {
        /* filename is the part after the last '/' in the path (but path must not end with '/') */
        sint_t posInFilePath = filePathSize-1 ;
        if('/' != filePath[posInFilePath])
        {
            while((posInFilePath >= 0) && bEverythingOK && (! bFilenameFound))
            {
                if('/' == filePath[posInFilePath])
                {
                    if((filePathSize - (posInFilePath+1)) < size)
                    {
                        (void)strcpy(fileName_out, filePath+posInFilePath+1) ;
                        bFilenameFound = true ;
                    }
                    else
                    {
                        (void)snprintf(g_msg, sizeof(g_msg), ": size too large (%d, available %d)", (filePathSize - (posInFilePath+1)), size) ;
                        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                        bEverythingOK = false ;
                    }
                }
                posInFilePath-- ;
            }
        }
        else
        {
            (void)snprintf(g_msg, sizeof(g_msg), ": filePath ends with '/'") ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            bEverythingOK = false ;
        }
    }

    if(bEverythingOK && (! bFilenameFound))
    {        
        /* no '/' found in the path, so return the complete path */
        if((filePathSize < size) && (bEverythingOK))
        {
            (void)strcpy(fileName_out, filePath) ;
        }
        else
        {
                (void)snprintf(g_msg, sizeof(g_msg), ": size too large (%d, available %d)", (filePathSize+1), size) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                bEverythingOK = false ;
        }
    }    

    return (bEverythingOK ? 0 : PAS_FAILURE) ;
}

/*
* filePath can be absolute or relative
* it is not checked if the file indicated by filePath actually exist
* returns the part of filePath after the last '.' (but must be after the last '/') 
*/
sint_t persadmin_get_file_extension(pconststr_t filePath, pstr_t fileExtension_out, sint_t size)
{
    bool_t bEverythingOK = true ;
    bool_t bExtensionFound = false ;

    if( (NIL == filePath) || (NIL == fileExtension_out))
    {
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        bEverythingOK = false ;
    }
    else
    {
        sint_t filePathSize = (sint_t)strlen(filePath) ;
        sint_t posInFilePath = filePathSize-1 ;
        if(('/' != filePath[posInFilePath]) && ('.' != filePath[posInFilePath]))
        {
            while((posInFilePath >= 0) && bEverythingOK && (! bExtensionFound))
            {
                if(('/' == filePath[posInFilePath]) || ('.' == filePath[posInFilePath]))
                {
                    if('.' == filePath[posInFilePath])
                    {
                        if((filePathSize - (posInFilePath+1)) < size)
                        {
                            (void)strcpy(fileExtension_out, filePath+posInFilePath+1) ;
                            bExtensionFound = true ;
                        }
                        else
                        {
                            (void)snprintf(g_msg, sizeof(g_msg), ": size too large (%d, available %d)", (filePathSize - (posInFilePath+1)), size) ;
                            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                            bEverythingOK = false ;
                        }
                    }
                    else
                    {
                        (void)snprintf(g_msg, sizeof(g_msg), ": no extension found") ;
                        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                        bEverythingOK = false ;
                    }
                }
                posInFilePath-- ;
            }
        }
        else
        {
            (void)snprintf(g_msg, sizeof(g_msg), ": filePath ends with '%c'", filePath[posInFilePath]) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            bEverythingOK = false ;
        }
    }

    return (bEverythingOK ? 0 : PAS_FAILURE) ;
}

/*
* get the size of the file
* returns size of the file, or a negative value in case of error
*/
sint_t persadmin_get_file_size(pconststr_t pathname)
{
    sint_t iFileSize = 0 ;

    if(NIL != pathname)
    {
        if(0 <= persadmin_check_if_file_exists(pathname, false))
        {
            iFileSize = persadmin_priv_get_file_size(pathname) ;
        }
        else
        {
            iFileSize = PAS_FAILURE_NOT_FOUND ;
        }
    }
    else
    {
        iFileSize = PAS_FAILURE_INVALID_PARAMETER ;
    }

    return iFileSize ;
}

/*
* filePath can be absolute or relative
* it is not checked if the file indicated by filePath actually exist
* returns the part of filePath before (and including) the last '/'
*/
sint_t persadmin_get_folder_path(pconststr_t filePath, pstr_t folderPath_out, sint_t size)
{
    bool_t bEverythingOK = true ;
    bool_t bFolderPathFound = false ;
    
    if( (NIL == filePath) || (NIL == folderPath_out))
    {
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        bEverythingOK = false ;
    }
    else
    {
        sint_t filePathSize = (sint_t)strlen(filePath) ;
        sint_t posInFilePath = filePathSize-1 ;
        if('/' != filePath[posInFilePath])
        {
            while((posInFilePath >= 0) && bEverythingOK && (! bFolderPathFound))
            {
                if('/' == filePath[posInFilePath])
                {
                    if((filePathSize - (posInFilePath+1)) < size)
                    {
                        (void)strncpy(folderPath_out, filePath, (uint_t)posInFilePath) ;
                        folderPath_out[posInFilePath] = '\0' ;
                        bFolderPathFound = true ;
                    }
                    else
                    {
                        (void)snprintf(g_msg, sizeof(g_msg), ": size too large (%d, available %d)", posInFilePath+1, size) ;
                        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                        bEverythingOK = false ;
                    }
                }
                posInFilePath-- ;
            }
            if(posInFilePath < 0)
            {
                (void)snprintf(g_msg, sizeof(g_msg), ": <%s> is not a valid path", filePath) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                bEverythingOK = false ;
            }
        }
        else
        {
            (void)snprintf(g_msg, sizeof(g_msg), ": filePath ends with '/'") ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            bEverythingOK = false ;
        }
    }

    return (bEverythingOK ? 0 : PAS_FAILURE) ;
}

/*
* check if file/folder indicated by pathname exist
* if (bIsFolder==true) it is checked the existence of the folder, otherway the existence of the file
* returns 0 if the file/folder exist, a negative value other way
*/
sint_t persadmin_check_if_file_exists(pconststr_t pathname, bool_t bIsFolder)
{
    bool_t bEverythingOK = true ;
    if(NIL == pathname)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": NIL pathname") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        if('/' != pathname[0])
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": not an absolute path(%s)", pathname) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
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

    return bEverythingOK ? 0 : PAS_FAILURE ;
}

/*
* check if file indicated by pathname is symbolic link
* returns : 1 if it is a symbolic link
*         : 0 if it is not a symbolic link
*         : a negative value other way
*/
sint_t persadmin_check_if_file_is_symbolic_link(pconststr_t pathname)
{
    sint_t iRetVal = PAS_FAILURE ;
    bool_t bEverythingOK = true ;
    
    if(NIL == pathname)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": NIL pathname") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        if('/' != pathname[0])
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": not an absolute path(%s)", pathname) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        struct stat sb;

        if(0 == lstat(pathname, &sb))
        {
            /* pathname exist*/
            if(S_ISLNK(sb.st_mode))
            {/* it is a sym link */
                iRetVal = 1 ;
            }
            else
            {/* not a sym link */
                iRetVal = 0 ;
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": lstat(%s) errcode = <%s>", pathname, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return bEverythingOK ? iRetVal : PAS_FAILURE ;
}

/*
* create a link in the path indicated by pathLink which points to path indeicated by pathTarget
* there is no check if pathTarget actually exist (or is valid)
* the intermediate folders in pathLink are created if they do not exist
* returns 0 in case of success, a negative value other way
*/
sint_t persadmin_create_symbolic_link(pconststr_t pathLink, pconststr_t pathTarget)
{
    bool_t bEverythingOK = true ;

    if((NIL == pathLink) || (NIL == pathTarget))
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": NIL pathLink or pathTarget ") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
    }
    else
    {
        /* check if paths are absolute */
        if(('/' != pathLink[0]) || ('/' != pathTarget[0]))
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": not absolute paths (<%s>, <%s>) ", pathLink, pathTarget) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        /* create the intermediary folders in pathLink */
        str_t folderPathLink[PERSADMIN_MAX_PATH_LENGHT] ;

        if(0 == persadmin_get_folder_path(pathLink, folderPathLink, sizeof(folderPathLink)))
        {
            if(0 != persadmin_create_folder(folderPathLink))
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_create_folder(<%s>) failed ", folderPathLink) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_get_folder_path(<%s>) failed ", pathLink) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        /* if the symlink already exists, delete it */
        if(0 <= persadmin_check_if_file_exists(pathLink, false))
        {
            if(0 > persadmin_delete_file(pathLink))
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_file(%s) failed", pathLink) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
            }
        }
    }

    if(bEverythingOK)
    {
        if(0 != symlink(pathTarget, pathLink))
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": symlink(<%s>, <%s>) errno=<%s> ", pathTarget, pathLink, strerror(errno)) ;  /*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__), DLT_STRING(g_msg));
        }
    }

    return bEverythingOK ? 0 : PAS_FAILURE ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

static sint_t persadmin_copy_subfolders(pstr_t absPathSource, sint_t posInSourcePath, pstr_t absPathDestination, sint_t posInDestPath, sint_t nestingCounter, PersadminFilterMode_e eFilter, bool_t bRecursive)
{
    bool_t bEverythingOK = true ;
    DIR *dp;
    struct dirent *ep;
    sint_t iBytesCopied = 0 ;

    if((++nestingCounter) < PERSADMIN_MAX_NESTING_DEPTH)
    {
        if(absPathSource[posInSourcePath-1] != '/')
        {
            absPathSource[posInSourcePath] = '/' ;
            posInSourcePath++ ;
            absPathSource[posInSourcePath] = '\0' ;
        }

        if(absPathDestination[posInDestPath-1] != '/')
        {
            absPathDestination[posInDestPath] = '/' ;
            posInDestPath++ ;
            absPathDestination[posInDestPath] = '\0' ;
        }
    }
    else
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), "(<<%s>>, <<%s>>) too much nesting !!! ", absPathSource, absPathDestination) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(bEverythingOK)
    {
        dp = opendir (absPathSource);
        if(NIL == dp)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": opendir(%s) errno=<%s>", absPathSource, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if (bEverythingOK)
    {
        ep = readdir (dp);
        while ((ep  != NIL) && (bEverythingOK))
        {
            int cmp = strcmp(ep->d_name, "..");
            if( (0 != strcmp(ep->d_name, ".")) && (0 != cmp))
            {
                sint_t err ;
                struct stat sb;
                sint_t len = (sint_t)strlen(ep->d_name) ;

                if((posInSourcePath + len > PERSADMIN_MAX_PATH_LENGHT) || (posInDestPath + len > PERSADMIN_MAX_PATH_LENGHT)) 
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": path too long(%s%s)", absPathSource, ep->d_name) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                    break ;
                }
                else
                {
                    (void)strcpy(absPathSource+posInSourcePath, ep->d_name) ;
                    (void)strcpy(absPathDestination+posInDestPath, ep->d_name) ;
                }
                
                err = lstat(absPathSource, &sb) ;
                if(err >= 0)
                {
                    bool_t bFilterPassed = persadmin_check_dir_entry_against_filter(&sb, eFilter) ;
                    if(S_ISDIR(sb.st_mode))
                    {
                        if(bFilterPassed)
                        {
                            if(0 != persadmin_create_folder(absPathDestination))
                            {
                                bEverythingOK = false ;
                                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_copy_subfolders(%s, %s) failed", absPathSource, absPathDestination) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                                break ;
                            }
                            else
                            {
                                err = persadmin_priv_duplicate_access_rights(absPathSource, absPathDestination);
                                bEverythingOK = (err < 0) ? false : bEverythingOK ;
                            }
                        }
                        if(bRecursive)
                        {
                            sint_t iBytesCopiedLocal = persadmin_copy_subfolders(absPathSource, posInSourcePath+len, absPathDestination, posInDestPath+len, nestingCounter, eFilter, bRecursive) ;
                            if(iBytesCopiedLocal >= 0)
                            {
                                iBytesCopied += iBytesCopiedLocal ;
                            }
                            else
                            {
                                bEverythingOK = false ;
                                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_copy_subfolders(%s, %s) failed", absPathSource, absPathDestination) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                            }                                                    
                        }
                    }
                    else
                    {
                        if(bFilterPassed)
                        {
                            sint_t iBytesCopiedLocal = persadmin_copy_file(absPathSource, absPathDestination) ;
                            if(iBytesCopiedLocal >= 0)
                            {
                                iBytesCopied += iBytesCopiedLocal ;
                            }
                            else
                            {
                                bEverythingOK = false ;
                                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_copy_file(%s, %s) failed", absPathSource, absPathDestination) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                            }
                        }
                    }
                }
            }
            ep = readdir (dp);
        }
        (void)closedir (dp);
    }

    return (bEverythingOK ? iBytesCopied : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*//*DG C8ISQP-ISQP Metric 7-SSW_Administrator_0004*/


/**
 * \brief copy the folder indicated by absPathSource into the folder indicated by absPathDestination
 * \usage : persadmin_copy_folder("/Data/mnt-c/App-1/", "/var/Pers/bkup/App_1_bkup/")
 *        : copy the content of /Data/mnt-c/App-1/ into /var/Pers/bkup/App_1_bkup/
 *
 * \param absPathSource         [in] absolute path of source folder
 * \param absPathDestination    [in] absolute path of destination folder
 * \return number of bytes copied, negative value for error
 * TODO: define error codes
 */
sint_t persadmin_copy_folder(pconststr_t absPathSource, pconststr_t absPathDestination, PersadminFilterMode_e eFilter, bool_t bRecursive)
{
    bool_t bEverythingOK = true ;
    str_t sourcePath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    str_t destPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    sint_t iBytesCopied = 0 ;
    bool_t bNothingToDo = false ;

    if( (NIL != absPathSource) && (NIL != absPathDestination))
    {
        if((absPathSource[0] != '/') || (absPathDestination[0]!= '/'))
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": invalid params <<%s>> , <<%s>>", absPathSource, absPathDestination) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }
    else
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(bEverythingOK)
    {
        if(0 > persadmin_check_if_file_exists(absPathSource, true))
        {
            /* the source folder does not exist - the caller should have checked this
               anyway, let's do nothing in this case */
               bNothingToDo = true ;
               (void)snprintf(g_msg, sizeof(g_msg), ": source <%s> not found", absPathSource) ;
               DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK && ( ! bNothingToDo))
    {
        sint_t lenghtSourcePath = (sint_t)strlen(absPathSource) ;
        sint_t lenghtDestPath = (sint_t)strlen(absPathDestination) ;
        if((lenghtSourcePath < PERSADMIN_MAX_PATH_LENGHT) && (lenghtDestPath < PERSADMIN_MAX_PATH_LENGHT))
        {
            if(0 == persadmin_create_folder(absPathDestination))
            {
                (void)strcpy(sourcePath, absPathSource) ;
                (void)strcpy(destPath, absPathDestination) ;
                iBytesCopied = persadmin_copy_subfolders(sourcePath, lenghtSourcePath, destPath, lenghtDestPath, 0, eFilter, bRecursive) ;
                if(iBytesCopied < 0)
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_copy_subfolders(<%s>, <%s>) failed", absPathSource, absPathDestination) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            else
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_create_folder(%s) failed", absPathDestination) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": too long paths") ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return (bEverythingOK ? iBytesCopied : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 7-SSW_Administrator_0004*//*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


/**
 * \brief create a folder as indicated by absPath
 * \usage : persadmin_create_folder("/var/Pers/bkup/App_1_bkup/")
 * \note : all the missing folders in the path are created (i.e. /var/Pers/, /var/Pers/bkup/)
 *
 * \param absPath               [in] absolute path to folder to be created
 * \return 0 for success, negative value otherwise;
 * TODO: define error codes
 */
sint_t persadmin_create_folder(pconststr_t absPath)
{
    bool_t bEverythingOK = true ;
    const mode_t mode  = S_IRWXU|S_IRWXG|S_IRWXO ;
    char opath[PERSADMIN_MAX_PATH_LENGHT+1];
    pstr_t p;
    size_t len;

    if(NIL == absPath)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": NIL path") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        if('/' == *absPath)
        {
            
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": not an absolute path (%s)!!!", absPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        } 
    }

    if(bEverythingOK)
    {
        len = strlen(absPath) ;
        if(len >= sizeof(opath))
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": path too long (%s)", absPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }          
    }
    
    if(bEverythingOK)
    {
        struct stat sStat ;
        (void)strcpy(opath, absPath); /* the lenght is checked above */
        if(opath[len - 1] == '/')
        {
            opath[len - 1] = '\0';
        }
        
        /* create intermediate folders (if not already created) */
        for(p = opath+1; *p; p++)
        {
            if(*p == '/') 
            {
                *p = '\0';
                if(0 != lstat(opath, &sStat))
                {
                    sint_t err = mkdir(opath, mode);
                    if((err < 0) && (err != EEXIST ))
                    {
                        bEverythingOK = false ;
                        (void)snprintf(g_msg, sizeof(g_msg), ": mkdir(%s) errcode = <%s>", opath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                        break ;
                    }
                }
                *p = '/';
            }
        }

        /* create the actual folder (if not already created) */
        if(0 != lstat(opath, &sStat))         /* if path is not terminated with '/' */
        {
            sint_t err = mkdir(opath, mode);
            if((err < 0) && (err != EEXIST ))
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": mkdir(%s) errcode = <%s>", opath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
     }

    return (bEverythingOK ? 0 : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


static sint_t persadmin_delete_subfolders(pstr_t folderPath, sint_t posInFolderPath, sint_t nestingLevel)
{
    bool_t bEverythingOK = true ;
    DIR *dp;
    struct dirent *ep;
    sint_t lLenBytes;
    sint_t iBytesDeleted = 0;

    if((nestingLevel++) < PERSADMIN_MAX_NESTING_DEPTH)
    {
        if(folderPath[posInFolderPath-1] != '/')
        {
            folderPath[posInFolderPath] = '/' ;
            posInFolderPath += 1 ;
            folderPath[posInFolderPath] = '\0' ;
        }
    }
    else
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), "(%s) too deep hierarchy", folderPath) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(bEverythingOK)
    {
        dp = opendir(folderPath);
        if (NIL == dp)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": opendir(%s) errno=<%s>", folderPath, strerror(errno));/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        ep = readdir (dp);
        while ((ep != NIL) && (bEverythingOK))
        {
            int cmp = strcmp(ep->d_name, "..");//for QAC
            if( (0 != strcmp(ep->d_name, ".")) && (0 != cmp))
            {
                sint_t err ;
                struct stat sb;
                sint_t len = (sint_t)strlen(ep->d_name) ;

                if(posInFolderPath + len < PERSADMIN_MAX_PATH_LENGHT)
                {
                    (void)strcpy(folderPath+posInFolderPath, ep->d_name) ;
                
                    err = lstat(folderPath, &sb) ;
                    if(err >= 0)
                    {
                        if(S_ISDIR(sb.st_mode))
                        {
                            lLenBytes = persadmin_delete_subfolders(folderPath, posInFolderPath+len, nestingLevel);
                            if(0 <= lLenBytes)
                            {
                                iBytesDeleted += lLenBytes;
                                folderPath[posInFolderPath+len] = '\0' ;
                                if(0 != remove(folderPath))
                                {
                                    bEverythingOK = false ;
                                    (void)snprintf(g_msg, sizeof(g_msg), ": remove(%s) errno=<%s>", folderPath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                                }
                            }
                            else
                            {
                                bEverythingOK = false ;
                                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_subfolders(%s) failed", folderPath) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                            }                                                    
                        }
                        else
                        {
                            if( (S_ISREG(sb.st_mode)) || (S_ISLNK(sb.st_mode)) )
                            {
                                lLenBytes = sb.st_size;
                                if(0 != remove(folderPath))
                                {                                    
                                    bEverythingOK = false ;
                                    (void)snprintf(g_msg, sizeof(g_msg), ": remove(%s) errno=<%s>", folderPath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                                }
                                else
                                {
                                    iBytesDeleted += lLenBytes;
                                }
                            }
                            else
                            {
                                bEverythingOK = false ;
                                (void)snprintf(g_msg, sizeof(g_msg), ": unexpected mode for <%s> st_mode=0x%X", folderPath, sb.st_mode) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                            }
                        }
                    }
                }
                else
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": path too long (%s)", folderPath) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            ep = readdir (dp);
        }
        (void)closedir (dp);
    }

    return (bEverythingOK ? iBytesDeleted : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

/**
 * \brief delete a folder
 * \usage : persadmin_delete_folder("/var/Pers/bkup/App_1_bkup/")
 *
 * \param absPath               [in] absolute path to folder to be deleted
 * \return positive value: number of bytes deleted; negative value: error
 * TODO: define error codes
 */
sint_t persadmin_delete_folder(pconststr_t absPath)
{
    bool_t  bEverythingOK = true ;
    str_t   absFolderPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    sint_t  iBytesDeleted = 0;
    bool_t  bNothingToDo = false ;
    
    if(NIL == absPath)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        if(0 > persadmin_check_if_file_exists(absPath, true))
        {
            (void)snprintf(g_msg, sizeof(g_msg), ": WARNING - folder <%s> not found", absPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            bNothingToDo = true ;
        }
    }
    
    if(bEverythingOK && ( ! bNothingToDo))
    {
        sint_t len = (sint_t)strlen(absPath) ;
        if(len < PERSADMIN_MAX_PATH_LENGHT)
        {
            (void)strcpy(absFolderPath, absPath) ;
            iBytesDeleted = persadmin_delete_subfolders(absFolderPath, len, 0);
            if(0 <= iBytesDeleted)
            {
                if(0 == remove(absPath))
                {
                    (void)snprintf(g_msg, sizeof(g_msg), ": deleted <%s>", absPath) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_VERBOSE, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
                else
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": remove(%s) errno=<%s>", absPath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            else
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_delete_subfolders(%s) failed", absPath) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                iBytesDeleted = 0;
            }
        }
    }

    return (bEverythingOK ? iBytesDeleted : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

/**
 * \brief delete a folder's content
 * \usage : persadmin_delete_folder_content("/var/Pers/bkup/App_1_bkup/")
 *
 * \param absPath        [in] absolute path to folder of which the content to be deleted
 * \return positive value: number of bytes deleted; negative value: error
 * TODO: define error codes
 */
sint_t persadmin_delete_folder_content(pconststr_t absPath)
{
    bool_t      bEverythingOK = true ;
    sint_t      iErrCode = PAS_FAILURE ;
    sint_t      iBytesDeleted = 0 ;
    pstr_t      pListBuffer = NIL ;
    sint_t      iListSize = 0 ;

    if(NIL != absPath)
    {
        if(0 <= persadmin_check_if_file_exists(absPath, true))
        {
            iListSize = persadmin_list_folder_get_size(absPath, PersadminFilterAll, false) ;
            if(iListSize > 0)
            {
                pListBuffer = (pstr_t)malloc(iListSize) ;
                if(NIL != pListBuffer)
                {
                    if(iListSize != persadmin_list_folder(absPath, pListBuffer, iListSize, PersadminFilterAll, false))
                    {
                        bEverythingOK = false ;
                    }
                }
                else
                {
                    bEverythingOK = false ;
                    iErrCode = PAS_FAILURE_OUT_OF_MEMORY ;
                }
            }
            else
            {
                if(iListSize < 0)
                {
                    bEverythingOK = false ;
                    iErrCode = iListSize ;
                }
            }
        }
        else
        {
            (void)snprintf(g_msg, sizeof(g_msg), ": WARNING folder <%s> does not exist", absPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK && (iListSize > 0))
    {
        str_t   completePath[PERSADMIN_MAX_PATH_LENGHT] ;
        sint_t  iPosInList = 0 ;
        sint_t  iOffsetRelativePath ;
        
        strcpy(completePath, absPath) ;
        iOffsetRelativePath = strlen(completePath) ;

        if(iOffsetRelativePath < (sizeof(completePath)-1)) /* to be sure that a '/' can be safely added */
        {
            if('/' != completePath[iOffsetRelativePath-1])
            {
                strcat(completePath, "/") ;
                iOffsetRelativePath = strlen(completePath) ;
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": <%s> too long len=%d", absPath, iOffsetRelativePath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
        
        while(bEverythingOK && (iPosInList < iListSize))
        {
            sint_t iLenCurrentItemInList = strlen(pListBuffer + iPosInList) ;
            sint_t iBytesDeletedPerStep = 0 ;
            
            strcpy(completePath + iOffsetRelativePath, pListBuffer + iPosInList) ;
            if(0 == persadmin_check_if_file_exists(completePath, true))
            {/* the item is a folder */
                iBytesDeletedPerStep = persadmin_delete_folder(completePath) ;
                if(iBytesDeletedPerStep >= 0)
                {
                    iBytesDeleted += iBytesDeletedPerStep ;
                }
                else
                {
                    bEverythingOK = false ;
                    iErrCode = iBytesDeletedPerStep ;
                }
            }
            else
            {
                if(0 == persadmin_check_if_file_exists(completePath, false))
                {/* the item is a file */
                    iBytesDeletedPerStep = persadmin_delete_file(completePath) ;
                    if(iBytesDeletedPerStep >= 0)
                    {
                        iBytesDeleted += iBytesDeletedPerStep ;
                    }
                    else
                    {
                        bEverythingOK = false ;
                        iErrCode = iBytesDeletedPerStep ;
                    }
                }
                else
                {/* strange, the item is neither a folder, nor a file */
                    bEverythingOK = false ;
                }
            }

            iPosInList += (iLenCurrentItemInList + 1) ; /* 1 <=> '\0' */
        }
    }

    if(NIL != pListBuffer)
    {
        free(pListBuffer) ;
    }

    return bEverythingOK ? iBytesDeleted : iErrCode ;
}


/* the folders hierarchy in absPathDestination is already created - by the caller */
static sint_t persadmin_priv_copy_regular_file(pconststr_t absPathSource, pconststr_t absPathDestination)
{
    bool_t  bEverythingOK = true ;
    FILE*   pFileSource = NIL ;
    sint_t  fdFileDest = -1 ;
    sint_t  iBytesCopied = 0 ;

    if(bEverythingOK)
    {
        pFileSource = fopen(absPathSource, "r") ;
        if(NIL == pFileSource)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": fopen(%s, r) errno=<%s>", absPathSource, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }
    
    if(bEverythingOK)
    {
        fdFileDest = open(absPathDestination, O_CREAT|O_WRONLY|O_TRUNC|O_SYNC, S_IRWXO|S_IRWXG|S_IRWXU);
        if(fdFileDest < 0)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": creat(%s, O_SYNC) errno=<%s>", absPathDestination, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        str_t   buffer[4096] ; /* a larger buffer improves the performace as synchronous I/O is used now. 
                                * To be carreful as this function is used (via persadmin_copy_file) by recursive function persadmin_copy_subfolders */
        sint_t  iReadSize = 0 ;

        do
        {
            iReadSize = (int)fread(buffer, 1, sizeof(buffer), pFileSource) ;
            if(iReadSize > 0)
            {
                sint_t iWriteResult = write(fdFileDest, buffer, iReadSize) ;
                if(iReadSize != iWriteResult)
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": write(%s) returned <%d> expected <%d> errno=<%s>", 
                        absPathDestination, iWriteResult, iReadSize, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
                else
                {
                    iBytesCopied += iReadSize ;
                }
            }
            else
            {
                if(0 == feof(pFileSource))
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": fread(%s) errno=<%s>", absPathSource, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
        }while(bEverythingOK && (iReadSize > 0)) ;        
    }

    if(pFileSource)
    {
        (void)fclose(pFileSource) ;
    }

    if(fdFileDest >= 0)
    {
        (void)close(fdFileDest) ;
    }

    return (bEverythingOK ? iBytesCopied : PAS_FAILURE) ;
}


/* the folders hierarchies in absPathDestination is already created - by the caller */
static sint_t persadmin_priv_copy_symlink(pconststr_t absPathSource, pconststr_t absPathDestination)
{
    bool_t  bEverythingOK = true ;
    sint_t  iBytesCopied = 0 ;
    char    pathTarget[PERSADMIN_MAX_PATH_LENGHT] ;

    ssize_t pathTargetSize = readlink(absPathSource, pathTarget, sizeof(pathTarget)-1); /* -1 <=> keep space for a '\0' */
    if(pathTargetSize >= 0)
    {
        pathTarget[pathTargetSize] = '\0' ;
        if(0 <= persadmin_create_symbolic_link(absPathDestination, pathTarget))
        {
            iBytesCopied = (sint_t)pathTargetSize ;
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_create_symbolic_link(<%s>, <%s>) failed", absPathDestination, pathTarget) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }
    else
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": readlink(%s) failed errno=<%s>", absPathSource, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return (bEverythingOK ? iBytesCopied : PAS_FAILURE) ;
}

/**
 * \brief copy a file (with posibility to rename the copy)
 * \usage : persadmin_copy_file("/Data/mnt-c/shared/public/cached.itz", "/var/Pers/bkup/CACHED.itz")
 *        : content of /Data/mnt-c/shared/public/cached.itz is copied into /var/Pers/bkup/CACHED.itz
 *
 * \param absPathSource         [in] absolute path to the source file
 * \param absPathDestination    [in] absolute path to the destination file
 * \return number of bytes copied, negative value for error
 * TODO: define error codes
 */
sint_t persadmin_copy_file(pconststr_t absPathSource, pconststr_t absPathDestination)
{
    bool_t  bEverythingOK = true ;
    str_t   destFolderPath[PERSADMIN_MAX_PATH_LENGHT] ;
    sint_t  iBytesCopied = 0 ;

    if((NIL == absPathSource) || (NIL == absPathDestination))
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": Invalid params ") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(bEverythingOK)
    {
        if(0 == persadmin_get_folder_path(absPathDestination, destFolderPath, sizeof(destFolderPath)))
        {
            if(0 != persadmin_create_folder(destFolderPath))
            {
                bEverythingOK = false; 
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_create_folder(%s) failed", destFolderPath) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        else
        {
            bEverythingOK = false; 
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_get_folder_path(%s) failed", destFolderPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        struct stat sStatusBuffer;
        int errCode = lstat(absPathSource, &sStatusBuffer);
        if(errCode >= 0)
        {
            if(S_ISLNK(sStatusBuffer.st_mode))
            {
                /* absPathSource is a symbolic link */
                iBytesCopied = persadmin_priv_copy_symlink(absPathSource, absPathDestination) ;
            }
            else
            {
                /* absPathSource is a regular file */
                iBytesCopied = persadmin_priv_copy_regular_file(absPathSource, absPathDestination) ;
            }
        }
    }

    if(bEverythingOK)
    {
        /* duplicate ownership and access rights */
        if(0 > persadmin_priv_duplicate_access_rights(absPathSource, absPathDestination))
        {
            bEverythingOK = false ;
        }
    }

    return (bEverythingOK ? iBytesCopied : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

static sint_t persadmin_priv_duplicate_access_rights(pconststr_t absPathSource, pconststr_t absPathDestination)
{
    sint_t      iErrCode = 0 ;
    struct stat sSrcStat;

    if(0 == lstat(absPathSource, &sSrcStat))
    {
        if( ! S_ISLNK(sSrcStat.st_mode))
        {/* not a symbolic link */
            if(0 > chmod(absPathDestination, sSrcStat.st_mode))
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": chmod(<%s>, %o) errno=<%s>", absPathDestination, sSrcStat.st_mode, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        
        if(iErrCode >= 0)
        {
            if(0 > lchown(absPathDestination, sSrcStat.st_uid, sSrcStat.st_gid))
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": lchown(<%s>, %d, %d) errno=<%s>", absPathDestination, sSrcStat.st_uid, sSrcStat.st_gid, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }
    else
    {
        iErrCode = PAS_FAILURE ;
    }

    return iErrCode ;
}

/**
 * \brief delete a file
 * \usage : persadmin_delete_file("/Data/mnt-c/shared/public/cached.itz")
 *
 * \param absPath               [in] absolute path to the file to be deleted
 * \return positive value: number of bytes deleted; negative value: error
 * TODO: define error codes
 */
sint_t persadmin_delete_file(pconststr_t absPath)
{
    bool_t          bEverythingOK = true ;
    struct stat     sStat;        
    sint_t          iBytesDeleted = 0;    

    if ( 0 == lstat(absPath, &sStat) )
    {
      iBytesDeleted = sStat.st_size;
      if ( 0 != remove(absPath) )
      {
          bEverythingOK = false ;
          iBytesDeleted = 0;
          (void)snprintf(g_msg, sizeof(g_msg), ": remove(%s) errno=<%s>", absPath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
          DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
      }
    }
    else
    {
      (void)snprintf(g_msg, sizeof(g_msg), ": remove(%s) errno=<%s>", absPath, strerror(errno)) ;/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
      DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
      bEverythingOK = false;
    }
    
    return (bEverythingOK ? iBytesDeleted : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


/* if (0 == bufSize) then listing is not done, only the size needed to accomodate the listing is reported */
static sint_t persadmin_list_subfolder(folder_path_s* psFolderPath, pstr_t buffer_out, sint_t bufSize, sint_t * posInBuffer, PersadminFilterMode_e eFilter, bool_t bRecursive, sint_t posInCompletePath, sint_t nestingLevel)
{
    bool_t          bEverythingOK = true ;
    DIR*            pDir;
    struct dirent*  psDirEntry;

    if(nestingLevel++ > PERSADMIN_MAX_NESTING_DEPTH)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), "(%s) too much nesting !!! ", psFolderPath->pAbsPath + psFolderPath->iStartOfRelativePath) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        if(psFolderPath->pAbsPath[posInCompletePath-1] != '/')
        {
            psFolderPath->pAbsPath[posInCompletePath] = '/' ;
            posInCompletePath += 1 ; /* move to the next position */
            psFolderPath->pAbsPath[posInCompletePath] = '\0' ;
        }
    }


    if(bEverythingOK)
    {
        pDir = opendir(psFolderPath->pAbsPath);
        if(NIL == pDir)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": opendir(%s) errno=<%s>", psFolderPath->pAbsPath, strerror(errno));/*DG C8ISQP-MISRA-C:2004 Rule 20.5-SSW_Administrator_0003*/
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }
    
    if(bEverythingOK)
    {
        psDirEntry = readdir (pDir);
        while ((psDirEntry != NIL) && (bEverythingOK))
        {
            bool_t bIsDotDirectory = (0 == strcmp(psDirEntry->d_name, ".")) ;
            bool_t bIsDotDotDirectory = (0 == strcmp(psDirEntry->d_name, "..")) ;
            
            if( (! bIsDotDirectory) && ( ! bIsDotDotDirectory))
            {
                sint_t          iError ;
                struct stat     sStat;
                sint_t          iLenOfDirEntry = (sint_t)strlen(psDirEntry->d_name) ;
                if(posInCompletePath + iLenOfDirEntry < PERSADMIN_MAX_PATH_LENGHT)
                {
                    (void)strcpy(psFolderPath->pAbsPath + posInCompletePath, psDirEntry->d_name) ;
                    iError = lstat(psFolderPath->pAbsPath, &sStat) ;
                    if(iError >= 0)
                    {
                        bool_t bListFile = persadmin_check_dir_entry_against_filter(&sStat, eFilter) ;
                        
                        if(bListFile)
                        {
                            /* list the files */
                            if(0 != bufSize)
                            {
                                /* other way, we are interested only about the size needed to accomodate the listing */

                                /* hardcoded value '1' is used below because paths are separated by '\0' */
                                if( ((posInCompletePath + iLenOfDirEntry - psFolderPath->iStartOfRelativePath) + *posInBuffer) <= bufSize)
                                {
                                    (void)strcpy((buffer_out + (*posInBuffer)), psFolderPath->pAbsPath + psFolderPath->iStartOfRelativePath + 1) ;
                                    *posInBuffer += (posInCompletePath + iLenOfDirEntry - psFolderPath->iStartOfRelativePath)  ;
                                }
                                else
                                {
                                    bEverythingOK = false;
                                    (void)snprintf(g_msg, sizeof(g_msg), ": buffer too small (already reached %d, available %d)!!", (*posInBuffer + iLenOfDirEntry + 1), bufSize) ;
                                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                                }
                            }
                            else
                            {
                                *posInBuffer += (posInCompletePath + iLenOfDirEntry - psFolderPath->iStartOfRelativePath)  ;
                            }
                        }
                        
                        if(bEverythingOK && (bRecursive && S_ISDIR(sStat.st_mode)))
                        {
                            if(0 == persadmin_list_subfolder(psFolderPath, buffer_out, bufSize, posInBuffer, eFilter, bRecursive, posInCompletePath + iLenOfDirEntry, nestingLevel))
                            {
                                psFolderPath->pAbsPath[posInCompletePath] = '\0' ;
                            }
                            else
                            {
                                bEverythingOK = false;
                                (void)snprintf(g_msg, sizeof(g_msg), ": failed for (%s)", psFolderPath->pAbsPath + psFolderPath->iStartOfRelativePath) ;
                                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                                psFolderPath->pAbsPath[posInCompletePath] = '\0' ;
                            }
                        }
                    }
                }
                else
                {
                    bEverythingOK = false ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": path too long (%s)", psFolderPath->pAbsPath) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }                
            }
            psDirEntry = readdir (pDir);
        }
        (void)closedir (pDir);
    }

    return (bEverythingOK ? 0 : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*//*DG C8ISQP-ISQP Metric 7-SSW_Administrator_0004*/

/* it checks that pFolderPath is an absolute path 
   it copies pFolderPath into pFolderPathLocal_out
   if needed, it adds an ending '/' to pFolderPathLocal_out 
   it returns the length (as reported by strlen) of pFolderPathLocal_out, or a negative value for error
*/
static sint_t persadmin_priv_create_folder_path_local(pconststr_t pFolderPath, pstr_t pFolderPathLocal_out, sint_t iSizeOfFolderPathLocal)
{
    sint_t iLenOfFolderPathLocal = PAS_FAILURE ;

    if(pFolderPath[0] != '/')
    {
        (void)snprintf(g_msg, sizeof(g_msg), ": not an absolute path (%s)", pFolderPath) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        sint_t iLenOfFolderPath = snprintf(pFolderPathLocal_out, iSizeOfFolderPathLocal, "%s", pFolderPath) ;
        bool_t bNeedToAddEndingFolderSeparator = ('/' != pFolderPath[iLenOfFolderPath-1]) ;
        if(     (bNeedToAddEndingFolderSeparator && (iSizeOfFolderPathLocal > (iLenOfFolderPath+1)))
            ||  (( ! bNeedToAddEndingFolderSeparator) && (iSizeOfFolderPathLocal > iLenOfFolderPath))  )
        {
            iLenOfFolderPathLocal = iLenOfFolderPath ;
            if(bNeedToAddEndingFolderSeparator)
            {
                pFolderPathLocal_out[iLenOfFolderPathLocal] = '/' ;
                iLenOfFolderPathLocal++ ;
                pFolderPathLocal_out[iLenOfFolderPathLocal] = '\0' ;
            }
        }
        else
        {
            /* pFolderPathLocal_out is too small */
            (void)snprintf(g_msg, sizeof(g_msg), ": buffer too small (%d) vs expected (%d)", 
                    iSizeOfFolderPathLocal, iLenOfFolderPath + 1 + (bNeedToAddEndingFolderSeparator ? 1 : 0)) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }        
    }

    return iLenOfFolderPathLocal ;
}

sint_t persadmin_list_folder_get_size(pconststr_t folderPath, PersadminFilterMode_e eListingMode, bool_t bRecursive)
{
    bool_t          bEverythingOK = true ;
    str_t           rootPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    str_t           absPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    str_t           folderPathLocal[PERSADMIN_MAX_PATH_LENGHT+1] ;
    sint_t          iListingSize = -1 ;    
    folder_path_s   sFolderPath;
    sint_t          iLenOfFolderPathLocal = 0 ;

    /*  init sFolderPath */
    sFolderPath.pRootPath = rootPath;
    sFolderPath.pAbsPath  = absPath;
    sFolderPath.iStartOfRelativePath = 0;

    if(NIL == folderPath)
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        iLenOfFolderPathLocal =  persadmin_priv_create_folder_path_local(folderPath, folderPathLocal, sizeof(folderPathLocal)) ;
        if(iLenOfFolderPathLocal < 0)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_priv_create_folder_path_local(%s) failed", folderPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        if(iLenOfFolderPathLocal < PERSADMIN_MAX_PATH_LENGHT)
        {
            sint_t iPosInBuffer = 0 ;

            (void)strcpy(sFolderPath.pRootPath, folderPathLocal) ;
            (void)strcpy(sFolderPath.pAbsPath, folderPathLocal) ;
            sFolderPath.iStartOfRelativePath = iLenOfFolderPathLocal-1 ;

            if(0 == persadmin_list_subfolder(&sFolderPath, NIL, 0, &iPosInBuffer, eListingMode, bRecursive, iLenOfFolderPathLocal-1, 0))
            {
                iListingSize = iPosInBuffer ;
            }
            else
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_list_subfolder(%s) failed", sFolderPath.pRootPath) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": path too long (%s)", folderPathLocal) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return (bEverythingOK ? iListingSize : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

sint_t persadmin_list_folder(pconststr_t folderPath, pstr_t buffer_out, sint_t bufSize, PersadminFilterMode_e eFilter, bool_t bRecursive)
{
    bool_t          bEverythingOK = true ;
    str_t           rootPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    str_t           absPath[PERSADMIN_MAX_PATH_LENGHT+1] ;
    str_t           folderPathLocal[PERSADMIN_MAX_PATH_LENGHT+1] ;
    sint_t          iListingSize = -1 ;
    folder_path_s   sFolderPath;
    sint_t          iLenOfFolderPathLocal = 0 ;

    /*  init sFolderPath */
    sFolderPath.pRootPath = rootPath;
    sFolderPath.pAbsPath  = absPath;
    sFolderPath.iStartOfRelativePath = 0;


    if( (NIL == folderPath) || (NIL == buffer_out) || (bufSize < 1))
    {
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        iLenOfFolderPathLocal =  persadmin_priv_create_folder_path_local(folderPath, folderPathLocal, sizeof(folderPathLocal)) ;
        if(iLenOfFolderPathLocal < 0)
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_priv_create_folder_path_local(%s) failed", folderPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }
    
    if(bEverythingOK)
    {
        if(iLenOfFolderPathLocal < PERSADMIN_MAX_PATH_LENGHT)
        {
            sint_t posInBuffer = 0 ;

            (void)strcpy(sFolderPath.pRootPath, folderPathLocal) ;
            (void)strcpy(sFolderPath.pAbsPath, folderPathLocal) ;
            sFolderPath.iStartOfRelativePath = iLenOfFolderPathLocal-1 ;

            if(0 == persadmin_list_subfolder(&sFolderPath, buffer_out, bufSize, &posInBuffer, eFilter, bRecursive, iLenOfFolderPathLocal-1, 0))
            {
                iListingSize = posInBuffer ;
            }
            else
            {
                bEverythingOK = false ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_list_subfolder(%s) failed", sFolderPath.pRootPath) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        else
        {
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": path too long (%s)", folderPathLocal) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return (bEverythingOK ? iListingSize : PAS_FAILURE) ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


/**
 * \brief list the content of a folder
 *    - the buffer needed to accomodate the list is allocated dynamically during the call)
 *    - the caller has to deallocate the list buffer
 *
 * \param folderPath            [in]  absolute path to the folder to be listed
 * \param ppBuffer_out_free_me  [out] where the list is provided ; entries are relative to folderPath and separated by '\0'
 * \param eFilter               [in]  specify what to list (see PersadminFilterMode_e)
 * \param bRecursive            [in]  if true, a recursive listing is performed
 * \return positive value - the size of data passed in ppBuffer_out_free_me, negative - error;
 * \note in case of positive value (>0) returned, you have to call free(*ppBuffer_out_free_me) when you finished with the list
 * TODO: define error codes
 */
sint_t persadmin_list_folder__dyn(pconststr_t folderPath, pstr_t* ppBuffer_out_free_me, PersadminFilterMode_e eFilter, bool_t bRecursive)
{
    sint_t iRetVal = 0 ;
    sint_t iListSize = 0 ;

    if( (NIL == folderPath) || (NIL == ppBuffer_out_free_me) )
    {
        iRetVal = PAS_FAILURE_INVALID_PARAMETER ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal >= 0)
    {
        iListSize = persadmin_list_folder_get_size(folderPath, eFilter, bRecursive) ;
        if(iListSize > 0)
        {
            *ppBuffer_out_free_me = malloc(iListSize) ;
            if(NIL == *ppBuffer_out_free_me)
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
        sint_t iErrCode = persadmin_list_folder(folderPath, *ppBuffer_out_free_me, iListSize, eFilter, bRecursive);
        if(iListSize != iErrCode)
        {
            iRetVal = (iErrCode >= 0) ? PAS_FAILURE : iErrCode ;
        }
    }

    if( (iRetVal < 0) && (NIL != *ppBuffer_out_free_me))
    {
        free(*ppBuffer_out_free_me) ;
        *ppBuffer_out_free_me = NIL ;
    }

    return iRetVal >= 0 ? iListSize : iRetVal ;
}


sint_t persadmin_get_folder_size( pconststr_t folderPath )
{
    sint_t iFolderSize = 0 ;
    bool_t bEverythingOK = true ;
    str_t completePathFilename[PERSADMIN_MAX_PATH_LENGHT+1] ;
    pstr_t pFilesList = NIL ;
    sint_t iSizeOfFilesList = 0 ;

    /* check param */
    if(NIL == folderPath)
    {
        iFolderSize = PAS_FAILURE_INVALID_PARAMETER ;
        bEverythingOK = false ;
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    else
    {
        /* check that folder path is valid */
        if(0 > persadmin_check_if_file_exists((pstr_t)folderPath, true))
        {
            iFolderSize = PAS_FAILURE_INVALID_PARAMETER ;
            bEverythingOK = false ;
            (void)snprintf(g_msg, sizeof(g_msg), ": Folder <<%s>> not found", folderPath) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK)
    {
        /* get the size of the buffer needed to accommodate the list with all the files in the folder (recursive)
         * the list contains the (relative path + filename) for each file */
        iSizeOfFilesList = persadmin_list_folder_get_size(folderPath, PersadminFilterFilesRegular, true) ;
        if(iSizeOfFilesList > 0)
        {
            /* allocate the buffer where the list will be created */
             pFilesList = (pstr_t)malloc(iSizeOfFilesList);
             if(NIL == pFilesList)
             {
                 bEverythingOK = false ;
                 iFolderSize = PAS_FAILURE_OUT_OF_MEMORY ;
                 (void)snprintf(g_msg, sizeof(g_msg), ": malloc(%d) failed", iSizeOfFilesList) ;
                 DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
             }
        }
        else
        {
            if(iSizeOfFilesList < 0)
            {
                bEverythingOK = false ;
                iFolderSize = iSizeOfFilesList ;
                (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_list_folder_get_size(%s) failed err=(%X)", folderPath, iFolderSize) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
            /* for iSizeOfFilesList==0, nothing to do;
             * iFolderSize = 0 will be returned */
        }
    }

    if(bEverythingOK && (iSizeOfFilesList > 0))
    {
        /* we have the buffer needed to accommodate the list with all the files in the folder (recursive)
         * now fill the buffer with the list contains the (relative path + filename) for each file */
        sint_t iSizeTemp = persadmin_list_folder(folderPath, pFilesList, iSizeOfFilesList, PersadminFilterFilesRegular, true) ;
        if(iSizeTemp != iSizeOfFilesList)
        {
            bEverythingOK = false ;
            iFolderSize = (iSizeTemp < 0) ? iSizeTemp : PAS_FAILURE ;
            (void)snprintf(g_msg, sizeof(g_msg), ": persadmin_list_folder(%s) returned=(%d) - expected (%d)", folderPath, iSizeTemp, iSizeOfFilesList) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(bEverythingOK && (iSizeOfFilesList > 0))
    {
        /* pFilesList contains the relative paths of all the files
         * for each file:
         *     - build the complete(absolute) path
         *     - get size and add it to cumulative size
         */
        sint_t iPosInList = 0 ;
        sint_t iOffsetRelativePath ;

        (void)strncpy(completePathFilename, folderPath, sizeof(completePathFilename)-1);
        iOffsetRelativePath = strlen(completePathFilename) ;
        if('/' != completePathFilename[iOffsetRelativePath-1])
        {
            completePathFilename[iOffsetRelativePath] = '/' ;
            iOffsetRelativePath++ ;
        }

        while(bEverythingOK && (iPosInList < iSizeOfFilesList))
        {
            pstr_t pCurrentRelativePathFilename = pFilesList + iPosInList ;
            sint_t iSizeOfCurrentRelativePathFilename = strlen(pCurrentRelativePathFilename) ;
            sint_t iSizeOfCurrentFile ;

            (void)strncpy(&completePathFilename[iOffsetRelativePath], pCurrentRelativePathFilename, (sizeof(completePathFilename) - iOffsetRelativePath)) ;
            iSizeOfCurrentFile = persadmin_priv_get_file_size(completePathFilename) ;
            if(iSizeOfCurrentFile >= 0)
            {
                iFolderSize += iSizeOfCurrentFile ;
            }
            else
            {
                bEverythingOK = false ;
                iFolderSize = PAS_FAILURE ;
                break ;
            }

            iPosInList += (iSizeOfCurrentRelativePathFilename + 1) ; /* 1 <=> '\0' */
        }
    }

    if(NIL != pFilesList)
    {
        free(pFilesList);
    }

    return iFolderSize ;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/

static sint_t persadmin_priv_get_file_size( pconststr_t absPathFileName )
{
    sint_t      iFileSize = 0;
    struct stat sStat;

    if ( stat( absPathFileName, & sStat ) == 0 )
    {
        iFileSize = (sint_t)sStat.st_size;//TODO: see if uint_t is enough ->st_size is long
    }
    else
    {
        iFileSize = PAS_FAILURE ;
    }

    return iFileSize;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/


bool_t persadmin_check_for_same_file_content(pconststr_t file1Path, pconststr_t file2Path)
{
    uint64_t     file1Size    = 0;
    uint64_t     file2Size    = 0;
    uint8_t      *file1Buff    = NULL;
    uint8_t      *file2Buff    = NULL;
    struct stat  fileInfo;

    int            handleFile1 = -1;    // invalid file handle
    int            handleFile2 = -1;    // invalid file handle

    bool_t bFile1Exists = false ;
    bool_t bFile2Exists = false ;

    if((NIL == file1Path) && (NIL == file2Path))
    {
        (void)snprintf(g_msg, sizeof(g_msg), ": invalid params") ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        return false;
    }

    if(0 <= persadmin_check_if_file_exists(file1Path, false))
    {
        bFile1Exists = true ;
    }
    if(0 <= persadmin_check_if_file_exists(file2Path, false))
    {
        bFile2Exists = true ;
    }
    if((false == bFile1Exists) && (false == bFile2Exists))
    {
        /* none of the files exist => the caller did not check
           anyway, let's assume that the inexistent contents are identical */
        (void)snprintf(g_msg, sizeof(g_msg), ":WARNING both <%s> and <%s> not found", file1Path, file2Path) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        return true ;
    }

    /* check if the files have the same sizes */
    (void)memset(&fileInfo, 0, sizeof(fileInfo));
    if ( stat( file1Path, & fileInfo ) == 0 )
    {
        file1Size = (uint64_t)fileInfo.st_size;

        (void)memset(&fileInfo, 0, sizeof(fileInfo));
        if ( stat( file2Path, & fileInfo ) == 0 )
        {
            file2Size = (uint64_t)fileInfo.st_size;
        }
        else
        {
            (void)snprintf(g_msg, sizeof(g_msg), ":failed to get size for <%s>", file2Path) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            return false;
        }
    }
    else
    {
        (void)snprintf(g_msg, sizeof(g_msg), ":failed to get size for <%s>", file1Path) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        return false;
    }

    if(file1Size != file2Size)
    {
        return false;
    }

    /* check if the file content matches */
    handleFile1 = open (file1Path, O_RDONLY);
    if(handleFile1 < 0)    // invalid file handle
    {
        (void)snprintf(g_msg, sizeof(g_msg), ":Failed opening file <%s>", file1Path) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        return false;
    }
    else
    {
        handleFile2 = open (file2Path, O_RDONLY);
        if(handleFile2 < 0)    // invalid file handle
        {
            (void)snprintf(g_msg, sizeof(g_msg), ":Failed opening file <%s>", file2Path) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            (void)close (handleFile1);
            return false;
        }
    }

    /* map file1 to memory */
    file1Buff = mmap(    NIL,
                        (size_t)file1Size,
                        PROT_READ,
                        MAP_PRIVATE,
                        handleFile1,
                        0);

    if(MAP_FAILED == file1Buff)
    {

        (void)snprintf(g_msg, sizeof(g_msg), ":Failed mapping file <%s>", file1Path) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        (void)close (handleFile1);
        (void)close (handleFile2);
        return false;
    }
    else
    {
        /* map file2 to memory */
        file2Buff = mmap(    NIL,
                            (size_t)file2Size,
                            PROT_READ,
                            MAP_PRIVATE,
                            handleFile2,
                            0);

        if(MAP_FAILED == file2Buff)
        {
            (void)snprintf(g_msg, sizeof(g_msg), ":Failed mapping file <%s>", file2Path) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            (void)munmap (file1Buff, (size_t)file1Size);
            (void)close (handleFile1);
            (void)close (handleFile2);
            return false;
        }
    }

    /* compare file contents in memory */
    if(0 != memcmp(file1Buff, file2Buff, (size_t)file1Size))
    {
        (void)munmap (file1Buff, (size_t)file1Size);
        (void)munmap (file2Buff, (size_t)file2Size);

        (void)close (handleFile1);
        (void)close (handleFile2);
        return false;
    }

    (void)munmap (file1Buff, (size_t)file1Size);
    (void)munmap (file2Buff, (size_t)file2Size);

    (void)close (handleFile1);
    (void)close (handleFile2);

    return true;
}/*DG C8ISQP-ISQP Metric 10-SSW_Administrator_0001*/



/**
 * \brief Sets(changes) the access rights for a file/folder
 *
 * \param pathname         [in]  absolute path to the folder/file
 * \param user_ownership   [in]  depending on the value of bUserIDbased this buffer can store either the ID or the name of the user
 * \param group_ownership  [in]  depending on the value of bGroupIDbased this buffer can store either the ID or the name of the group
 * \param bUserIDbased     [in]  indicates whether there is a userID which can be used directly or it must be obtained from /etc/passwd file using user name
 * \param bGroupIDbased    [in]  indicates whether there is a groupID which can be used directly or it must be obtained from /etc/group file using group name
 * \param mode             [in]  see mode_t
 * \return positive value for success, or negative for error;
 */
sint_t persadmin_setAccessRightsForFile(pconststr_t pathname, pconststr_t user_ownership, pconststr_t group_ownership, bool_t bUserIDbased, bool_t bGroupIDbased, mode_t mode)
{
    sint_t          iErrCode = 0 ;
    uid_t           userID = 0 ;
    gid_t           groupID = 0 ;

    if(     (NIL == pathname) 
        ||  (NIL == user_ownership)
        ||  (NIL == group_ownership))
    {
        iErrCode = PAS_FAILURE_INVALID_PARAMETER ;
    }
    else
    {
        struct stat sStat;

        if (0 != lstat(pathname, &sStat))
        {
            iErrCode = PAS_FAILURE_NOT_FOUND ;
            (void)snprintf(g_msg, sizeof(g_msg), ": lstat(%s) errno=<%s>", pathname, strerror(errno)) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }


    if(iErrCode >= 0)
    {
        if(true == bUserIDbased)
        {
            /* userID is provided directly within ownershipConfiguration.json file */
            userID = (unsigned int)atoi(user_ownership);
        }
        else
        {
            /* get user_id from user_ownership */
            struct passwd * psPasswd = getpwnam(user_ownership);
            if(NIL != psPasswd)
            {
                userID = psPasswd->pw_uid ;
            }
            else
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": getpwnam(%s) errno=<%s>", user_ownership, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }
    
    if(iErrCode >= 0)
    {
        if(true == bGroupIDbased)
        {
            /* groupID is provided directly within ownershipConfiguration.json file */
            groupID = (unsigned int)atoi(group_ownership);
        }
        else
        {
            /* get group_id from group_ownership */
            struct group * psGroup = getgrnam(group_ownership);
            if(NIL != psGroup)
            {
                groupID = psGroup->gr_gid ;
            }
            else
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": getgrnam(%s) errno=<%s>", group_ownership, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }

    if(iErrCode >= 0)
    {
        iErrCode = persadmin_check_if_file_is_symbolic_link(pathname) ;
        if(0 == iErrCode)
        {/* not a symbolic link */
            if(0 > chmod(pathname, mode))
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": chmod(<%s>, %o) errno=<%s>", pathname, mode, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }
    
    if(iErrCode >= 0)
    {
        if(0 > lchown(pathname, userID, groupID))
        {
            iErrCode = PAS_FAILURE ;
            (void)snprintf(g_msg, sizeof(g_msg), ": lchown(<%s>, %d, %d) errno=<%s>", pathname, userID, groupID, strerror(errno)) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return iErrCode ;
}

/**
 * \brief Sets(changes) the access rights for the folder and all its subfolders and files
 *
 * \param folderPathname   [in]  absolute path to the folder
 * \param user_ownership   [in]  depending on the value of bUserIDbased this buffer can store either the ID or the name of the user
 * \param group_ownership  [in]  depending on the value of bGroupIDbased this buffer can store either the ID or the name of the group
 * \param bUserIDbased     [in]  indicates whether there is a userID which can be used directly or it must be obtained from /etc/passwd file using user name
 * \param bGroupIDbased    [in]  indicates whether there is a groupID which can be used directly or it must be obtained from /etc/group file using group name
 * \param mode             [in]  see mode_t
 * \return positive value for success, or negative for error;
 */
sint_t persadmin_setAccessRightsForFolderRecursive(pconststr_t folderPathname, pconststr_t user_ownership, pconststr_t group_ownership, bool_t bUserIDbased, bool_t bGroupIDbased, mode_t mode)
{
    sint_t          iErrCode = 0 ;
    uid_t           userID = 0 ;
    gid_t           groupID = 0 ;
    sint_t          iListSize = 0 ;
    pstr_t          pList = NIL ;

    if(     (NIL == folderPathname) 
        ||  (NIL == user_ownership)
        ||  (NIL == group_ownership))
    {
        iErrCode = PAS_FAILURE_INVALID_PARAMETER ;
    }
    else
    {
        if(0 > persadmin_check_if_file_exists(folderPathname, true))
        {
            iErrCode = PAS_FAILURE_NOT_FOUND ;
        }
    }

    if(iErrCode >= 0)
    {
        if(true == bUserIDbased)
        {
            /* userID is provided directly within ownershipConfiguration.json file */
            userID = (unsigned int)atoi(user_ownership);
        }
        else
        {
            /* get user_id from user_ownership */
            struct passwd * psPasswd = getpwnam(user_ownership);
            if(NIL != psPasswd)
            {
                userID = psPasswd->pw_uid ;
            }
            else
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": getpwnam(%s) errno=<%s>", user_ownership, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }
    
    if(iErrCode >= 0)
    {
        if(true == bGroupIDbased)
        {
            /* groupID is provided directly within ownershipConfiguration.json file */
            groupID = (unsigned int)atoi(group_ownership);
        }
        else
        {
            /* get group_id from group_ownership */
            struct group * psGroup = getgrnam(group_ownership);
            if(NIL != psGroup)
            {
                groupID = psGroup->gr_gid ;
            }
            else
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": getgrnam(%s) errno=<%s>", group_ownership, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }

    if(iErrCode >= 0)
    {
        /* apply for folder */
        iErrCode = persadmin_check_if_file_is_symbolic_link(folderPathname) ;
        if(0 == iErrCode)
        {/* not a symbolic link */
            if(0 > chmod(folderPathname, mode))
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": chmod(<%s>, %o) errno=<%s>", folderPathname, mode, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        if(iErrCode >= 0)
        {
            if(0 > lchown(folderPathname, userID, groupID))
            {
                iErrCode = PAS_FAILURE ;
                (void)snprintf(g_msg, sizeof(g_msg), ": lchown(<%s>, %d, %d) errno=<%s>", folderPathname, userID, groupID, strerror(errno)) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }

    if(iErrCode >= 0)
    {
        /* get the list of files/subfolders in */
        iListSize = persadmin_list_folder_get_size(folderPathname, PersadminFilterAll, true);
        if(iListSize > 0)
        {
            pList = (pstr_t)malloc(iListSize);
            if(NIL != pList)
            {
                iErrCode = persadmin_list_folder(folderPathname, pList, iListSize, PersadminFilterAll, true);
            }
            else
            {
                iErrCode = PAS_FAILURE_OUT_OF_MEMORY ;
            }
        }
        else
        {
            iErrCode = iListSize ;
        }
    }

    if(iErrCode >= 0)
    {
        str_t   curFilename[PERSADMIN_MAX_PATH_LENGHT];
        sint_t  iPosInList = 0 ;
        sint_t  iLenCurrentItem ;
        while( (iPosInList < iListSize) && (iErrCode >= 0))
        {
            iLenCurrentItem = strlen(pList + iPosInList);
            snprintf(curFilename, sizeof(curFilename), "%s/%s", folderPathname, (pList + iPosInList) );
            iErrCode = persadmin_check_if_file_is_symbolic_link(curFilename) ;
            if(0 == iErrCode)
            {/* not a symbolic link */
                if(0 > chmod(curFilename, mode))
                {
                    iErrCode = PAS_FAILURE ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": chmod(<%s>, %o) errno=<%s>", curFilename, mode, strerror(errno)) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            if(iErrCode >= 0)
            {
                if(0 > lchown(curFilename, userID, groupID))
                {
                    iErrCode = PAS_FAILURE ;
                    (void)snprintf(g_msg, sizeof(g_msg), ": lchown(<%s>, %d, %d) errno=<%s>", curFilename, userID, groupID, strerror(errno)) ;
                    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
                }
            }
            iPosInList += (iLenCurrentItem + 1) ; /* 1 <=> '\0' */
        }
    }

    if(NIL != pList)
    {
        free(pList);
    }

    return iErrCode ;
}

/**
 * \brief Performs an fsync() on the file handler for the file and the directory that contains the file
 *        Be sure that you don't have a file handle opened to pFilePathName, before you call this function
 * \param pFilePathName   [in]  the path to the file to sync
 * \return positive value for success, or negative for error;
 */
sint_t persadmin_syncFile(pconststr_t pFilePathName)
{
    str_t filePathName_clone[PERS_ORG_MAX_LENGTH_PATH_FILENAME];
    pstr_t     dirpathname = NULL ;
    sint_t fdDir = -1;
    sint_t fdFile = -1;
    sint_t iErrCode = 0;

    (void)snprintf(filePathName_clone, sizeof(filePathName_clone), "%s", pFilePathName);
    dirpathname = dirname(filePathName_clone);

    /* open the file*/
    fdFile = open(pFilePathName, O_RDONLY);
    if (fdFile >= 0)
    {
        /*sync the file*/
        if (0 > fsync(fdFile))
        {
            iErrCode = PAS_FAILURE;
            (void)snprintf(g_msg, sizeof(g_msg), ":fsync(%d) errno=<%s>", fdFile, strerror(errno)) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,DLT_STRING(__FUNCTION__),DLT_STRING(g_msg));
        }
    }
    else
    {
        iErrCode = PAS_FAILURE;
        (void)snprintf(g_msg, sizeof(g_msg), ":open(%s) errno=<%s>", pFilePathName, strerror(errno)) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,DLT_STRING(__FUNCTION__),DLT_STRING(g_msg));
    }

    /*open the directory*/
    fdDir = open(dirpathname, O_RDONLY | O_DIRECTORY);
    if(fdDir >= 0)
    {
        /*sync the directory*/
        if(0 > fsync(fdDir))
        {
            iErrCode = PAS_FAILURE;
            (void)snprintf(g_msg, sizeof(g_msg), ":fsync(%d) errno=<%s>", fdDir, strerror(errno)) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,DLT_STRING(__FUNCTION__),DLT_STRING(g_msg));
        }
    }
    else
    {
        iErrCode = PAS_FAILURE;
        (void)snprintf(g_msg, sizeof(g_msg), ":open(%s) errno=<%s>", dirpathname, strerror(errno)) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,DLT_STRING(__FUNCTION__),DLT_STRING(g_msg));
    }

    if(fdDir >= 0)
    {
        /*close the fd for the directory*/
        close(fdDir);
    }

    if (fdFile >= 0)
    {
        /*close the fd for the file*/
        close(fdFile);
    }

    (void)snprintf(g_msg, sizeof(g_msg), "- %s %s", pFilePathName,
            (iErrCode >= 0) ? "synced " : " failed to sync ");
    DLT_LOG(persAdminSvcDLTCtx, (iErrCode >= 0) ? DLT_LOG_VERBOSE  : DLT_LOG_ERROR,DLT_STRING(__FUNCTION__),DLT_STRING(g_msg));

    return ((iErrCode >= 0) ? PAS_SUCCESS : PAS_FAILURE) ;
}