#ifndef OSS_PERSISTENCE_COMMON_IPC_DBUS_HIGH_H
#define OSS_PERSISTENCE_COMMON_IPC_DBUS_HIGH_H

/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Interface: private - specifies the DBus interface for PersCommonIPC
*
* The file defines contains the defines according to
* https://collab.genivi.org/wiki/display/genivi/SysInfraEGPersistenceConceptInterface
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author           Version  Reason
* 2016.01.20 Cosmin Cernat    3.0.0.0  MRNEVSgp#8146:  Add possibilty for clients to register for change notification for specific resources.
*                                      Remove persIpcRegisterNotifyOnChange_DBus_high() and persIpcUnRegisterNotifyOnChange_DBus_high() because no longer used.
* 2015.01.21 Petrica Manoila  2.0.0.0  CSP_WZ#9783  :  Added application name parameter for PCL registration to PAS.
* 2014.08.12 Petrica Manoila  1.1.0.0  CSP_WZ#10775 :  Add registration to NSM. Add PCL change notifications.
* 2013.10.22 Petrica Manoila  1.0.0.0  CSP_WZ#4689  :  Specific high-level DBus information
*
**********************************************************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

/* #include <gio/gio.h> */
#include "persComTypes.h"

#define PERS_IPC_DBUS_HIGH_INTERFACE_VERSION          (0x03000000U)

#define PERS_IPC_DBUS_HIGH_BUS_TYPE                   G_BUS_TYPE_SYSTEM


/**
 * \brief Initialize PAS IPC DBus component
 *
 * \note :  The function creates the DBus connection and tries to obtain the DBus name
 *          and exports the org.genivi.persistence.admin interface.
 *          It runs the DBus main loop on a second thread.
 *
 * \param  pInitInfo	[in] pointer to a \ref PersAdminPASInitInfo_s structure containing
 *                        the supported callbacks
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcInitPAS_DBus_high(PersAdminPASInitInfo_s       *pInitInfo);


/**
 * \brief Sends over DBus a request to the PCL client specified by clientId.
 *
 * \note : Each requestId should be unique.
 *
 * \param clientID                  [in] the client ID returned by the supplied pRegCB callback
 * \param requestID                 [in] a unique identifier generated for every request
 * \param request                   [in] the request to be sent (bitfield using a valid
 *                                       combination of any of the following flags :
 *                                       ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcSendRequestToPCL_DBus_high(  sint_t            clientID,
                                                sint_t            requestID,
                                                uint_t            request);


/**
 * \brief Register PCL client to PAS over DBus
 *
 * \note : An additional thread is created for communication purposes.
 * 		   Initialize members of the supplied PersAdminPCLInitInfo_s structure before calling this function.
 * 
 * \param pInitInfo                 [in] pointer to a \ref PersAdminPCLInitInfo_s structure containing the supported callbacks
 * \param appName                   [in] the same application name specified in the pclInitLibrary call (the name must be unique in the system)
 * \param flags                     [in] supported notification flags
 * \param timeout                   [in] maximum time needed to process any supported request
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcRegisterToPAS_DBus_high(  PersAdminPCLInitInfo_s         *    pInitInfo,
                                             const pstr_t                        appName,
                                             uint_t                              flags,
                                             uint_t                              timeout);


/**
 * \brief Un-Register PCL client application from PAS over DBus
 *
 * \note : The additional thread created for communication purposes is stopped.
 *
 * \param flags                     [in] supported notification flags
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcUnRegisterFromPAS_DBus_high( uint_t         flags);


/**
 * \brief Send 'request processed' confirmation to PAS over DBus
 * \note : Send confirmation to PAS that the request specified by requestId has been processed.
 *         The status parameter should reflect this request and could also return an error.
 *
 * \param requestID              [in] the ID of the processed request
 * \param status                 [in] the status of the request processed by PCL
 *                                    - In case of success: bitfield using any of the following flags, depending on the request : ::PERSISTENCE_STATUS_LOCKED.
 *                                    - In case of error: the sum of ::PERSISTENCE_STATUS_ERROR and an error code \ref PERS_COM_IPC_DEFINES_ERROR is returned.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcSendConfirmationToPAS_DBus_high(   sint_t         requestID,
                                                      uint_t         status);

/**
 * \brief Register to NSM as shutdown client over DBus.
 * \note  Registers the calling application to Node State Manager as shutdown client over DBus. Any application that registers must provide specify a \ref persIpcLifecycleRequest_f
 *        callback in order to receive shutdown notifications.
 * \since version 1.1.0.0
 *
 * \param uShutdownMode                   [in] shutdown mode for which the client wants to be informed (NSM_SHUTDOWNTYPE_NORMAL, NSM_SHUTDOWNTYPE_FAST).
 * \param uTimeoutMs                      [in] maximum time needed to process any supported request (in milliseconds)
 * \param pLifecycleRequestCB             [in] callback used to notify the caller in case of a shutdown
 *
 * \return based upon NsmErrorStatus_e
 */
