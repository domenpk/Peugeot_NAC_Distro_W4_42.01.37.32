#ifndef OSS_PERSISTENCE_COMMON_IPC_H
#define OSS_PERSISTENCE_COMMON_IPC_H

/**********************************************************************************************************************
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* Author: petrica.manoila@continental-corporation.com
*
* Interface: protected - IPC protocol for communication between PAS and PCL
*
* The file defines contains the defines according to
* https://collab.genivi.org/wiki/display/genivi/SysInfraEGPersistenceConceptInterface   
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author           Version  Reason
* 2016.02.04 Cosmin Cernat    2.1.0.0  Add possibilty for clients to register for change notification for specific resources.
* 2015.01.21 Petrica Manoila  2.0.0.0  Added application name parameter for PCL registration to PAS. (CR CSP_WZ#9783)
* 2014.06.18 Petrica Manoila  1.1.0.0  Add registration to NSM. Add PCL change notifications.
* 2013.02.26 Petrica Manoila  1.0.0.0  CR CSP_WZ#2739
*
**********************************************************************************************************************/

/** \defgroup PERS_COM_IPC IPC protocol API
 *  \{
 * Persistence Common library IPC component provides centralized access to the communication between
 * PAS (Persistence Administration Service) and PCL (Persistence Client Library) trough C functions.
 * This IPC protocol is based on the Genivi administration / DBUS interface specification.
 * The pers_common_ipc communication layer is based on the GLib DBus binding.
 * 
 * \image html PersCommonIPC.png "PersCommonIPC" 
 *
 *
 * Starting with version 1.1.0.0 the following functionalities were added :
 * - support for registration to NSM as shutdown client
 * - support for PCL change notifications
 * \image html PersCommonIPCExtension.png "Support for registration to NSM and PCL change notifications"
 */
