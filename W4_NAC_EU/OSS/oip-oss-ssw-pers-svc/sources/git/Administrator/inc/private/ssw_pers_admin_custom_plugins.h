#ifndef SSW_PERS_ADMIN_CUSTOM_PLUGINS_H
#define SSW_PERS_ADMIN_CUSTOM_PLUGINS_H

/**********************************************************************************************************************
*
* Copyright (C) 2014 Continental Automotive Systems, Inc.
*
* Authors: Ionut.Ieremie@continental-corporation.com
*
* Interface: private - access of custom plugins
*
* The file defines contains the defines according to
* https://collab.genivi.org/wiki/display/genivi/SysInfraEGPersistenceConceptInterface   
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author    Version  Reason
* 2014.06.30 uidl9757  1.0.0.0  CSP_WZ#1280:  Created
*
**********************************************************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

#include "persComTypes.h"
#include "persistence_client_custom.h"

#define PAS_CUST_PLUG_ERR_NOT_INITIALIZED               (-1)
#define PAS_CUST_PLUG_ERR_INVALID_PARAMETER             (-2)
#define PAS_CUST_PLUG_ERR_BUFFER_TOO_SMALL              (-3)
#define PAS_CUST_PLUG_ERR_OUT_OF_MEMORY                 (-4)
#define PAS_CUST_PLUG_ERR_NOT_FOUND                     (-5)
#define PAS_CUST_PLUG_ERR_NO_DATA_FOR_KEY_ID            (-6)
#define PAS_CUST_PLUG_ERR_ACCESS_DENIED                 (-7)
#define PAS_CUST_PLUG_ERR_KEY_ID_FORMAT_NOT_SUPPORTED   (-8)    /* e.g. users or seats not supported */
#define PAS_CUST_PLUG_ERR_UNKNOWN_PLUGIN                (-9)
#define PAS_CUST_PLUG_ERR_DYNAMIC_LOAD                  (-10)
#define PAS_CUST_PLUG_ERR_NOT_LOADED                    (-11)
#define PAS_CUST_PLUG_ERR_GENERIC                       (-12)   /* if no good match */


/* enumerator used to identify the custom plugins */
typedef enum pas_custPlug_plugins_e_
{
    pas_custPlug_id_early       = 0,     /* predefined custom library for early persistence */
    pas_custPlug_id_secure      = 1,     /* predefined custom library for secure persistence */
    pas_custPlug_id_emergency   = 2,     /* predefined custom library for emengency persistence */
    pas_custPlug_id_HWinfo      = 3,     /* predefined custom library for hw information */
    pas_custPlug_id_Custom1     = 4,     /* custom library 1 */
    pas_custPlug_id_Custom2     = 5,     /* custom library 2 */
    pas_custPlug_id_Custom3     = 6,     /* custom library 3 */
    
    /* insert new entries here ... */
    pas_custPlug_id_unknown,             /* to handle unknown plugin's name */

    pas_custPlug_id_LastEntry            /* last entry */
} pas_custPlug_plugins_e;



/* structure with info about the capabilities of a specific plugin */
typedef struct pas_custPlug_pluginCapabilities_s_
{
    bool_t bRegularUpdateSupported ;            /* true if write/delete key can be performed in any situation */
    bool_t bSpecialUpdateSupported ;            /* update of keys is supported only in certain conditions (e.g. during DIAGNOSTIC session) */
    bool_t bOnlySharedPublicKeysSupported ;     /* true if only ldbid==0x00 is allowed */
    bool_t bSupportUsers ;                      /* true if user_no > 0 is supported */
    bool_t bSupportSeats ;                      /* true if seat_no > 0 is supported (precondition : bSupportUsers = true) */
}pas_custPlug_pluginCapabilities_s;


typedef struct pas_custPlug_keyID_s_
{
    pconststr_t pKeyName ;
    uint_t      ldbid;
    uint_t      user_no;
    uint_t      seat_no;
    pstr_t      pAppName ;
}pas_custPlug_keyID_s ;


/**
 * \brief for a plugin string identifier (e.g. "early") returns a pas_custPlug_plugins_e value (e.g. pas_custPlug_id_early)
 *
 * \param plugin_name[in] identifier string of the custom plugin
 *
 * \return one of the pas_custPlug_plugins_e values
 *         pas_custPlug_id_unknown is returned in case unknown or null plugin_name
 */
pas_custPlug_plugins_e pas_custPlug_pluginNameToID(pconststr_t plugin_name);


/**
 * \brief load all available custom plugins
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 *
 * \note this function has to be called before using other functions from this IF
 */
sint_t pas_custPlug_loadPlugins(void);


/**
 * \brief unload all loaded custom plugins
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 *
 * \note this function has to be called after the last usage of a function from this IF
 */
sint_t pas_custPlug_unloadPlugins(void);


/**
 * \brief delete data fo a key (identified by psKeyIdentifier) stored in a custom plugin (identified by ePluginID)
 *
 * \param ePluginID         [in]    identifier of the custom plugin
 * \param psKeyIdentifier   [in]    identifier of the key
 *
 * \return success: the size (in bytes) of the deleted data
 *         error: one of PAS_CUST_PLUG_ERR_XXXX
 */
sint_t pas_custPlug_deleteData(pas_custPlug_plugins_e ePluginID, const pas_custPlug_keyID_s* psKeyIdentifier) ;


/**
 * \brief perform flushing (persistent storage of cached data) for all the plugins (that support cached data)
 *
 * \param none
 *
 * \return 0 for success, one of PAS_CUST_PLUG_ERR_XXXX for error
 */
sint_t pas_custPlug_syncPlugins(void);


#ifdef __cplusplus
}
#endif /* extern "C" { */


#endif /* SSW_PERS_ADMIN_CUSTOM_PLUGINS_H */