/*********************************************************************************************************************
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* Author: Ionut.Ieremie@continental-corporation.com
*
* Small tool (only for development purpose) to access (part of) functionality provided by Persistence Administrator.
* To be used until SWL will be available.
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author    Version  Reason
* 2014-07-29 uid65835           OSRB_Dpk#257: OSRB findings
* 2014.03.31 uidl9757  3.2.1.0  CSP_WZ#9782:   persadmin_tool shall return EXIT_FAILURE in case of error
* 2014.03.08 uidl9757  3.2.0.0  CSP_WZ#9141:   persadmin_tool to show error codes in an understandable format
* 2014.02.07 uidl9757  3.1.0.0  CSP_WZ#8463:   Add support for relative paths
* 2014.02.03 uidl9757  3.0.0.1  CSP_WZ#8463:   Fix review finding.
* 2014.02.01 uidl9757  3.0.0.0  CSP_WZ#8463:   Changed command format to allow autocomplete for path
*                                              Removed DLT related info from console traces
* 2013.12.05 uidl9757  2.0.0.0  CSP_WZ#5263:   Reworked
* 2013.11.27 uidl9757  1.0.0.5  Joem_Sgp#22:   Some info is incorrect
* 2013.11.26 uidl9757  1.0.0.4  CSP_WZ#5263:   Fixed bug in PASTOOL_CMD_RESTORE
* 2013.11.12 uidl9757  1.0.0.3  CSP_WZ#5747:   Added version and copyright message
* 2013.11.04 uidl9757  1.0.0.2  CSP_WZ#5747:   Persistence:Optimize Key-Data management
* 2013.09.19 uidl9757  1.0.0.1  CSP_WZ#5759:   Add support for "restore"
* 2013.05.28 uidl9757  1.0.0.0  CSP_WZ#12152:  Created
*
**********************************************************************************************************************/

#include "persComTypes.h"
#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "libgen.h"
#include "malloc.h"
#include "errno.h"
#include "persistence_admin_service.h"
#include <dlt.h>

#define LT_HDR                          "[Persadmin_Tool]:"
DLT_DECLARE_CONTEXT                      (persadminToolDLTCtx);

/* traces has to be seen both in DLT and console */
#define PAST_LOG(loglevel, msg) \
    DLT_LOG(persadminToolDLTCtx, loglevel, DLT_STRING(LT_HDR), DLT_STRING(msg)); \
    printf("%s%s\n", LT_HDR, msg)

#define PERSADMIN_TOOL_VERSION_INFO "3.1.2.0 - modified by IIE 20140331"


typedef struct
{
    pstr_t      pCmdName ;
    pstr_t      apIdArg[5] ; /* maximum 5 arguments */
}pastool_cmd_spec_s ;

static pastool_cmd_spec_s asCmdSpec[] =
{
/* persAdminDataBackupCreate(PersASSelectionType_e type, const char* backup_name, const char* applicationID, unsigned int user_no, unsigned int seat_no) */
    {"backup",          {"-t",      "-p",       "-a",       "-un",      "-sn"}},
/* persAdminDataBackupRecovery(PersASSelectionType_e type, const char* backup_name, const char* applicationID, unsigned int user_no, unsigned int seat_no) */
    {"recovery",        {"-t",      "-p",       "-a",       "-un",      "-sn"}},
/* persAdminDataFolderExport(PersASSelectionType_e type, const char* dst_folder) */
    {"export",          {"-t",      "-p",       NIL,        NIL,        NIL}},
/* persAdminDataFolderImport(PersASSelectionType_e type, const char* src_folder) */
    {"import",          {"-t",      "-p",       NIL,        NIL,        NIL}},
/* persAdminResourceConfigAdd(const char* resource_file) */        
    {"install",         {"-p",      NIL,        NIL,        NIL,        NIL}},
/* persAdminUserDataCopy(unsigned int src_user_no, unsigned int src_seat_no, unsigned int dest_user_no, unsigned int dest_seat_no) */
    {"userDataCopy",    {"-sun",    "-ssn",     "-dun",     "-dsn",     NIL}},
/* persAdminUserDataDelete(unsigned int user_no, unsigned int seat_no) */
    {"userDataDelete",  {"-un",     "-sn",      NIL,        NIL,        NIL}},
/* persAdminDataRestore(PersASSelectionType_e type, PersASDefaultSource_e defaultSource, const char* applicationID, unsigned int user_no, unsigned int seat_no) */
    {"restore",         {"-t",      "-rt",      "-a",       "-un",      "-sn"}},
/* persAdminConvertToNewDbFormat(void) */
    {"convert",         {NIL,       NIL,        NIL,        NIL,        NIL}}
};