sint_t      persIpcRegisterShutdownClient_DBus_high ( uint_t                        uShutdownMode,
                                                      uint_t                        uTimeoutMs,
                                                      persIpcLifecycleRequest_f     pLifecycleRequestCB);

/**
 * \brief Un-Register from NSM as shutdown client over DBus.
 * \note  Un-registers the calling application from Node State Manager as shutdown client over DBus.
 *        The client application will no longer receive NSM shutdown notifications for the specified flags.
 * \since version 1.1.0.0
 *
 * \param shutdownMode                  [in] shutdown mode for which the client wants to un-register (NSM_SHUTDOWNTYPE_NORMAL, NSM_SHUTDOWNTYPE_FAST).
 *
 * \return based upon NsmErrorStatus_e
 */
sint_t      persIpcUnRegisterShutdownClient_DBus_high(   uint_t            uShutdownMode );


/**
 * \brief Confirm LifecycleRequest over DBus.
 * \note  The function has to be called by a shutdown client, after the "LifecycleRequest" is processed.
 * \since version 1.1.0.0
 *
 *
 * \param requestID                    [in] the request Id of the called life cycle client. The value has been passed when the
 *                                          provided \ref persIpcLifecycleRequest_f  was called.
 * \param status                       [in] the result of processing the "LifecycleRequest".
 *                                           NsmErrorStatus_Ok: Request successfully processed.
 *                                           NsmErrorStatus_Error: An error occurred while processing the "LifecycleRequest".
 *
 * \return based upon NsmErrorStatus_e
 */
sint_t      persIpcLifecycleRequestComplete_DBus_high (  uint_t            requestID,
                                                         sint_t            status );


/**
 * \brief Register for change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load
 *        Only one callback function supported in one context. If a new callback has to be used an unregister action has to be executed in front of the new registration
 * \since version 3.0.0.0
 *
 * \param pNotifyCallback               [in] notification callback. Will be called when a shared resource is modified.
 * \param resourceId                    [in] resource ID, if NULL all resource change are notified
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcRegisterSpecificNotifyOnChange_DBus_high( persIpcChangeNotif_f pNotifyCallback, const pstr_t resourceId );


/**
 * \brief Un-Register from change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load
 * \since version 3.0.0.0
 *
 * \param resourceId                    [in] resource ID, if NULL unregister from all resource change
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcUnRegisterSpecificNotifyOnChange_DBus_high( const pstr_t resourceId );


/**
 * \brief Send a change notification to all PCL instances.
 * \note  Used to notify all PCL instances about the modification of resource.
 * \since version 1.1.0.0
 *
 * \param notifyReason                 [in] the modification performed on the key
 * \param resourceId                   [in] resource ID
 * \param ldbid                        [in] logical database ID
 * \param userNo                       [in] the user ID; userNo=0 can not be used as user-ID because ‘0’ is defined as System/node
 * \param seatNo                       [in] the seat number
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t      persIpcSendChangeNotification_DBus_high(  PersIpcPCLChangeNotif_e       notifyReason,
                                                      const pstr_t                  resourceId,
                                                      uint_t                        ldbid,
                                                      uint_t                        userNo,
                                                      uint_t                        seatNo );


#ifdef __cplusplus
}
#endif /* extern "C" { */

#endif /* OSS_PERSISTENCE_COMMON_IPC_DBUS_HIGH_H */