#ifdef __cplusplus
extern "C"
{
#endif /* #ifdef __cplusplus */

/** \defgroup PERS_COM_IPC_IF_VERSION Interface version
 *  \{
 */
#define PERS_COM_IPC_INTERFACE_VERSION  (0x02010000U)
/** \} */

/** \defgroup PERS_COM_IPC_DEFINES_MODE Persistence mode flags
 * Persistence mode flags
 *  \{
 */
#define PERSISTENCE_MODE_LOCK           (0x0001U)   /**< Request to lock access to device */
#define PERSISTENCE_MODE_SYNC           (0x0002U)   /**< Request to synchronize the cache */
#define PERSISTENCE_MODE_UNLOCK         (0x0004U)   /**< Request to unlock access to device */
/** \} */ /* End of PERS_COM_IPC_DEFINES */

/** \defgroup PERS_COM_IPC_DEFINES_STATUS Persistence status flags
 * Persistence status flags
 *  \{
 */
#define PERSISTENCE_STATUS_LOCKED       (0x0001U)   /**< Access to device locked status flag */
#define PERSISTENCE_STATUS_ERROR        (0x8000U)   /**< Error present status flag */
/** \} */ /* End of PERS_COM_IPC_DEFINES_STATUS */


/** \defgroup PERS_COM_IPC_DEFINES_ERROR Persistence status error codes
 * Persistence status error codes
 *  \{
 */
#define PERSISTENCE_STATUS_ERROR_LOCK_FAILED    (0x01U) /**< Lock request failed */
#define PERSISTENCE_STATUS_ERROR_SYNC_FAILED    (0x02U) /**< Sync request failed */
/** \} */ /* End of PERS_COM_IPC_DEFINES_ERROR */




/*------------------------------------------------------------------------------------
 * Interface to be used by PAS (Persistence Administration Service)
 *------------------------------------------------------------------------------------
 */

/** \defgroup PERS_COM_IPC_PAS API for Persistence Administrator
 *  \{
 *  Definition of the callbacks, structures and functions used by the Persistence Administration Service 
 */

/** \defgroup PERS_COM_IPC_PAS_CALLBACKS Callbacks
 *  \{
 *  The callbacks specified here should be implemented by the Persistence Administration Service and
 *  supplied to the \ref persIpcInitPAS call trough the \ref PersAdminPASInitInfo_s
 *  initialization structure.
 */

/* Register callback signature (to be implemented by PAS) */
/**
 * \brief PCL client registration callback
 * \note  Should be implemented by PAS (Persistence Administration Service) and  used to populate the
 *        \ref PersAdminPASInitInfo_s structure passed to \ref persIpcInitPAS.
 *        Called when a client registers to PAS.
 *        The values of the input parameters (flags, timeout) are the values that the PCL client specified when 
 *        calling \ref persIpcRegisterToPAS.
 *
 * \param appName                       [in] the same application name specified in the pclInitLibrary call (the name must be unique in the system)
 * \param clientID                      [in] unique identifier assigned to the registered client
 * \param flags                         [in] flags specifying the notifications to register for (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 * \param timeout                       [in] maximum time needed to process any supported request (in milliseconds)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
typedef int     (*persIpcRegisterToPAS_f)(  const char    * appName,
                                            int             clientID,
                                            unsigned int    flags,
                                            unsigned int    timeout);

/* Un-register callback signature (to be implemented by PAS) */
/**
 * \brief PCL client un-registration callback
 * \note  Should be implemented by PAS (Persistence Administration Service) and  used to populate the
 *        \ref PersAdminPASInitInfo_s structure passed to \ref persIpcInitPAS.
 *        Called when a client un-registers from PAS.
 *        The values of the input parameter flags is the value that the PCL client specified when 
 *        calling \ref persIpcUnRegisterFromPAS.
 *
 * \param clientID                      [in] unique identifier assigned to the registered client
 * \param flags                         [in] flags specifying the notifications to un-register from (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
typedef int     (*persIpcUnRegisterFromPAS_f)(  int             clientID,
                                                unsigned int    flags);

/* PersAdminRequestCompleted callback signature (to be implemented by PAS) */
/**
 * \brief PCL request confirmation callback
 * \note  Should be implemented by PAS (Persistence Administration Service) and  used to populate the
 *        \ref PersAdminPASInitInfo_s structure passed to \ref persIpcInitPAS.
 *        Called when a client confirms a request sent by PAS.
 *        The values of the input parameters (requestID, status) are the values that the PCL client specified when 
 *        calling \ref persIpcSendConfirmationToPAS.
 *
 * \param clientID                      [in] unique identifier assigned to the registered client
 * \param requestID                     [in] unique identifier of the request sent by PAS. Should have the same value
 *                                           as the parameter requestID specified by PAS when calling 
                                             \ref persIpcSendRequestToPCL
 * \param status                        [in] the status of the request processed by PCL
 *                                           - In case of success: bitfield using any of the flags, depending on the request : ::PERSISTENCE_STATUS_LOCKED.
 *                                           - In case of error: the sum of ::PERSISTENCE_STATUS_ERROR and an error code \ref PERS_COM_IPC_DEFINES_ERROR is returned.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
typedef int     (*persIpcSendConfirmationToPAS_f)(  int             clientID,
                                                    int             requestID,
                                                    unsigned int    status);
/** \} */ /* End of PERS_COM_IPC_PAS_CALLBACKS */

/** \defgroup PERS_COM_IPC_PAS_STRUCTURES Structures
 *  \{
 */
/* PAS init struct */
typedef struct PersIpcPASInitInfo_s_
{
    persIpcRegisterToPAS_f              pRegCB;             /*!< Callback for RegisterPersAdminNotification    */
    persIpcUnRegisterFromPAS_f          pUnRegCB;           /*!< Callback for UnRegisterPersAdminNotification  */
    persIpcSendConfirmationToPAS_f      pReqCompleteCB;     /*!< Callback for PersistenceAdminRequestCompleted */
}PersAdminPASInitInfo_s;
/** \} */ /* End of PERS_COM_IPC_PAS_STRUCTURES */


/** \defgroup PERS_COM_IPC_PAS_FUNCTIONS Functions
 *  \{
 */

/**
 * \brief Initialize PAS IPC component
 * \note  An additional thread is created for communication purposes.
 *        Initialize members of the supplied PersAdminPASInitInfo_s structure before calling this function.
 *
 * \param pInitInfo                     [in] pointer to a \ref PersAdminPASInitInfo_s structure containing
 *                                           the supported callbacks
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcInitPAS( PersAdminPASInitInfo_s      * pInitInfo);


/**
 * \brief Sends a request to the PCL client specified by clientID.
 * \note  Each requestID should be unique.
 *
 * \param clientID                      [in] the client ID returned by the supplied pRegCB callback
 * \param requestID                     [in] a unique identifier generated for every request
 * \param request                       [in] the request to be sent (bitfield using a valid 
 *                                           combination of any of the following flags : 
 *                                           ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcSendRequestToPCL(    int             clientID,
                                int             requestID,
                                unsigned int    request);

/** \} */ /* End of PERS_COM_IPC_PAS_FUNCTIONS */

/** \} */ /* End of PERS_COM_IPC_PAS */


/*------------------------------------------------------------------------------------
 * Interface to be used by PCL (Persistence Client Library)
 *------------------------------------------------------------------------------------
 */

/** \defgroup PERS_COM_IPC_PCL API for Persistence Client Library
 *  \{
 *  Definition of the callbacks, structures and functions used by the Persistence Client Library
 */

 /** \defgroup PERS_COM_IPC_PCL_ENUMERATIONS Enumerations
 *  \{
 */
/* PCL change notifications */
/**
 * \since version 1.1.0.0
 */
typedef enum PersIpcPCLChangeNotif_e_
{
	PersIpcPCLChangeNotif_NoChange	= 0,	/*!< the key was not modified */
	PersIpcPCLChangeNotif_Created,			/*!< the key was created */
	PersIpcPCLChangeNotif_Changed,			/*!< the key value was changed */
	PersIpcPCLChangeNotif_Deleted,			/*!< the key was deleted */
	/* insert new entries here */
	PersIpcPCLChangeNotif_LastEntry			/*!< invalid entry */
}PersIpcPCLChangeNotif_e;
/** \} */ /* End of PERS_COM_IPC_PCL_ENUMERATIONS */
 
 /** \defgroup PERS_COM_IPC_PCL_STRUCTURES Structures
 *  \{
 */
/* Change notification structure */
/**
 * \since version 1.1.0.0
 */
typedef struct PersIpcPCLChangeNotif_s_
{
   PersIpcPCLChangeNotif_e 	keyNotifStatus;    		/*!< notification status */
   unsigned int 			ldbid;                  /*!< logical db id */
   const char * 			resourceID;             /*!< resource id */
   unsigned int 			userNo;                 /*!< user id */
   unsigned int 			seatNo;                 /*!< seat number */
} PersIpcPCLChangeNotif_s;
/** \} */ /* End of PERS_COM_IPC_PCL_STRUCTURES */
 
/** \defgroup PERS_COM_IPC_PCL_CALLBACKS Callbacks
 *  \{
 *  The callbacks specified here should be implemented by the Persistence Client Library and
 *  supplied to the \ref persIpcRegisterToPAS call trough the \ref PersAdminPCLInitInfo_s
 *  initialization structure.
 */ 

/* PersAdminRequest callback signature (to be implemented by PCL) */
/**
 * \brief PAS request callback
 * \note  Should be implemented by PCL (Persistence Client Library) and  used to populate the
 *        \ref PersAdminPCLInitInfo_s structure passed to \ref persIpcRegisterToPAS.
 *        Called when PAS performs a request by calling \ref persIpcSendRequestToPCL.
 *        The values of the input parameters (requestID, request) are the values that PAS specified when 
 *        calling \ref persIpcSendRequestToPCL.
 *
 * \param requestID                     [in] a unique identifier generated for every request
 * \param request                       [in] the request received (bitfield using a valid combination of 
 *                                           any of the following flags : 
                                             ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
typedef int     (*persIpcSendRequestToPCL_f)(   int             requestID,
                                                unsigned int    request);

/* Change notification callback signature */
/**
 * \brief Change notification callback
 * \note  Should be implemented by PCL (Persistence Client Library) and passed to \ref persIpcRegisterNotifyOnChange.
 *        Called when a shared key is modified, if the PCL instance is registered to change notifications.
 * \since version 1.1.0.0
 *
 * \param notifyStruct                  [in] notification structure, indicating the affected resource
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
typedef int		(*persIpcChangeNotif_f)( PersIpcPCLChangeNotif_s * notifyStruct );

/** \} */ /* End of PERS_COM_IPC_PCL_CALLBACKS */

/** \addtogroup PERS_COM_IPC_PCL_STRUCTURES
 *  \{
 */
/* PCL init struct  */
typedef struct PersAdminPCLInitInfo_s_
{
    persIpcSendRequestToPCL_f   pReqCB;             /*!< Callback for PersistenceAdminRequest */
}PersAdminPCLInitInfo_s;

/** \} */ /* End of PERS_COM_IPC_PCL_STRUCTURES */

/** \defgroup PERS_COM_IPC_PCL_FUNCTIONS Functions
 *  \{
 */

/**
 * \brief Register PCL client application to PAS
 * \note  Registers the PCL (Persistence Client Library) client application to PAS (Persistence Administration Service)
 *        in order to receive persistence mode change notifications (i.e. the memory access blocked/un-blocked).
 *        The initialization is performed based on the supplied pInitInfo parameter.
 *        Call \ref persIpcUnRegisterFromPAS to unregister from PAS when closing the application.
 *        Initialize members of the supplied PersAdminPCLInitInfo_s structure before calling this function.
 *
 * \param pInitInfo                     [in] pointer to a \ref PersAdminPCLInitInfo_s structure containing
 *                                           the supported callbacks
 * \param appName                       [in] the same application name specified in the pclInitLibrary call (the name must be unique in the system)
 * \param flags                         [in] bitfield using a valid combination of any of the following flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK
 * \param timeout                       [in] maximum time needed to process any supported request (in milliseconds)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcRegisterToPAS( PersAdminPCLInitInfo_s  *       pInitInfo,
                          const char              *       appName,
                          unsigned    int                 flags,
                          unsigned    int                 timeout);

/**
 * \brief Un-Register PCL client application from PAS
 * \note  Un-registers the PCL (Persistence Client Library) client application from  PAS (Persistence Administration Service) for
 *        the notifications specified trough flags.
 *        The PCL client application will no longer receive from PAS the notifications specified in flags.
 *
 * \param flags                         [in] bitfield using a valid combination of any of the following flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcUnRegisterFromPAS(   unsigned    int     flags );

/**
 * \brief Send 'request processed' confirmation to PAS.
 * \note  Sends confirmation to PAS that the request specified by requestID has been processed.
 *        The status parameter should reflect this request and could also return an error.
 *
 * \param requestID                     [in] the ID of the processed request
 * \param status                        [in] the status of the request processed by PCL
 *                                           - In case of success: bitfield using any of the following flags, depending on the request : ::PERSISTENCE_STATUS_LOCKED.
 *                                           - In case of error: the sum of ::PERSISTENCE_STATUS_ERROR and an error code \ref PERS_COM_IPC_DEFINES_ERROR is returned.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcSendConfirmationToPAS(               int     requestID,
                                    unsigned    int     status);

/**
 * \brief Register for change notifications
 * \note  Registers the PCL (Persistence Client Library) client application to notifications for change of persistent data.
 * \since version 1.1.0.0
 * \deprecated since 2.1.0.0
 * \param pNotifyCallback               [in] notification callback. Will be called when a shared resource is modified.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcRegisterNotifyOnChange(	persIpcChangeNotif_f		pNotifyCallback );

/**
 * \brief Register for change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load.
 *        Only one callback function supported in one context. If a new callback has to be used an unregister action has to be executed in front of the new registration.
 * \since version 2.1.0.0
 *
 * \param pNotifyCallback               [in] notification callback. Will be called when a shared resource is modified.
 * \param resourceId                    [in] resource ID, if NULL all resource change are notified
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcRegisterSpecificNotifyOnChange( 	persIpcChangeNotif_f		pNotifyCallback , const char *resourceId );
	
/**
 * \brief Un-Register for change notifications
 * \note  Un-Registers the PCL (Persistence Client Library) client application from notifications for change of persistent data.
 * \since version 1.1.0.0
 * \deprecated since 2.1.0.0
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcUnRegisterNotifyOnChange( void );

/**
 * \brief Un-Register from change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load.
 * \since version 2.1.0.0
 *
 * \param resourceId                    [in] resource ID, if NULL unregister from all resource change
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcUnRegisterSpecificNotifyOnChange( const char *resourceId );

/**
 * \brief Send a change notification to all PCL instances.
 * \note  Used to notify all PCL instances about the modification of resource.
 * \since version 1.1.0.0
 *
 * \param notifyReason                  [in] the modification performed on the key
 * \param resourceId					[in] resource ID
 * \param ldbid							[in] logical database ID
 * \param userNo						[in] the user ID; userNo=0 can not be used as user-ID because ‘0’ is defined as System/node
 * \param seatNo						[in] the seat number 
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcSendChangeNotification(	PersIpcPCLChangeNotif_e		notifyReason,
									const char *				resourceId,
									unsigned int				ldbid,
									unsigned int				userNo,
									unsigned int				seatNo );

/** \} */ /* End of PERS_COM_IPC_PCL_FUNCTIONS */

/** \} */ /* End of PERS_COM_IPC_PCL */


/*------------------------------------------------------------------------------------------------------------------
 * Common interface to be used both by PAS (Persistence Administration Service) and PCL (Persistence Client Library)
 *------------------------------------------------------------------------------------------------------------------
 */

/** \defgroup PERS_COM_IPC_COMMON Common API for both Persistence Administration Service and Persistence Client Library
 *  \{
 *  Definition of the callbacks and functions used by the Persistence Administration Service and Persistence Client Library
 */

/** \defgroup PERS_COM_IPC_COMMON_CALLBACKS Callbacks
 *  \{
 */ 
 
/**
 * \brief LifecycleRequest callback
 * \note  Should be implemented by applications registering to NSM as shutdown client, and passed to the \ref persIpcRegisterShutdownClient 
 * 		  call. Called when the node is shutting down (fast or normal) or an ongoing shutdown is cancelled (run up).
 * \since version 1.1.0.0
 *
 * \param requestID,					[in] the id of the request. This Id needs to be passed back to \ref persIpcLifecycleRequestComplete, when the client has 
 *											 processed the "LifecycleRequest".
 * \param request                     	[in] the type of the life cycle request. Can be NSM_SHUTDOWNTYPE_RUNUP, NSM_SHUTDOWNTYPE_NORMAL or NSM_SHUTDOWNTYPE_FAST
 *
 * \return 	NsmErrorStatus_Ok: Request was successfully processed. 
			NsmErrorStatus_ResponsePending: Processing of request started. \ref persIpcLifecycleRequestComplete will be called to pass the status after completion. 
			NsmErrorStatus_Error: An error occurred, the request could not be processed.
 */     

typedef int     (*persIpcLifecycleRequest_f)(   unsigned int    requestID,
                                                unsigned int    request);
 
 /** \} */ /* End of PERS_COM_IPC_COMMON_CALLBACKS */
 
 /** \defgroup PERS_COM_IPC_COMMON_FUNCTIONS Functions
 *  \{
 */

 /**
 * \brief Register to NSM as shutdown client.
 * \note  Registers the calling application to Node State Manager as shutdown client. Any application that registers must provide specify a \ref persIpcLifecycleRequest_f 
 *        callback in order to receive shutdown notifications.
 *        Call \ref persIpcUnRegisterShutdownClient to unregister from NSM when closing the application.
 * \since version 1.1.0.0 
 *
 * \param shutdownMode                  [in] shutdown mode for which the client wants to be informed (NSM_SHUTDOWNTYPE_NORMAL, NSM_SHUTDOWNTYPE_FAST).
 * \param timeoutMs                     [in] maximum time needed to process any supported request (in milliseconds)
 * \param pLifecycleRequestCB			[in] callback used to notify the caller in case of a shutdown
 *
 * \return based upon NsmErrorStatus_e
 */
int persIpcRegisterShutdownClient (	unsigned int 				shutdownMode,
									unsigned int				timeoutMs,
									persIpcLifecycleRequest_f	pLifecycleRequestCB);

/**
 * \brief Un-Register from NSM as shutdown client.
 * \note  Un-registers the calling application from Node State Manager as shutdown client.
 *        The client application will no longer receive NSM shutdown notifications for the specified flags.
 * \since version 1.1.0.0
 *
 * \param shutdownMode                  [in] shutdown mode for which the client wants to un-register (NSM_SHUTDOWNTYPE_NORMAL, NSM_SHUTDOWNTYPE_FAST).
 *
 * \return based upon NsmErrorStatus_e
 */
int persIpcUnRegisterShutdownClient( unsigned int 				shutdownMode );

/**
 * \brief Confirm LifecycleRequest
 * \note  The function has to be called by a shutdown client, after the "LifecycleRequest" is processed.
 * \since version 1.1.0.0
 *		  
 *
 * \param requestID                  	[in] the request Id of the called life cycle client. The value has been passed when the 
 * 											 provided \ref persIpcLifecycleRequest_f  was called.
 * \param status                     	[in] the result of processing the "LifecycleRequest". 
 * 											 NsmErrorStatus_Ok: Request successfully processed. 
 * 											 NsmErrorStatus_Error: An error occurred while processing the "LifecycleRequest".
 *
 * \return based upon NsmErrorStatus_e
 */

int persIpcLifecycleRequestComplete	( unsigned int    			requestID,
									  int						status );
									
 /** \} */ /* End of PERS_COM_IPC_COMMON_FUNCTIONS */
  
 /** \} */ /* End of PERS_COM_IPC_COMMON */


#ifdef __cplusplus
}
#endif /* extern "C" { */
/** \} */ /* End of PERS_COM_IPC */
#endif /* OSS_PERSISTENCE_COMMON_IPC_H */
