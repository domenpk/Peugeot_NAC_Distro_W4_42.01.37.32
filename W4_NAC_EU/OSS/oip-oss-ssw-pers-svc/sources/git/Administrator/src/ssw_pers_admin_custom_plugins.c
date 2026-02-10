/*********************************************************************************************************************
*
* Copyright (C) 2014 Continental Automotive Systems, Inc.
*
* Authors: Ionut.Ieremie@continental-corporation.com
*
*
* Implementation of functions declared in ssw_pers_admin_custom_plugins.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014.07.02 uidl9757           Created
*                               - for the first version the strategy for delete is simple: delete as much as possible
*                                 and ignore eventual errors
*                               - in the future it should be possible to know the capabilities of each custom plugins and
*                                 so a more complex error handling
**********************************************************************************************************************/ 

/* ---------------------- include files  --------------------------------- */
#include "persComTypes.h"

#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include <errno.h>

#include "persistence_admin_service.h"
#include "persistence_client_custom.h"
#include "ssw_pers_admin_custom_plugins.h"

#include "dlfcn.h"

#include "dlt/dlt.h"


/* ---------------------- local defines  --------------------------------- */
#define LT_HDR                          "PLUGINS >> "

/* the pairs <<< plugin name --- lib pathname  >>> are specified in a configuration file
 * The name of the config file is obtained from the  environment variable PERS_CLIENT_LIB_CUSTOM_LOAD,
 * if PERS_CLIENT_LIB_CUSTOM_LOAD is not set, we look in the default configuration file */
#define PAS_CUST_PLUG_ENV_LIBS_CFG_PATHNAME "PERS_CLIENT_LIB_CUSTOM_LOAD"
#define PAS_CUST_PLUG_DEFAULT_LIBS_CFG_PATHNAME "/etc/pclCustomLibConfigFile.cfg"
#define PAS_CUST_PLUG_MAX_PATHNAME 256
#define PAS_CUST_PLUG_CFG_FILE_MAX_LINE_LENGTH (PAS_CUST_PLUG_MAX_PATHNAME + 32)

typedef struct pas_custPlug_interface_s_
{
   void* handle ; /* returned by dlopen() and to be closed with dlclose() */
   int (*custPlug_plugin_init)(void);
   int (*custPlug_plugin_deinit)(void);
 #if (PERSIST_CUSTOMER_INTERFACE_VERSION >= 0x02000000U)
   int (*custPlug_plugin_get_size)(const PcclPluginKeyIdentifier_s* psKeyID);
   int (*custPlug_plugin_delete_data)(const  PcclPluginKeyIdentifier_s* psKeyID);
 #else
   int (*custPlug_plugin_get_size)(const char* path);
   int (*custPlug_plugin_delete_data)(const char* path);
 #endif
   int (*custPlug_plugin_sync)(void);
}pas_custPlug_interface_s;

typedef struct pas_custPlug_pluginLibInfo_s_
{
    bool_t                      bLibInfoExtracted ; /* true if lib pathname is known */
    str_t                       libPathname[PAS_CUST_PLUG_MAX_PATHNAME] ;
}pas_custPlug_pluginLibInfo_s ;

typedef struct pas_custPlug_pluginInfo_s_
{
    bool_t                                          bIsLoaded ; /* true if the plugin is loaded */
    pas_custPlug_pluginLibInfo_s                    sLibInfo ;  /* info about the binary for the plugin */
    pas_custPlug_interface_s                        sInterface ;/* info about the interface of the plugin */
}pas_custPlug_pluginInfo_s ;

typedef struct pas_custPlug_plugins_s_
{
    pas_custPlug_pluginInfo_s  sInfoLookUp[pas_custPlug_id_LastEntry] ;
}pas_custPlug_plugins_s ;

/* ---------------------- local functions  --------------------------------- */
static sint_t pas_custPlug_priv_loadPlugin(pas_custPlug_plugins_e ePlugin, pconststr_t pLibPathname) ;
static sint_t pas_custPlug_priv_getLibs(void) ;
static sint_t pas_custPlug_priv_getLibForLine(pconststr_t pLineBuffer) ;
static sint_t pas_custPlug_priv_translateErrorCode(sint_t iPcclError) ;

/* ---------------------- local variables  --------------------------------- */
DLT_IMPORT_CONTEXT                      (persAdminSvcDLTCtx);
static str_t g_msg[256] ;
static pas_custPlug_plugins_s g_sPlugins = {{{0}}} ; /* init everything with 0 */


/* ---------------------- implementation  --------------------------------- */