typedef enum
{
    PASTOOL_ARG_TYPE_STRING = 0,
    PASTOOL_ARG_TYPE_INT,
    PASTOOL_ARG_TYPE_VOID,
}pastool_arg_type_e ;

typedef struct
{
    bool_t              bIsSet ;                  /* is set to true if the argument is parsed correctly */
    const str_t*        pIdentifier ;             /* e.g. "-c" for command*/
    const str_t*        pIdentifierAlias ;        /* e.g. "-cmd" for command*/
    pastool_arg_type_e  eArgType ;
    str_t               stringValue[256] ;
    sint_t              intValue ;
}pastool_arg_specifier_s ;

static pastool_arg_specifier_s asArgSpecifiers[] =
{
    {false,     "-h",       "-help",            PASTOOL_ARG_TYPE_VOID,      {0},    0},
    {false,     "-c",       "-cmd",             PASTOOL_ARG_TYPE_STRING,    {0},    0},
    /* don't change before this line */
    {false,     "-p",       "-path",            PASTOOL_ARG_TYPE_STRING,    {0},    0},
    {false,     "-t",       "-type",            PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-a",       "-app",             PASTOOL_ARG_TYPE_STRING,    {0},    0},
    {false,     "-un",      "-user_no",         PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-sn",      "-seat_no",         PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-sun",     "-src_user_no",     PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-ssn",     "-src_seat_no",     PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-dun",     "-dest_user_no",    PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-dsn",     "-dest_seat_no",    PASTOOL_ARG_TYPE_INT,       {0},    0},
    {false,     "-rt",      "-restore_type",    PASTOOL_ARG_TYPE_STRING,    {0},    0}
};


static char g_msg[512] ;

static bool_t   pastool_parseArguments(int argc, char *argv[]);
static void     pastool_printHelp(void) ;
static void     pastool_printArguments(void) ;
static bool_t   pastool_executeCommand(void) ;
static bool_t   pastool_checkArgs(pastool_cmd_spec_s* psCmdSpec) ;
static bool_t   pastool_checkArgs(pastool_cmd_spec_s* psCmdSpec) ;
static int      pastool_getIntValForArg(pstr_t pArg) ;
static pstr_t   pastool_getStrValForArg(pstr_t pArg) ;
static bool_t   pastool_isKnownCommand(pstr_t pCommandName);
static bool_t   pastool_getAbsolutePath(pconststr_t pRelPath, pstr_t pAbsPath_out, sint_t iBufSize);
static pstr_t   pastool_getErrorCodeAsString(int errcode);

static bool_t pastool_parseArguments(int argc, char *argv[])
{
    bool_t bCanContinue = true ;
    int iNumberOfArguments = argc ;
    int i ;    

    for(i = 1 ; i < (iNumberOfArguments-1) ; i++) /* -1 because argv[i+1] argument is also accessed*/
    {
        int iIndexInArgSpec = 0 ;
        for(iIndexInArgSpec = 0 ; iIndexInArgSpec < sizeof(asArgSpecifiers)/sizeof(asArgSpecifiers[0]) ; iIndexInArgSpec++)
        {
            
            if(     (0 == strcmp(argv[i], asArgSpecifiers[iIndexInArgSpec].pIdentifier))
                ||  (0 == strcmp(argv[i], asArgSpecifiers[iIndexInArgSpec].pIdentifierAlias))  )
            {
                switch(asArgSpecifiers[iIndexInArgSpec].eArgType)
                {
                    case PASTOOL_ARG_TYPE_STRING:
                    {
                        /* argv[i+1] contains the value for parameter in argv[i]*/
                        snprintf(asArgSpecifiers[iIndexInArgSpec].stringValue, sizeof(asArgSpecifiers[iIndexInArgSpec].stringValue), "%s", argv[i+1]) ;
                        break ;
                    }
                    case PASTOOL_ARG_TYPE_INT:
                    {
                        /* argv[i+1] contains the value for parameter in argv[i]*/
                        if(1 != sscanf(argv[i+1], "%d", (int*)&asArgSpecifiers[iIndexInArgSpec].intValue))
                        {
                            snprintf(g_msg, sizeof(g_msg), "%s: failed to extract int from <%s>", __FUNCTION__, argv[i+1]) ;
                            PAST_LOG(DLT_LOG_ERROR, g_msg) ;
                            bCanContinue = false ;
                        }
                        break ;
                    }
                    case PASTOOL_ARG_TYPE_VOID:
                    {
                        /* nothing to do */
                        break ;
                    }
                    default:
                    {
                        bCanContinue = false ;
                        break ;
                    }
                }

                if(bCanContinue)
                {
                    asArgSpecifiers[iIndexInArgSpec].bIsSet = true ;
                    break ;
                }
            }            
        }
    }

    if(     (argc < 2)
         || (true == asArgSpecifiers[0].bIsSet) /* "-h" */
         || (false == asArgSpecifiers[1].bIsSet) /* "-c" */
         )
    {
        bCanContinue = false ;
    }

    return bCanContinue ;
}

static void pastool_printHelp(void)
{
    sint_t iLineIndex = 0 ;
    pstr_t apHelpInfo[] =
    {
        "",
        "Copyright (C) 2013",
        "Continental Automotive GmbH",
        "Alle Rechte vorbehalten. All Rights Reserved.",
        "The reproduction, transmission or use of this document or its contents",
        "is not permitted without express written authority. Offenders will",
        "be liable for damages. All rights, including rights created by patent",
        "grant or registration of a utility model or design, are reserved.",
        "",
        "NAME",
        "   persadmin_tool - a tool to work with Persistence Administrator Service",
        "VERSION",
        "   "PERSADMIN_TOOL_VERSION_INFO,
        "SYNOPSYS",
        "   persadmin_tool [ARGS]",
        "LIST OF OPTIONS",
        "   -h    -help",
        "       display this info",
        "   -c    -cmd",
        "       to specify the command - mandatory for all requests",
        "       available commands:"
        "           backup recovery export import install",
        "           userDataCopy userDataDelete restore convert",
        "   -p    -path",
        "       to specify the path to a file or folder",
        "   -t    -type",
        "       to specify the type of backup/recovery/export/import",
        "       0  : select all data/files: (node+user)->(application+shared)",
        "       1  : select user data/files: (user)->(application+shared)",
        "       2  : select application data/files: (application)->(node+user)",
        "   -a    -app",
        "       to specify the application",
        "   -un   -user_no",
        "       to specify user number (1 to 4 or -1 for all users)",
        "   -sn   -seat_no",
        "       to specify seat number (1 to 4 or -1 for all seats)",
        "   -dun  -dest_user_no",
        "       to specify destination user number (1 to 4 or -1 for all users)",
        "   -dsn  -dest_seat_no",
        "       to specify destination seat number (1 to 4 or -1 for all seats)",
        "   -rt   -restore_type",
        "       to specify the type of restore",
        "       FactoryDefault : restore to factory settings",
        "       ConfigDefault  : restore to configurable default (e.g. dealer settings)",
        "EXAMPLES",
        "   persadmin_tool -h",
        "       to display this info",
        "   persadmin_tool -c backup -t 2 -p /tmp/backup/MyApp_bkup.tar.gz -a MyApp -un 2 -sn -1",
        "       to backup the user 2's data for MyApp",
        "   persadmin_tool -c backup -t 0 -p /tmp/backup/alldata_bkup.tar.gz -a WhateverYouWant -un 2 -sn -1",
        "       to backup the complete data (applications/groups/public)",
        "       -a, -un and -sn are ignored if -t==0, but you have to provide values for them !",
        "   persadmin_tool -c recovery -t 2 -p /tmp/backup/MyApp_bkup.tar.gz -a MyApp -un 1 -sn 1",
        "       to recover the application data for MyApp user_no=1 seat_no=1",
        "       using MyApp_bkup.tar.gz (generated during backup)",
        "   persadmin_tool -c export -t 0 -p /tmp/export",
        "       to export complete data (applications, groups, public) into /tmp/export",
        "   persadmin_tool -c import -t 0 -p /tmp/export",
        "       to import data (applications, groups, public) from the output of a previous export",
        "   persadmin_tool -c install -p /tmp/OVIP_PSA_ALL_ResourceInstallation_20131116_065824.tar.gz",
        "       to setup persistence according to /tmp/OVIP_PSA_ALL_ResourceInstallation_20131116_065824.tar.gz",
        "   persadmin_tool -c userDataCopy -sun 1 -ssn -1 -dun 2 -dsn -1",
        "       to copy/replicate the user 1's data into user 2",
        "   persadmin_tool -c userDataDelete -un 1 -sn -1",
        "       to delete the user 1's data (all seats)",
        "   persadmin_tool -c restore -t 2 -rt FactoryDefault -a MyApp -un -1 -sn 1",
        "       to restore to factory default data for MyApp",
        "   persadmin_tool -c restore -t 1 -rt FactoryDefault -a \"\" -un 2 -sn -1",
        "       to restore user 2's data to factory default for all applications in the system",
        "   persadmin_tool -c convert",
        "       to initiate transition in case of change of the DB engine",
        ""
    };

    for(iLineIndex = 0 ; iLineIndex < sizeof(apHelpInfo)/sizeof(apHelpInfo[0]) ; iLineIndex++)
    {
        PAST_LOG(DLT_LOG_INFO, apHelpInfo[iLineIndex]) ;
    }

}

static void pastool_printArguments(void)
{
    sint_t i ;
    snprintf(g_msg, sizeof(g_msg), "Called with:") ;
    PAST_LOG(DLT_LOG_INFO, g_msg) ;

    for(i = 0 ; i < sizeof(asArgSpecifiers)/sizeof(asArgSpecifiers[0]) ; i++)
    {
        if(asArgSpecifiers[i].bIsSet)
        {
            switch(asArgSpecifiers[i].eArgType)
            {
                case PASTOOL_ARG_TYPE_STRING:
                {
                    snprintf(g_msg, sizeof(g_msg), "- - - %15s=<%s>", asArgSpecifiers[i].pIdentifierAlias, asArgSpecifiers[i].stringValue) ;
                    break ;
                }
                case PASTOOL_ARG_TYPE_INT:
                {
                    snprintf(g_msg, sizeof(g_msg), "- - - %15s=<%d>", asArgSpecifiers[i].pIdentifierAlias, asArgSpecifiers[i].intValue) ;
                    break ;
                }
                case PASTOOL_ARG_TYPE_VOID:
                {
                    snprintf(g_msg, sizeof(g_msg), "- - - %15s=<void>", asArgSpecifiers[i].pIdentifierAlias) ;
                    break ;
                }                
                default:
                {
                    break ;
                }
            }
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
    }
}

static bool_t pastool_checkArgs(pastool_cmd_spec_s* psCmdSpec)
{
    bool_t bEverythingOK = true ;
    int i ;

    for(i = 0 ; i < sizeof(psCmdSpec->apIdArg)/sizeof(psCmdSpec->apIdArg[0]) ; i++)
    {
        if(NIL != psCmdSpec->apIdArg[i])
        {
            pstr_t pArg = psCmdSpec->apIdArg[i] ;
            int j ;
            for(j = 0 ; j < sizeof(asArgSpecifiers)/sizeof(asArgSpecifiers[0]) ; j++)
            {
                if(0 == strcmp(asArgSpecifiers[j].pIdentifier, pArg))
                {
                    if(true == asArgSpecifiers[j].bIsSet)
                    {
                        if(0 == strcmp(asArgSpecifiers[j].pIdentifier, "-p"))
                        {
                            /* for "-p": replace the relative path with absolute path */
                            str_t absPath[256] ;
                            bEverythingOK = pastool_getAbsolutePath(asArgSpecifiers[j].stringValue, absPath, sizeof(absPath)) ;
                            if(bEverythingOK)
                            {
                                snprintf(asArgSpecifiers[j].stringValue, sizeof(asArgSpecifiers[j].stringValue), "%s", absPath) ;
                            }
                        }
                        break ;
                    }
                    else
                    {
                        bEverythingOK = false ;
                        snprintf(g_msg, sizeof(g_msg), ": arg <%s> not provided", pArg) ;
                        PAST_LOG(DLT_LOG_ERROR, g_msg) ;
                        break ;
                    }
                }
            }
        }
    }

    return bEverythingOK ;
}

static int pastool_getIntValForArg(pstr_t pArg)
{
    int iVal = 0 ;
    int j ;

    for(j = 0 ; j < sizeof(asArgSpecifiers)/sizeof(asArgSpecifiers[0]) ; j++)
    {
        if(0 == strcmp(asArgSpecifiers[j].pIdentifier, pArg))
        {
            /* no more checks needed - pastool_checkArgs() does all the checks */
            iVal = asArgSpecifiers[j].intValue ;
            break ;
        }
    }

    return iVal ;
}

static pstr_t pastool_getStrValForArg(pstr_t pArg)
{
    pstr_t pStrVal = NIL ;
    int j ;

    for(j = 0 ; j < sizeof(asArgSpecifiers)/sizeof(asArgSpecifiers[0]) ; j++)
    {
        if(0 == strcmp(asArgSpecifiers[j].pIdentifier, pArg))
        {
            /* no more checks needed - pastool_checkArgs() does all the checks */
            pStrVal = asArgSpecifiers[j].stringValue;
            break ;
        }
    }

    return pStrVal ;
}

static bool_t pastool_isKnownCommand(pstr_t pCommandName)
{
    bool_t bIsKnownCommnad = false ;
    int i ;

    for(i = 0 ; i < sizeof(asCmdSpec)/sizeof(asCmdSpec[0]) ; i++)
    {
        if(0 == strcmp(asCmdSpec[i].pCmdName, pCommandName))
        {
            bIsKnownCommnad = true ;
            break ;
        }
    }

    return bIsKnownCommnad ;
}

static pastool_cmd_spec_s* pastool_getCmdSpec(pstr_t pCmdName)
{
    pastool_cmd_spec_s* psCmdSpec = NIL ;
    int i ;

    for(i = 0 ; i < sizeof(asCmdSpec)/sizeof(asCmdSpec[0]) ; i++)
    {
        if(0 == strcmp(asCmdSpec[i].pCmdName, pCmdName))
        {
            psCmdSpec = &asCmdSpec[i] ;
        }
    }

    return psCmdSpec ;
}

static bool_t pastool_executeCommand(void)
{
    bool_t bEverythingOK = true ;
    long result = -1 ;
    pstr_t pCommandName = pastool_getStrValForArg("-c") ;
    pastool_cmd_spec_s* psCmdSpec = NIL ;

    if(NIL == pCommandName)
    {
        bEverythingOK = false ;
        snprintf(g_msg, sizeof(g_msg), ": no command provided. You have to specify <-c> or <-cmd>") ;
        PAST_LOG(DLT_LOG_ERROR, g_msg) ;
        pastool_printHelp() ;
    }
    else
    {
        if(pastool_isKnownCommand(pCommandName))
        {
            psCmdSpec = pastool_getCmdSpec(pCommandName) ;
            if(NIL == psCmdSpec)
            {
                bEverythingOK = false ;
            }
            else
            {
                bEverythingOK = pastool_checkArgs(psCmdSpec) ;
            }
        }
        else
        {
            bEverythingOK = false ;
            snprintf(g_msg, sizeof(g_msg), ": unknown command <%s>", pCommandName) ;
            PAST_LOG(DLT_LOG_ERROR, g_msg) ;
            pastool_printHelp() ;
        }
    }

    if(bEverythingOK)
    {
        if(0 == strcmp(pCommandName, "backup"))
        {
            /* persAdminDataBackupCreate(PersASSelectionType_e type, const char* backup_name, const char* applicationID, unsigned int user_no, unsigned int seat_no) */
            /* {"backup",          {"-t",     "-p",       "-a",      "-un",     "-sn"}} */
            result = persAdminDataBackupCreate(pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn")) ;
            snprintf(g_msg, sizeof(g_msg), ": persAdminDataBackupCreate(<%d> <%s> <%s> <%d> <%d>) returned <%ld>",
                    pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "recovery"))
        {
            /* persAdminDataBackupRecovery(PersASSelectionType_e type, const char* backup_name, const char* applicationID, unsigned int user_no, unsigned int seat_no) */
            /* {"recovery",        {"-t",     "-p",       "-a",      "-un",     "-sn"}} */
            result = persAdminDataBackupRecovery(pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminDataBackupRecovery(<%d> <%s> <%s> <%d> <%d>) returned <%ld>",
                    pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "export"))
        {
            /* persAdminDataFolderExport(PersASSelectionType_e type, const char* dst_folder) */
            /* {"export",          {"-t",     "-p",       NIL,        NIL,        NIL}} */
            result = persAdminDataFolderExport(pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminDataFolderExport(<%d> <%s>) returned <%ld>",
                    pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "import"))
        {
            /* persAdminDataFolderImport(PersASSelectionType_e type, const char* src_folder) */
            /* {"import",          {"-t",     "-p",       NIL,        NIL,        NIL}} */
            result = persAdminDataFolderImport(pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminDataFolderImport(<%d> <%s>) returned <%ld>",
                    pastool_getIntValForArg("-t"), pastool_getStrValForArg("-p"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "install"))
        {
            /* persAdminResourceConfigAdd(const char* resource_file) */  
            /* {"install",         {"-p",      NIL,        NIL,        NIL,        NIL}} */
            result = persAdminResourceConfigAdd(pastool_getStrValForArg("-p"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminResourceConfigAdd(<%s>) returned <%ld>",
                    pastool_getStrValForArg("-p"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "userDataCopy"))
        {
            /* persAdminUserDataCopy(unsigned int src_user_no, unsigned int src_seat_no, unsigned int dest_user_no, unsigned int dest_seat_no) */  
            /* {"userDataCopy",    {"-sun",   "-ssn",    "-dun",    "-dsn",    NIL}} */
            result = persAdminUserDataCopy(pastool_getIntValForArg("-sun"), pastool_getIntValForArg("-ssn"), pastool_getIntValForArg("-dun"), pastool_getIntValForArg("-dsn"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminUserDataCopy(<%d> <%d> <%d> <%d>) returned <%ld>",
                    pastool_getIntValForArg("-sun"), pastool_getIntValForArg("-ssn"), pastool_getIntValForArg("-dun"), pastool_getIntValForArg("-dsn"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "userDataDelete"))
        {
            /* persAdminUserDataDelete(unsigned int user_no, unsigned int seat_no) */  
            /* {"userDataDelete",  {"-un",     "-sn",     NIL,       NIL,        NIL}} */
            result = persAdminUserDataDelete(pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"));
            snprintf(g_msg, sizeof(g_msg), ": persAdminUserDataDelete(<%d> <%d>) returned <%ld>",
                    pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"), result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        if(0 == strcmp(pCommandName, "restore"))
        {
            /* persAdminDataRestore(PersASSelectionType_e type, PersASDefaultSource_e defaultSource, const char* applicationID, unsigned int user_no, unsigned int seat_no) */  
            /* {"restore",         {"-t",     "-rt",     "-a",      "-un",     "-sn"}} */
            PersASDefaultSource_e eDefaultSource ;
            pstr_t pDefaultSource = pastool_getStrValForArg("-rt") ;
            if(0 == strcmp(pDefaultSource, "FactoryDefault"))
            {
                eDefaultSource = PersASDefaultSource_Factory ;
            }
            else if(0 == strcmp(pDefaultSource, "ConfigDefault"))
            {
                eDefaultSource = PersASDefaultSource_Configurable;
            }
            else
            {
                bEverythingOK = false ;
                snprintf(g_msg, sizeof(g_msg), ": unexpected value <%s> only <FactoryDefault> and <ConfigurableDefault> are valid", pDefaultSource) ;
                PAST_LOG(DLT_LOG_ERROR, g_msg) ;
            }
            if(bEverythingOK)
            {
                result = persAdminDataRestore(pastool_getIntValForArg("-t"), eDefaultSource, pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"));
                snprintf(g_msg, sizeof(g_msg), ": persAdminDataRestore(<%d> <%s> <%s> <%d> <%d>) returned <%ld>",
                        pastool_getIntValForArg("-t"), pDefaultSource, pastool_getStrValForArg("-a"), pastool_getIntValForArg("-un"), pastool_getIntValForArg("-sn"), result) ;
                PAST_LOG(DLT_LOG_INFO, g_msg) ;
            }
        }
        if(0 == strcmp(pCommandName, "convert"))
        {
            /* persAdminConvertToNewDbFormat(void) */
            /* {"convert",         {NIL,       NIL,        NIL,        NIL,        NIL}} */
            result = persAdminConvertToNewDbFormat() ;
            snprintf(g_msg, sizeof(g_msg), ": persAdminConvertToNewDbFormat() returned <%ld>", result) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }

        if(result < 0)
        {
            bEverythingOK = false ;
        }
        
        snprintf(g_msg, sizeof(g_msg), ": <%s> execution completed with <%s>", pCommandName, pastool_getErrorCodeAsString(result)) ;
        PAST_LOG(DLT_LOG_INFO, g_msg) ;
    }

    return bEverythingOK ;
}

static bool_t pastool_getAbsolutePath(pconststr_t pRelPath, pstr_t pAbsPath_out, sint_t iBufSize)
{
    bool_t bEverythingOK = true ;
    /* dynamic allocated (implicit or explicit) */
    char*  pAbsDirnameTemp = NIL ;
    char*  pRelPathTemp1 = NIL ;
    char*  pRelPathTemp2 = NIL ;
    /* end of dynamic allocated (implicit or explicit) */

    char*  pRelDirname  = NIL ;
    char*  pBasename = NIL ;

    pRelPathTemp1 = (char*)malloc(iBufSize) ;
    pRelPathTemp2 = (char*)malloc(iBufSize) ;
    if( (NIL == pRelPathTemp1) || (NIL == pRelPathTemp2) )
    {
        bEverythingOK = false ;
    }
    else
    {
        /* dirname(path) and basename(path) modifies path !!! */
        snprintf(pRelPathTemp1, iBufSize, "%s", pRelPath) ;
        snprintf(pRelPathTemp2, iBufSize, "%s", pRelPath) ;        
        pRelDirname = dirname(pRelPathTemp1) ;
        pBasename = basename(pRelPathTemp2) ;
    }

    if(bEverythingOK)
    {
        pAbsDirnameTemp = realpath(pRelDirname, NIL);
        if(NIL != pAbsDirnameTemp)
        {
            /* folder indicated by pRelDirnameTemp exists 
             * and the absolute path is returned in dynamically allocated buffer 
             * let's create the complete path */

            snprintf(pAbsPath_out, iBufSize, "%s/%s", pAbsDirnameTemp, pBasename) ;
            
            snprintf(g_msg, sizeof(g_msg), ": realpath(%s) -> <%s>", pRelPath, pAbsPath_out) ;
            PAST_LOG(DLT_LOG_INFO, g_msg) ;
        }
        else
        {
            bEverythingOK = false ;
            snprintf(g_msg, sizeof(g_msg), ": realpath(%s) -> <%s>", pRelDirname, strerror(errno)) ;
            PAST_LOG(DLT_LOG_ERROR, g_msg) ;
        }
    }

    if(NIL != pAbsDirnameTemp)
    {
        free(pAbsDirnameTemp) ;
    }
    if(NIL != pRelPathTemp1)
    {
        free(pRelPathTemp1) ;
    }
    if(NIL != pRelPathTemp2)
    {
        free(pRelPathTemp2) ;
    }

    return bEverythingOK ;
}

static pstr_t pastool_getErrorCodeAsString(int errcode)
{
    typedef struct
    {
        int     iErrorCode;
        pstr_t  pErrorCodeAsString;
    }pas_errors_s;

    static pas_errors_s asErrors[]=
    {
        {PAS_FAILURE_INVALID_PARAMETER,         "ERROR - INVALID_PARAMETER"},
        {PAS_FAILURE_BUFFER_TOO_SMALL,          "ERROR - BUFFER_TOO_SMALL"},
        {PAS_FAILURE_OUT_OF_MEMORY,             "ERROR - OUT_OF_MEMORY"},
        {PAS_FAILURE_INVALID_FORMAT,            "ERROR - INVALID_FORMAT"},
        {PAS_FAILURE_NOT_FOUND,                 "ERROR - NOT_FOUND"},
        {PAS_FAILURE_INCOMPLETE_OPERATION,      "ERROR - INCOMPLETE_OPERATION"},
        {PAS_FAILURE_ACCESS_DENIED,             "ERROR - ACCESS_DENIED"},
        {PAS_FAILURE_DBUS_ISSUE,                "ERROR - DBUS_ISSUE"},
        {PAS_FAILURE_OS_RESOURCE_ACCESS,        "ERROR - OS_RESOURCE_ACCESS"},
        {PAS_FAILURE_OPERATION_NOT_SUPPORTED,   "ERROR - OPERATION_NOT_SUPPORTED"},
        {PAS_FAILURE,                           "ERROR - FAILURE"},        
    };

    int i = 0 ;
    pstr_t pReturnString = NULL ;
    
    for(i = 0 ; i < sizeof(asErrors)/sizeof(asErrors[0]) ; i++)
    {
        if(errcode == asErrors[i].iErrorCode)
        {
            pReturnString = asErrors[i].pErrorCodeAsString ;
            break ;
        }
    }

    if(NULL == pReturnString)
    {
        if(errcode >= 0)
        {
            pReturnString = "SUCCESS" ;
        }
        else
        {
            pReturnString = "ERROR - UNKNOWN" ;
        }
    }
    
    return pReturnString ;
}

int main(int argc, char *argv[])
{
    int    iRetVal = EXIT_SUCCESS ;

    DLT_REGISTER_APP("0037","PAS_Tool"); /* 0x0037 <=> OIP_SSW_PERSADMIN_TOOL */
    DLT_REGISTER_CONTEXT(persadminToolDLTCtx,"PASt", "PAS_Tool");

     if(pastool_parseArguments(argc, argv))
    {    
        pastool_printArguments();

        if(! pastool_executeCommand())
        {
            iRetVal = EXIT_FAILURE ;
        }
    }
    else
    {
        iRetVal = EXIT_FAILURE ;
        pastool_printHelp() ;
    }

    if  ( (argc == 2) && 
        ( (0 == strcmp(argv[1], asArgSpecifiers[0].pIdentifier)) || (0 == strcmp(argv[1], asArgSpecifiers[0].pIdentifierAlias))) ){
        iRetVal = EXIT_SUCCESS ;
    }

    snprintf(g_msg, sizeof(g_msg), ": return value = %s", (EXIT_SUCCESS == iRetVal) ? "EXIT_SUCCESS" : "EXIT_FAILURE") ;
    if(EXIT_SUCCESS == iRetVal)
    {
        PAST_LOG(DLT_LOG_INFO, g_msg) ;
    }
    else
    {
        PAST_LOG(DLT_LOG_ERROR, g_msg) ;
    }

    DLT_UNREGISTER_CONTEXT(persadminToolDLTCtx) ;
    DLT_UNREGISTER_APP() ;

    return iRetVal ;
}