/**
 * \brief for a plugin string identifier (e.g. "early") returns a pas_custPlug_plugins_e value (e.g. pas_custPlug_id_early)
 *
 * \param plugin_name[in] identifier string of the custom plugin
 *
 * \return one of the pas_custPlug_plugins_e values
 *         pas_custPlug_id_unknown is returned in case unknown or null plugin_name
 */
pas_custPlug_plugins_e pas_custPlug_pluginNameToID(pconststr_t plugin_name)
{
    typedef struct name_to_id_s_
    {
        pconststr_t             pluginName ;
        pas_custPlug_plugins_e  ePluginID ;
    }name_to_id_s ;

    static const name_to_id_s asNameToID[] = 
    {
        {"early",       pas_custPlug_id_early},
        {"secure",      pas_custPlug_id_secure},
        {"emergency",   pas_custPlug_id_emergency},
        {"hwinfo",      pas_custPlug_id_HWinfo},
        {"custom1",     pas_custPlug_id_Custom1},
        {"custom2",     pas_custPlug_id_Custom2},
        {"custom3",     pas_custPlug_id_Custom3},
    } ;
    
    pas_custPlug_plugins_e ePlugin = pas_custPlug_id_unknown ; /* pas_custPlug_id_unknown returned in case of no match for plugin_name */

    sint_t i = 0 ;

    for(i = 0 ; i < sizeof(asNameToID)/sizeof(asNameToID[0]) ; i++)
    {
        if(0 == strcmp(asNameToID[i].pluginName, plugin_name))
        {/* match found */
            ePlugin = asNameToID[i].ePluginID ;
            break ;
        }
    }

    return ePlugin ;
}


/* parses the configuration file and extracts the library pathname for each plugin */
static sint_t pas_custPlug_priv_getLibs(void)
{
    sint_t  iRetVal = 0 ;
    pstr_t  pCfgFilePathname = NIL ;
    FILE*   pFile = NIL ;

    /* first try to use the environment variable */
    pCfgFilePathname = getenv(PAS_CUST_PLUG_ENV_LIBS_CFG_PATHNAME);
    if(NIL == pCfgFilePathname)
    {
        snprintf(g_msg, sizeof(g_msg), ":getenv(%s) failed => use default congig file <%s>", PAS_CUST_PLUG_ENV_LIBS_CFG_PATHNAME, PAS_CUST_PLUG_DEFAULT_LIBS_CFG_PATHNAME) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        /* if environment variable is not set, use the default settings */
        pCfgFilePathname = PAS_CUST_PLUG_DEFAULT_LIBS_CFG_PATHNAME ;
    }

    pFile = fopen(pCfgFilePathname, "r");
    if(NIL == pFile)
    {
        iRetVal = PAS_CUST_PLUG_ERR_NOT_FOUND ;
        snprintf(g_msg, sizeof(g_msg), ":fopen(%s, 'r') failed err=<%d><%s>", pCfgFilePathname, errno, strerror(errno)) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal >= 0)
    {
        /* process the file line-by-line */
        char lineBuffer[PAS_CUST_PLUG_CFG_FILE_MAX_LINE_LENGTH] ;
        char* pRet ;
        while(      (NIL != (pRet = fgets(lineBuffer, sizeof(lineBuffer), pFile)))
               &&   (iRetVal >= 0) )
        {               
            iRetVal = pas_custPlug_priv_getLibForLine(lineBuffer) ;
        }
    }

    if(NIL != pFile)
    {
        fclose(pFile);
    }

    return iRetVal ;
}

/* a line in config file has this format
 *          hwinfo /usr/lib/pcl-plugin-hwinfo.so
 */
static sint_t pas_custPlug_priv_getLibForLine(pconststr_t pLineBuffer)
{
    sint_t iRetVal = 0 ;
    str_t  lineBuffer_tmp[PAS_CUST_PLUG_CFG_FILE_MAX_LINE_LENGTH] = {0} ;
    pstr_t pPluginName = NIL ;
    pstr_t pPluginLibPathname = NIL ;
    

snprintf(g_msg, sizeof(g_msg), ":<%s> ...", pLineBuffer) ;
DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    /* let's have a local copy of pLineBuffer to play with it */
    strncpy(lineBuffer_tmp, pLineBuffer, sizeof(lineBuffer_tmp)) ;
    /* let's be sure the buffer ends with the null character */
    *(lineBuffer_tmp + sizeof(lineBuffer_tmp) - 1) = '\0' ;

    /* plugin name is the first word in the string */
    pPluginName = strtok(lineBuffer_tmp, " ");
    /* the lib pathname starts after the first space in the string 
     * let's also make sure that \n or \r are removed from the pathname */
    pPluginLibPathname = strtok(NULL, " \r\n");
    if(NIL == pPluginLibPathname)
    {
        iRetVal = PAS_CUST_PLUG_ERR_KEY_ID_FORMAT_NOT_SUPPORTED ;
        snprintf(g_msg, sizeof(g_msg), ":failed to extract from <%s>", lineBuffer_tmp) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }
    
    if(iRetVal >= 0)
    {
        pas_custPlug_plugins_e ePlugin = pas_custPlug_pluginNameToID(pPluginName);
        if(pas_custPlug_id_unknown != ePlugin)
        {
            g_sPlugins.sInfoLookUp[ePlugin].sLibInfo.bLibInfoExtracted = true ;
            strncpy(g_sPlugins.sInfoLookUp[ePlugin].sLibInfo.libPathname, pPluginLibPathname, sizeof(g_sPlugins.sInfoLookUp[ePlugin].sLibInfo.libPathname));
            snprintf(g_msg, sizeof(g_msg), ":<%s> -->> <%d> <%s>", pLineBuffer, ePlugin, pPluginLibPathname) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

        }
        else
        {
            iRetVal = PAS_CUST_PLUG_ERR_UNKNOWN_PLUGIN ;
            snprintf(g_msg, sizeof(g_msg), ":unknown plugin <%s>", pPluginName) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return iRetVal ;
}

/**
 * \brief load all available custom plugins
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 *
 * \note this function has to be called before using other functions from this IF
 */
sint_t pas_custPlug_loadPlugins(void)
{
    sint_t iRetVal = 0 ;
    sint_t i ;

    iRetVal = pas_custPlug_priv_getLibs() ;

    for(i = 0 ; i < sizeof(g_sPlugins.sInfoLookUp)/sizeof(g_sPlugins.sInfoLookUp[0]) ; i++)
    {
        if(true == g_sPlugins.sInfoLookUp[i].sLibInfo.bLibInfoExtracted)
        {
            sint_t iErrCode = pas_custPlug_priv_loadPlugin((pas_custPlug_plugins_e)i, g_sPlugins.sInfoLookUp[i].sLibInfo.libPathname) ;
            if(iErrCode >= 0)
            {
                g_sPlugins.sInfoLookUp[i].bIsLoaded = true ;
            }
        }
    }

    return iRetVal ;
}

/**
 * \brief unload all loaded custom plugins
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 *
 * \note this function has to be called after the last usage of a function from this IF
 */
sint_t pas_custPlug_unloadPlugins(void)
{
    sint_t iRetVal = 0 ;
    sint_t i ;

    for(i = 0 ; i < sizeof(g_sPlugins.sInfoLookUp)/sizeof(g_sPlugins.sInfoLookUp[0]) ; i++)
    {
        if(true == g_sPlugins.sInfoLookUp[i].bIsLoaded)
        {
            g_sPlugins.sInfoLookUp[i].sInterface.custPlug_plugin_deinit();
        
            dlclose(g_sPlugins.sInfoLookUp[i].sInterface.handle);
            g_sPlugins.sInfoLookUp[i].bIsLoaded = false ;
        }
    }

    return iRetVal ;
}

/**
 * \brief delete data fo a key (identified by psKeyIdentifier) stored in a custom plugin (identified by ePluginID)
 *
 * \param ePluginID         [in]    identifier of the custom plugin
 * \param psKeyIdentifier   [in]    identifier of the key
 *
 * \return success: the size (in bytes) of the deleted data
 *         error: one of PAS_CUST_PLUG_ERR_XXXX
 */
sint_t pas_custPlug_deleteData(pas_custPlug_plugins_e ePluginID, const pas_custPlug_keyID_s* psKeyIdentifier)
{
    sint_t iRetVal = 0 ;

    if( (ePluginID >= pas_custPlug_id_unknown) || (ePluginID < 0) || (NIL == psKeyIdentifier) )
    {
        iRetVal = PAS_CUST_PLUG_ERR_INVALID_PARAMETER ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(": invalid param"));
    }
    else
    {
        if(true != g_sPlugins.sInfoLookUp[ePluginID].bIsLoaded)
        {
            iRetVal = PAS_CUST_PLUG_ERR_NOT_LOADED ;
            snprintf(g_msg, sizeof(g_msg), ":plugin <%d> not loaded", ePluginID) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    if(iRetVal >= 0)
    {
        sint_t  iErrCode = 0;
        sint_t  iDataSize = 0 ;
      #if (PERSIST_CUSTOMER_INTERFACE_VERSION >= 0x02000000U)
        PcclPluginKeyIdentifier_s   sKeyID = {0};
      #endif


      #if (PERSIST_CUSTOMER_INTERFACE_VERSION >= 0x02000000U)
        sKeyID.structVersion = PERSIST_CUSTOMER_INTERFACE_VERSION ;
        sKeyID.context.ldbid = psKeyIdentifier->ldbid ;
        sKeyID.context.user_no = psKeyIdentifier->user_no ;
        sKeyID.context.seat_no = psKeyIdentifier->seat_no ;
        sKeyID.applDataPath = psKeyIdentifier->pAppName ;
        sKeyID.key_name = (pstr_t)psKeyIdentifier->pKeyName;

        iDataSize = g_sPlugins.sInfoLookUp[ePluginID].sInterface.custPlug_plugin_get_size(&sKeyID);
        if(iDataSize >= 0)
        {        
            iErrCode = g_sPlugins.sInfoLookUp[ePluginID].sInterface.custPlug_plugin_delete_data(&sKeyID); 
        }
      #else
        iDataSize = g_sPlugins.sInfoLookUp[ePluginID].sInterface.custPlug_plugin_get_size(psKeyIdentifier->pKeyName);
        if(iDataSize >= 0)
        {
            iErrCode = g_sPlugins.sInfoLookUp[ePluginID].sInterface.custPlug_plugin_delete_data(psKeyIdentifier->pKeyName); 
        }
      #endif
        if( (iDataSize >= 0) && (iErrCode >= 0) )
        {
            iRetVal = iDataSize ;
        }
        else
        {
            iRetVal = pas_custPlug_priv_translateErrorCode(iDataSize < 0 ? iDataSize : iErrCode);
        }
    }

    return iRetVal ;
}

/**
 * \brief perform flushing (persistent storage of cached data) for all the plugins (that support cached data)
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 */
sint_t pas_custPlug_syncPlugins(void)
{
    sint_t iRetVal = 0 ;
    sint_t i ;

    for(i = 0 ; i < sizeof(g_sPlugins.sInfoLookUp)/sizeof(g_sPlugins.sInfoLookUp[0]) ; i++)
    {
        if(true == g_sPlugins.sInfoLookUp[i].bIsLoaded)
        {
            sint_t iErrCode = g_sPlugins.sInfoLookUp[i].sInterface.custPlug_plugin_sync();
            snprintf(g_msg, sizeof(g_msg), ":plugin_sync(%d) ... %s", i, iErrCode >= 0 ? "OK" : "FAILED") ;
            DLT_LOG(persAdminSvcDLTCtx, iErrCode >= 0 ? DLT_LOG_INFO : DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
    }

    return iRetVal ;
}

/* dinamically load a custom plugin (identified through id and library pathname) */
static sint_t pas_custPlug_priv_loadPlugin(pas_custPlug_plugins_e ePlugin, pconststr_t pLibPathname)
{
    sint_t iRetVal = 0 ;

    snprintf(g_msg, sizeof(g_msg), "(<%d>, <%s>)", ePlugin, pLibPathname) ;
    DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));

    g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle = dlopen(pLibPathname, RTLD_NOW) ;
    if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle)
    {
        iRetVal = PAS_CUST_PLUG_ERR_GENERIC ;
        snprintf(g_msg, sizeof(g_msg), ":dlopen(%s, RTLD_NOW) failed with <%s>", pLibPathname, dlerror()) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    if(iRetVal >= 0)
    {
        /* load the symbols */
        dlerror() ; /* clear any old error */        
        g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_init = dlsym(g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle, "plugin_init");
        if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_init)
        {
            iRetVal = PAS_CUST_PLUG_ERR_DYNAMIC_LOAD ;
            snprintf(g_msg, sizeof(g_msg), ":dlsym(plugin_init) failed with <%s>", dlerror()) ;
            DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
        }
        if(iRetVal >= 0)
        {
            g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_deinit = dlsym(g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle, "plugin_deinit");
            if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_deinit)
            {
                iRetVal = PAS_CUST_PLUG_ERR_DYNAMIC_LOAD ;
                snprintf(g_msg, sizeof(g_msg), ":dlsym(plugin_deinit) failed with <%s>", dlerror()) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        if(iRetVal >= 0)
        {
            g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_get_size = dlsym(g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle, "plugin_get_size");
            if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_get_size)
            {
                iRetVal = PAS_CUST_PLUG_ERR_DYNAMIC_LOAD ;
                snprintf(g_msg, sizeof(g_msg), ":dlsym(plugin_get_size) failed with <%s>", dlerror()) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        if(iRetVal >= 0)
        {
            g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_delete_data = dlsym(g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle, "plugin_delete_data");
            if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_delete_data)
            {
                iRetVal = PAS_CUST_PLUG_ERR_DYNAMIC_LOAD ;
                snprintf(g_msg, sizeof(g_msg), ":dlsym(plugin_delete_data) failed with <%s>", dlerror()) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
        if(iRetVal >= 0)
        {
            g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_sync = dlsym(g_sPlugins.sInfoLookUp[ePlugin].sInterface.handle, "plugin_sync");
            if(NIL == g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_sync)
            {
                iRetVal = PAS_CUST_PLUG_ERR_DYNAMIC_LOAD ;
                snprintf(g_msg, sizeof(g_msg), ":dlsym(plugin_sync) failed with <%s>", dlerror()) ;
                DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
            }
        }
    }

    if(iRetVal >= 0)
    {
        sint_t iErrCode = g_sPlugins.sInfoLookUp[ePlugin].sInterface.custPlug_plugin_init() ;
        if(iErrCode < 0)
        {
            iRetVal = pas_custPlug_priv_translateErrorCode(iErrCode) ;
        }
    }

    return iRetVal ;
}

/* translate the error code returned by PCCL functions into a local error code PAS_CUST_PLUG_ERR_XXXX */
static sint_t pas_custPlug_priv_translateErrorCode(sint_t iPcclError)
{
    sint_t iRetVal = PAS_CUST_PLUG_ERR_GENERIC ;
    pstr_t pErrStr = "generic error" ;

    switch(iPcclError)
    {
        case PCCL_FAILURE_INVALID_PARAMETER: /* fall through */
      #if (PERSIST_CUSTOMER_INTERFACE_VERSION >= 0x02000000U)
        case PCCL_FAILURE_INVALID_HANDLE:
      #endif
        {
            iRetVal = PAS_CUST_PLUG_ERR_INVALID_PARAMETER ;
            pErrStr = "invalid param" ;
            break ;
        }
        case PCCL_FAILURE_BUFFER_TOO_SMALL:
        {
            iRetVal = PAS_CUST_PLUG_ERR_BUFFER_TOO_SMALL ;
            pErrStr = "buffer too small" ;
            break ;
        }
        case PCCL_FAILURE_OUT_OF_MEMORY:
        {
            iRetVal = PAS_CUST_PLUG_ERR_OUT_OF_MEMORY ;
            pErrStr = "out of memory" ;
            break ;
        }
        case PCCL_FAILURE_INVALID_FORMAT: /* fall through */
      #if (PERSIST_CUSTOMER_INTERFACE_VERSION >= 0x02000000U)
        case PCCL_FAILURE_PATH_NOT_SUPPORTED: /* fall through */
        case PCCL_FAILURE_KEYIDFORMAT_NOT_SUPPORTED:
      #endif
        {
            iRetVal = PAS_CUST_PLUG_ERR_KEY_ID_FORMAT_NOT_SUPPORTED ;
            pErrStr = "key id format not supported" ;
            break ;
        }
        case PCCL_FAILURE_NO_DATA:
        {
            iRetVal = PAS_CUST_PLUG_ERR_NO_DATA_FOR_KEY_ID ;
            pErrStr = "no data for key" ;
            break ;
        }
        case PCCL_FAILURE_NOT_FOUND:
        {
            iRetVal = PAS_CUST_PLUG_ERR_NOT_FOUND;
            pErrStr = "not found" ;
            break ;
        }
        case PCCL_FAILURE_ACCESS_DENIED:
        {
            iRetVal = PAS_CUST_PLUG_ERR_ACCESS_DENIED ;
            pErrStr = "access denied" ;
            break ;
        }
        default:
        {
            if(iPcclError >= 0)
            {
                iRetVal = iPcclError ;
            }
            else
            {
                iRetVal = PAS_CUST_PLUG_ERR_GENERIC ;
            }
            break ;
        }
    }

    if(iRetVal < 0)
    {
        snprintf(g_msg, sizeof(g_msg), ":<%d> -> <%s>", iPcclError, pErrStr) ;
        DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR), DLT_STRING(__FUNCTION__); DLT_STRING(g_msg));
    }

    return iRetVal ;
}
