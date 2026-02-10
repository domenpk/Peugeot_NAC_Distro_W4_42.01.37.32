/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Implementation of PCL communication gate for Persistence Administration Service
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2015.01.21 uidu0250         CSP_WZ#9783 :  Added application name parameter for PCL registration to PAS
* 2014.05.23 uidu0250         CSP_WZ#9788:  Update synchronization for client notification
* 2014.05.21 uidu0250         CSP_WZ#10369 : Fixed DLT trace issue for confirmation timeout
* 2014.04.15 uidu0250         OvipRbt#12533:Changed notification timeout strategy
* 2014.03.08 uidu0250         CSP_WZ#6010:  Use pers_common flags for the communication with PCL
* 2014.02.28 uidu0250         CSP_WZ#9008:  Fixed issue in PAS callback for client un-registration
* 2013.10.24 uidu0250         CSP_WZ#6327:  Change error handling for missing PCL clients
* 2013.10.02 uidu0250         CSP_WZ#5927:  Update values for IPC request flags to match PCL v7
* 2013.04.04 uidu0250         CSP_WZ#2739:  Using PersCommonIPC for requests to PCL
* 2013.02.18 uidu0250         CSP_WZ#8849:  Block DBus client registration during Sync&Lock
* 2013.02.05 uidu0250         CSP_WZ#2211:  Fixed QAC deviations
* 2013.02.05 uidu0250         CSP_WZ#2211:  Perform rollback in case of lock&sync failed
* 2012.11.28 uidu0250         CSP_WZ#1280:  Added an additional param. to persadmin_ChangePersistenceMode to specify the need for request confirmations
* 2012.11.13 uidu0250         CSP_WZ#1280:  Initial version
*
**********************************************************************************************************************/ 


#include <stdlib.h>
#include <string.h>
#include <gio/gio.h>
#include <pthread.h>
#include <dlt.h>

#include "persComErrors.h"
#include "persComIpc.h"
#include "ssw_pers_admin_pcl.h"


/* ---------- local defines, macros, constants and type definitions ------------ */

#define	 OS_SUCCESS_CODE						0

/* #define TEST_MODE_ENABLED */

#ifdef TEST_MODE_ENABLED
#define		REG_FLAG_CLEAR						0
#define		REG_FLAG_SET						1
#endif /* TEST_MODE_ENABLED */

#define		PAS_NOTIF_CONF_WAIT_STEP			5	/* ms */


typedef struct PAS_NOTIF_CLIENT_INFO_
{
	sint32_t							      clientId;
	pstr_t							      appName;
	uint32_t							      notificationFlag;
	uint32_t							      timeoutMs;
	bool_t								   bClientNotified;
	bool_t								   bRequestConfirmed;
	struct PAS_NOTIF_CLIENT_INFO_	*	pNextClient;

}PAS_NOTIF_CLIENT_INFO, *PPAS_NOTIF_CLIENT_INFO;


/* ----------global variables. initialization of global contexts ------------ */

DLT_IMPORT_CONTEXT(persAdminSvcDLTCtx);

static PPAS_NOTIF_CLIENT_INFO             pPersRegClients            = NIL;                        /* list of clients registered for notifications */
static pthread_mutex_t                    persRegClientsListMtx      = PTHREAD_MUTEX_INITIALIZER;  /* mutex for the access to the list of registered clients */

static bool_t                             g_bBlockClientReg          = false; /* flag indicating if the DBus client registration is blocked */
static volatile bool_t                    g_bWaitForNotifConf        = false; /* flag indicating there is a notification sent and confirmations are waited */
static sint32_t                           g_s32RequestId             = 0;     /* used to identify requests */
static uint32_t                           g_ReqAdminPersMode         = 0;     /* currently requested persistence admin mode */

static uint32_t                           persistenceMode            = 0;     /* current state of the persistence from PAS p.o.v. */


#ifdef TEST_MODE_ENABLED
static pthread_t           						g_hThread            		= 0;
static volatile sint_t 							notifThreadFlag				= REG_FLAG_CLEAR;
static pthread_cond_t 							notifThreadFlagCV			= PTHREAD_COND_INITIALIZER;
static pthread_mutex_t 							notifThreadFlagMtx			= PTHREAD_MUTEX_INITIALIZER;
#endif /* TEST_MODE_ENABLED */


/* ---------------------- local functions ---------------------------------- */

/* Register callback */
static int 	persIpcRegisterCB(   const char          *   appName,
                                 int                     clientID,
                                 unsigned int            flags,
                                 unsigned int            timeout);

/* Un-register callback */
static int	persIpcUnRegisterCB( int                     clientID,
                                 unsigned int            flags);

/* PersAdminRequestCompleted callback */
static int  persIpcRequestCompletedCB( int               clientID,
                                       int               requestID,
                                       unsigned int      status);

/* Change persistence mode */
static sint_t 	persadmin_ChangePersistenceMode( const pstr_t		   pAppName,
                                                uint32_t             u32PersMode,
                                                bool_t               bWaitForConfirmation);

/* Notify a single client by the specified application name */
static sint_t  NotifyClientByAppName(  const pstr_t      pAppName,
                                       uint32_t          u32PersMode );

/* Notify all PCL clients */
static sint_t 	NotifyRegisteredClients( uint32_t         u32PersMode	);

/* Notify PCL client*/
static sint_t	NotifyClient(  uint32_t                u32PersMode,
                              sint32_t                s32RequestId,
                              PPAS_NOTIF_CLIENT_INFO  pClientInfo);

/* Confirm processing the request */
static sint_t	ConfirmRequest(   uint_t                  status,
                                 PPAS_NOTIF_CLIENT_INFO  pClientInfo);

/* Wait for confirmations from all notified clients */
static sint_t  WaitForNotificationConfirmations(void);

/* Release the list of clients registered for notifications*/
static void    ReleaseClientInfoList(PPAS_NOTIF_CLIENT_INFO	* ppClientInfoList);

#ifdef TEST_MODE_ENABLED
static void* 	ClientNotificationThread(void *lpParam);
#endif /* TEST_MODE_ENABLED */


/**
 * \brief Init the PAS IPC module
 *
 * \return 0 for success, negative value for error (see persComErrors.h)
 */
sint_t	persadmin_InitIpc(void)
{
	sint_t 					sRetVal 				= PERS_COM_SUCCESS;
	PersAdminPASInitInfo_s 	pInitInfo;

	#ifdef TEST_MODE_ENABLED

	/* Create the notification thread*/
	pthread_create(&g_hThread, NIL, ClientNotificationThread, NIL);

	#endif /* TEST_MODE_ENABLED */

	pInitInfo.pRegCB 			= persIpcRegisterCB;
	pInitInfo.pUnRegCB			= persIpcUnRegisterCB;
	pInitInfo.pReqCompleteCB	= persIpcRequestCompletedCB;

	sRetVal = persIpcInitPAS(&pInitInfo);
	if(PERS_COM_SUCCESS != sRetVal)
	{
		/* Error: the connection could not be established. */
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to establish IPC protocol for PAS with error code");
													DLT_INT(sRetVal));

			#ifdef TEST_MODE_ENABLED

			/* Signal the client notification thread */
			pthread_mutex_lock (&notifThreadFlagMtx);
			notifThreadFlag = REG_FLAG_SET;
			pthread_cond_signal (&notifThreadFlagCV);
			pthread_mutex_unlock (&notifThreadFlagMtx);

			/* Wait the client notification thread */
			pthread_join(g_hThread, NIL);

			#endif /* TEST_MODE_ENABLED */
	}
	else
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING("Successfully established IPC protocol for PAS."));
	}

	return sRetVal;
}

/**
 * \brief De-init the PAS IPC module
 *
 * \return 0 for success, negative value for error (see persComErrors.h)
 */
sint_t		persadmin_DeinitIpc(void)
{
	sint_t 	sRetVal = PERS_COM_SUCCESS;

	/* Acquire mutex on the list of registered clients */
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, 	DLT_STRING("Failed to lock client list mutex."));
		/* ignore any lock error and continue with the de-init */
	}
	else
	{
		/* Release the list of registered clients */
		ReleaseClientInfoList(&pPersRegClients);

		pthread_mutex_unlock (&persRegClientsListMtx);
	}


	#ifdef TEST_MODE_ENABLED

	/* Signal the client notification thread in case there was no client registered */
	pthread_mutex_lock (&notifThreadFlagMtx);
	notifThreadFlag = REG_FLAG_SET;
	pthread_cond_signal (&notifThreadFlagCV);
	pthread_mutex_unlock (&notifThreadFlagMtx);

	/* Wait the client notification thread */
	pthread_join(g_hThread, NIL);

	#endif /* TEST_MODE_ENABLED */

	DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("IPC protocol for PAS de-initialized."));

	return sRetVal;
}


/**
 * \brief PCL client registration callback
 *
 * \param appName                      [in] the same application name specified in the pclInitLibrary call (the name must be unique in the system)
 * \param clientID                     [in] unique identifier assigned to the registered client
 * \param flags                        [in] flags specifying the notifications to register for (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 * \param timeout                      [in] maximum time needed to process any supported request (in milliseconds)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static int persIpcRegisterCB( const char        *  appName,
                              int                  clientID,
                              unsigned int         flags,
                              unsigned int         timeout)
{
   sint_t                  sRetVal           = PERS_COM_SUCCESS;
   bool_t                  bMtxLocked        = false;
   PPAS_NOTIF_CLIENT_INFO  pClientInfo       = NIL;
   PPAS_NOTIF_CLIENT_INFO  pNewClientInfo    = NIL;

	if(NIL == appName)
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Invalid params received in PCL client registration callback."));
		sRetVal = PERS_COM_ERR_INVALID_PARAM;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Acquire mutex on the list of registered clients */
		if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bMtxLocked = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(true == g_bBlockClientReg)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Client registration failed for client with ID :");
														DLT_INT(clientID));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Registering client with ID :");
													DLT_INT(clientID));

		pClientInfo  = pPersRegClients;

		while((NIL != pClientInfo) && (NIL != pClientInfo->pNextClient))
		{
			pClientInfo = pClientInfo->pNextClient;
		}

		pNewClientInfo = (PPAS_NOTIF_CLIENT_INFO)malloc(sizeof(*pNewClientInfo));
		if(NIL == pNewClientInfo)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Error allocating memory for client info data."));
			sRetVal = PERS_COM_ERR_MALLOC;
		}
		else
		{
			memset(pNewClientInfo, 0, sizeof(*pNewClientInfo));
		}
	}
	
	if(PERS_COM_SUCCESS == sRetVal)
	{
		uint32_t	u32StrSizeInBytes = (strlen(appName) + 1) * sizeof(*(pNewClientInfo->appName));
	
		pNewClientInfo->clientId = clientID;

		/* each registered application is notified according to the registration mask */
		pNewClientInfo->notificationFlag = flags;

		/* each application will register using a specified timeout (associated to the max duration of the requested operation) */
		pNewClientInfo->timeoutMs = timeout;
	
		/* an application name is associated to the clientId, to be able to send notifications to specific applications */
		pNewClientInfo->appName = (pstr_t)malloc(u32StrSizeInBytes);
		if(NIL == pNewClientInfo->appName)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Error allocating memory for application name."));
			
			free(pNewClientInfo);
			
			sRetVal = PERS_COM_ERR_MALLOC;
		}
		else
		{
			snprintf(pNewClientInfo->appName, u32StrSizeInBytes, "%s", appName);
			
			if(NIL == pPersRegClients)
			{
				pPersRegClients = pNewClientInfo;
			}
			else
			{
				pClientInfo->pNextClient = pNewClientInfo;
			}
		}


		
	}

	if(true == bMtxLocked)
	{
		/* Release list mutex */
		pthread_mutex_unlock (&persRegClientsListMtx);
	}

	#ifdef TEST_MODE_ENABLED
	/* Notify the client notification thread */
	pthread_mutex_lock (&notifThreadFlagMtx);
	notifThreadFlag = REG_FLAG_SET;
	pthread_cond_signal (&notifThreadFlagCV);
	pthread_mutex_unlock (&notifThreadFlagMtx);
	#endif /* TEST_MODE_ENABLED */

	return sRetVal;
}


/**
 * \brief PCL client un-registration callback
 *
 * \param clientID                      [in] unique identifier assigned to the registered client
 * \param flags                         [in] flags specifying the notifications to un-register from (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static int	persIpcUnRegisterCB(int    			clientID,
								unsigned int 	flags)
{
	sint_t 					sRetVal 			= PERS_COM_SUCCESS;
	bool_t					bMtxLocked			= false;
	PPAS_NOTIF_CLIENT_INFO	pClientInfo			= NIL;
	PPAS_NOTIF_CLIENT_INFO	pPrevClientInfo		= NIL;

	/* Acquire mutex on list */
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock client list mutex."));
		sRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bMtxLocked = true;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(true == g_bBlockClientReg)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Client un-register call blocked for client with ID :");
														DLT_INT(clientID));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Un-registering client with ID :");
													DLT_INT(clientID));

		pClientInfo  = pPersRegClients;

		while(NIL != pClientInfo)
		{
			if(clientID == pClientInfo->clientId)
			{
				break;
			}

			pPrevClientInfo = pClientInfo;
			pClientInfo = pClientInfo->pNextClient;
		}

		if(NIL != pClientInfo)
		{
			/* remove specified client info */
			if(NIL == pPrevClientInfo)
			{
				pPersRegClients = pClientInfo->pNextClient;
			}
			else
			{
				pPrevClientInfo->pNextClient = pClientInfo->pNextClient;
			}

			if(NIL != pClientInfo->appName)
			{
				free(pClientInfo->appName);
			}
			free(pClientInfo);
		}
	}

	if(true == bMtxLocked)
	{
		/* Release list mutex */
		pthread_mutex_unlock (&persRegClientsListMtx);
	}

	return sRetVal;
}


/**
 * \brief PCL request confirmation callback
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
static int	persIpcRequestCompletedCB(	int				clientID,
										int 			requestID,
										unsigned int 	status)
{
	sint_t 					sRetVal 		= PERS_COM_SUCCESS;
	bool_t					bMtxLocked		= false;
	PPAS_NOTIF_CLIENT_INFO	pClientInfo		= NIL;

	DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("PersistenceAdminRequestCompleted called by client with ID :");
												DLT_INT(clientID);
												DLT_STRING("for request with ID :");
												DLT_INT(requestID);
												DLT_STRING("with status :");
												DLT_UINT(status));

	/* Acquire mutex on the list of registered clients */
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock client list mutex."));
		sRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bMtxLocked = true;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Check if the requestId is still valid */
		if(requestID != g_s32RequestId)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG, DLT_STRING("PersistenceAdminRequestCompleted ignored notification with different RequestId."));

			/* ignore notification */
			sRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Check if the sender is in the current list of notified clients */
		pClientInfo  = pPersRegClients;

		while(NIL != pClientInfo)
		{
			if(clientID == pClientInfo->clientId)
			{
				break;
			}

			pClientInfo = pClientInfo->pNextClient;
		}

		if(NIL == pClientInfo)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Invalid client confirmed the request. ID :");
														DLT_INT(pClientInfo->clientId));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		sRetVal = ConfirmRequest(	status,
								 	pClientInfo );
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Request confirmation call failed for client ID :");
														DLT_INT(pClientInfo->clientId));
		}
	}

	if(true == bMtxLocked)
	{
		/* Release mutex on the list of clients notified */
		pthread_mutex_unlock (&persRegClientsListMtx);
	}
	
	return sRetVal;
}



/**
 * \brief Change persistence mode
 *
 * \param pAppName						[in] the name of the application to notify. Use NIL for pAppName to send the request to all registered applications.
 * \param u32PersMode                   [in] flags specifying the new persistence mode (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 * \param bWaitForConfirmation          [in] if true the call will return after waiting for confirmations from all the notified clients, if false it will return after notifying
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */     
static sint_t persadmin_ChangePersistenceMode(const pstr_t	pAppName, uint32_t	u32PersMode, bool_t	bWaitForConfirmation)
{
	sint_t 					sRetVal 			= PERS_COM_SUCCESS;
	uint32_t				tmpReqAdminPersMode	= g_ReqAdminPersMode;

	g_ReqAdminPersMode = u32PersMode;

	if(NIL != pAppName)
	{
		/* Notify a single client by application name */
		sRetVal = NotifyClientByAppName(pAppName, u32PersMode);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to notify application :");
														DLT_STRING(pAppName);
														DLT_STRING("with error code:");
														DLT_INT(sRetVal));
		}
	}
	else
	{
		/* Notify all registered clients */
		sRetVal = NotifyRegisteredClients(u32PersMode);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed notifying registered clients with error code : ");
														DLT_INT(sRetVal));
		}
	}

	if((PERS_COM_SUCCESS == sRetVal) && (true == bWaitForConfirmation))
	{
		/* Wait for confirmations from the notified clients */
		sRetVal = WaitForNotificationConfirmations();
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed waiting for notified clients with error code : ");
														DLT_INT(sRetVal));
		}
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		g_ReqAdminPersMode = tmpReqAdminPersMode;
	}

	return sRetVal;
}


/**
 * \brief Notify all clients registered for the u32PersMode change
 *
 * \param pAppName						[in] the name of the application to notify
 * \param u32PersMode                   [in] flags specifying the new persistence mode (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t	NotifyClientByAppName(  const pstr_t         pAppName,
                                       uint32_t             u32PersMode )
{
	sint_t 					sRetVal 			= PERS_COM_SUCCESS;
	bool_t					bMtxLocked			= false;

	if(NIL == pAppName)
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Invalid application name."));
		sRetVal = PERS_COM_FAILURE;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Notify the specified application */
		if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bMtxLocked = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		sint32_t				s32RequestId;
		PPAS_NOTIF_CLIENT_INFO	pClientInfo			= NIL;
		PAS_NOTIF_CLIENT_INFO	tmpClientInfo;

		/* Generate a new request id */
		s32RequestId = ++g_s32RequestId;

		pClientInfo  = pPersRegClients;

		while(NIL != pClientInfo)
		{
         /* Reset internal client info */
         pClientInfo->bClientNotified     = false;
         pClientInfo->bRequestConfirmed   = false;

			if(0 == strcmp(pAppName, pClientInfo->appName))
			{
				/* Create a local copy of the client info */
				tmpClientInfo.clientId 			= pClientInfo->clientId;
				tmpClientInfo.bClientNotified	= pClientInfo->bClientNotified;
				tmpClientInfo.bRequestConfirmed	= pClientInfo->bRequestConfirmed;
				tmpClientInfo.notificationFlag	= pClientInfo->notificationFlag;
				tmpClientInfo.timeoutMs			= pClientInfo->timeoutMs;

				/* Release mutex during the client notification */
				pthread_mutex_unlock (&persRegClientsListMtx);
				bMtxLocked = false;

				/* --- no list mutex protection --- */
				sRetVal = NotifyClient(	u32PersMode,
										s32RequestId,
										&tmpClientInfo );

				if(PERS_COM_SUCCESS == sRetVal)
				{
					/* Acquire mutex to update the client info */
					pthread_mutex_lock (&persRegClientsListMtx);
					bMtxLocked = true;

					pClientInfo->bClientNotified = tmpClientInfo.bClientNotified;

					/* Update the bRequestConfirmed field only if true - the confirmation might have already been received up to this point*/
					if(true == tmpClientInfo.bRequestConfirmed)
					{
						pClientInfo->bRequestConfirmed = tmpClientInfo.bRequestConfirmed;
					}
				}
			}

			/* Go to the next registered client in the list */
			pClientInfo = pClientInfo->pNextClient;
		}
	}

	if(true == bMtxLocked)
	{
		/* Release mutex on the list of clients */
		pthread_mutex_unlock (&persRegClientsListMtx);
	}

	return sRetVal;
}


/**
 * \brief Notify all clients registered for the u32PersMode change
 *
 * \param u32PersMode                   [in] flags specifying the new persistence mode (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t NotifyRegisteredClients( uint32_t	u32PersMode	)
{
	sint_t 					sRetVal 				= PERS_COM_SUCCESS;
	bool_t					bMtxLocked			= false;
	PPAS_NOTIF_CLIENT_INFO	pClientInfo			= NIL;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock clients list mutex."));
		sRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bMtxLocked = true;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		PAS_NOTIF_CLIENT_INFO	tmpClientInfo;
		sint32_t				s32RequestId;

		/* Generate a new request id */
		s32RequestId = ++g_s32RequestId;

		/* Notify asynchronously every registered client */
		pClientInfo  = pPersRegClients;

		while(NIL != pClientInfo)
		{
			/* Reset internal client info */
			pClientInfo->bClientNotified 	= false;
			pClientInfo->bRequestConfirmed	= false;

			/* Create a local copy of the client info */
			tmpClientInfo.clientId 			= pClientInfo->clientId;
			tmpClientInfo.bClientNotified	= pClientInfo->bClientNotified;
			tmpClientInfo.bRequestConfirmed	= pClientInfo->bRequestConfirmed;
			tmpClientInfo.notificationFlag	= pClientInfo->notificationFlag;
			tmpClientInfo.timeoutMs			= pClientInfo->timeoutMs;

			/* Release mutex during the client notification */
			pthread_mutex_unlock (&persRegClientsListMtx);
			bMtxLocked = false;

			/* --- no list mutex protection --- */
			sRetVal = NotifyClient(	u32PersMode,
									s32RequestId,
									&tmpClientInfo );

			if(PERS_COM_SUCCESS != sRetVal)
			{
				break;
			}

			/* Acquire mutex to update the client info */
			pthread_mutex_lock (&persRegClientsListMtx);
			bMtxLocked = true;

			pClientInfo->bClientNotified = tmpClientInfo.bClientNotified;

			/* Update the bRequestConfirmed field only if true - the confirmation might have already been received up to this point*/
			if(true == tmpClientInfo.bRequestConfirmed)
			{
				pClientInfo->bRequestConfirmed = tmpClientInfo.bRequestConfirmed;
			}

			/* Go to the next registered client in the list */
			pClientInfo = pClientInfo->pNextClient;
		}
	}

	if(true == bMtxLocked)
	{
		/* Release mutex on the list of clients notified */
		pthread_mutex_unlock (&persRegClientsListMtx);
	}

	return sRetVal;
}


/**
 * \brief Notify the client specified by pClientInfo for the u32PersMode change
 *
 * \param u32PersMode                   [in] flags specifying the new persistence mode (bitfield using any of the flags : ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 * \param s32RequestId					[in] request id
 * \param pClientInfo					[in] pointer to the client info
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t	NotifyClient(	uint32_t				u32PersMode,
								sint32_t				s32RequestId,
								PPAS_NOTIF_CLIENT_INFO	pClientInfo)
{
	sint_t 		sRetVal 		= PERS_COM_SUCCESS;
	sint_t		commVal;

	/* Skip client registered for other notifications */
	if(0 != (((uint32_t)pClientInfo->notificationFlag) & u32PersMode))
	{
		/* Synchronous call to "PersistenceAdminRequest" */
		commVal = persIpcSendRequestToPCL(	pClientInfo->clientId,
											s32RequestId,
											u32PersMode);
		if((PERS_COM_SUCCESS != commVal) &&
		   (PERS_COM_ERR_RESPONSE_PENDING 	!= commVal))
		{
			if(PERS_COM_IPC_ERR_PCL_NOT_AVAILABLE == commVal)
			{
				/* Considered that any missing client was notified and confirmed (to avoid triggering a timeout) */
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, 	DLT_STRING("Failed to notify client with ID :");
															DLT_INT(pClientInfo->clientId);
															DLT_STRING(".Client not available."));
				pClientInfo->bRequestConfirmed = true;
			}
			else
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("PersistenceAdminRequest call failed for client with ID :");
															DLT_INT(pClientInfo->clientId);
															DLT_STRING("Flags=");
															DLT_INT(u32PersMode);
															DLT_STRING("RequestId=");
															DLT_INT(s32RequestId));
				sRetVal = PERS_COM_FAILURE;
			}
		}
		else
		{
			if(PERS_COM_SUCCESS == commVal)
			{
				/* No confirmation needed if no response is pending */
				pClientInfo->bRequestConfirmed = true;
			}
			
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_DEBUG, 	DLT_STRING("Notified client with ID :");
														DLT_INT(pClientInfo->clientId);
														DLT_STRING("Flags=");
														DLT_INT(u32PersMode);
														DLT_STRING("RequestId=");
														DLT_INT(s32RequestId));
		}
		
		pClientInfo->bClientNotified = true;
	}

	return sRetVal;
}


/**
 * \brief Confirm processing the request for the client specified by pClientInfo
 *
 * \param status                        [in] the status of the request processed by PCL
 *                                           - In case of success: bitfield using any of the flags, depending on the request : ::PERSISTENCE_STATUS_LOCKED.
 *                                           - In case of error: the sum of ::PERSISTENCE_STATUS_ERROR and an error code \ref PERS_COM_IPC_DEFINES_ERROR is returned.
 * \param pClientInfo					[in] pointer to the client info
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t	ConfirmRequest(	uint_t 					status,
								PPAS_NOTIF_CLIENT_INFO	pClientInfo)
{
	sint_t 		sRetVal 			= PERS_COM_SUCCESS;

	/* Check if this client should confirm the persistence mode change (by the registered notification mask) */
	if(0 == ((pClientInfo->notificationFlag) & g_ReqAdminPersMode))
	{
		/* Ignore client if a different state than the one specified by his mask was confirmed */
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, 	DLT_STRING("Invalid client confirmed the request.");
													DLT_INT32(pClientInfo->clientId);
													DLT_STRING("registered with flags");
													DLT_UINT32(pClientInfo->notificationFlag));

	}
	else
	{
		if(PERSISTENCE_STATUS_ERROR == (PERSISTENCE_STATUS_ERROR & status))
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("PersAdminRequestCompleted called by client with ID :");
														DLT_INT(pClientInfo->clientId);
														DLT_STRING("reported the error code:");
														DLT_UINT8((uint8_t)status));
			/* Stop waiting for notification confirmations */
			/* Mark the failed notification */
			/* The persAdminMode should be switched back to the previous value */
			/* Stop the thread checking the list of notified clients */
			g_bWaitForNotifConf = false;

			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bool_t		bFailed				= false;

			/* Check if the client status reflects the performed request */

			bFailed = false;

			/* Check request-status associations */

			if((PERSISTENCE_MODE_LOCK == (PERSISTENCE_MODE_LOCK & g_ReqAdminPersMode)) &&
			   (PERSISTENCE_MODE_LOCK == (PERSISTENCE_MODE_LOCK & pClientInfo->notificationFlag)) &&
			   (PERSISTENCE_STATUS_LOCKED != (PERSISTENCE_STATUS_LOCKED & status)))
			{
				bFailed = true;
			}

			/* additional checks should be added here if new persistence mode values/status values are added */

			if(true == bFailed)
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("PersAdminRequestCompleted called by client with ID :");
															DLT_INT(pClientInfo->clientId);
															DLT_STRING("reported an invalid status."));

				/* Stop waiting for notification confirmations */
				/* Mark the failed notification */
				/* The persAdminMode should be switched back to the previous value */
				/* Stop the thread checking the list of notified clients */
				g_bWaitForNotifConf = false;

				sRetVal = PERS_COM_FAILURE;

			}
			else
			{
				pClientInfo->bRequestConfirmed = true;
			}
		}
	}

	return sRetVal;
}


/**
 * \brief Wait for confirmations from all the notified clients
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t WaitForNotificationConfirmations(void)
{
	sint_t					sRetVal				= PERS_COM_SUCCESS;
	bool_t					bMtxLocked			= false;
	uint32_t				currentTimeout		= 0;
	bool_t					bAllClientsConfirmed= true;
	PPAS_NOTIF_CLIENT_INFO	pClientInfo			= NIL;
	bool_t					bContinue			= false;

	struct timespec 		ts;

	ts.tv_sec	= 0;
	ts.tv_nsec	= (PAS_NOTIF_CONF_WAIT_STEP * 1000000);	/* PAS_NOTIF_CONF_WAIT_STEP ms */


	/* Wait for notification confirmations */
	currentTimeout 		= 0;
	g_bWaitForNotifConf = true;

	while(true == g_bWaitForNotifConf)
	{
		/* Acquire mutex on the current list of registered clients */
		if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bMtxLocked = true;
		}

		if(PERS_COM_SUCCESS == sRetVal)
		{
			/* Check the status of every registered client notified */
			bAllClientsConfirmed 	= true;
			pClientInfo 			= pPersRegClients;
			while(NIL != pClientInfo)
			{
				bContinue	= false;

				/* ignore clients not notified */
				if(false == pClientInfo->bClientNotified)
				{
					pClientInfo = pClientInfo->pNextClient;
				    bContinue	= true;	// used instead of continue
				}

				/* skip clients that confirmed the request */
				if(false == bContinue)
				{
					if(true == pClientInfo->bRequestConfirmed)
					{
						pClientInfo = pClientInfo->pNextClient;
					    bContinue	= true;	// used instead of continue
					}
				}

				if(false == bContinue)
				{
					/* skip clients that did not manage to respond in the allocated time frame - consider that the request was confirmed */
					if(currentTimeout > pClientInfo->timeoutMs)
					{
						DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_WARN, 	DLT_STRING("Timeout when trying to notify client with ID :");
																	DLT_INT(pClientInfo->clientId);
																	DLT_STRING(" and timeout = ");
																	DLT_UINT(pClientInfo->timeoutMs));

						pClientInfo->bRequestConfirmed = true;
						pClientInfo = pClientInfo->pNextClient;
						bContinue	= true;	/* used instead of continue */
					}

					bAllClientsConfirmed = false;
					break;
				}
			}
		}
		
		if(true == bMtxLocked)
		{
			/* Release mutex on the list of clients notified */
			pthread_mutex_unlock (&persRegClientsListMtx);
		}

		if((PERS_COM_SUCCESS != sRetVal) || (true == bAllClientsConfirmed))
		{
			if(true == bAllClientsConfirmed)
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Notified all registered clients."));
			}
			break;
		}

		/* Wait only when not in timeout for any of the clients */
		if(true == g_bWaitForNotifConf)
		{
			/* sleep */
			nanosleep(&ts, NIL);

			currentTimeout += PAS_NOTIF_CONF_WAIT_STEP;
		}
	}

	return sRetVal;
}

static void ReleaseClientInfoList(PPAS_NOTIF_CLIENT_INFO	* ppClientInfoList)
{
	PPAS_NOTIF_CLIENT_INFO	pClientInfo		= NIL;
	PPAS_NOTIF_CLIENT_INFO	pClientInfoList	= NIL;

	if((NIL != ppClientInfoList) && (NIL != *ppClientInfoList))
	{
		pClientInfoList	= *ppClientInfoList;
		pClientInfo  	= pClientInfoList;

		while(NIL != pClientInfo)
		{
			pClientInfoList = pClientInfo->pNextClient;
			free(pClientInfo);
			pClientInfo  = pClientInfoList;
		}

		*ppClientInfoList = NIL;
	}
}


/* Client notification thread (test purposes only) */
#ifdef TEST_MODE_ENABLED
static void* 	ClientNotificationThread(void *lpParam)
{
	/* Wait for a DBus client registration */
	pthread_mutex_lock (&notifThreadFlagMtx);
	while (REG_FLAG_SET != (REG_FLAG_SET & notifThreadFlag))
	{
		pthread_cond_wait (&notifThreadFlagCV, &notifThreadFlagMtx);
	}
	notifThreadFlag = REG_FLAG_CLEAR;
	pthread_mutex_unlock (&notifThreadFlagMtx);


	/* TEST	NOTIFY REGISTERED CLIENTS */
	DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Notifying all registered clients of lock&sync persistence request."));
	persadmin_SendLockAndSyncRequestToPCL(NIL);

	DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Notifying all registered clients of unlock persistence request."));
	persadmin_SendUnlockRequestToPCL(NIL);

	return NIL;
}
#endif /* TEST_MODE_ENABLED */


/**
 * \brief Checks if the memory access is currently locked
 *
 * \return true if memory access is locked, false otherwise
 */
bool_t	persadmin_IsPCLAccessLocked(void)
{
	return (PERSISTENCE_MODE_LOCK == (PERSISTENCE_MODE_LOCK & persistenceMode)) ? true : false;
}


/**
 * \brief Request the PCL to lock the access to persistence data
 *
 * \param appName    [in] the name of the application to notify. Use NIL for appName to send the request to all registered applications.
 *
 * \return 0 for success, negative value for error (see persComErrors.h)
 */
sint_t	persadmin_SendLockRequestToPCL(const pstr_t			appName)
{
	sint_t 					sRetVal 				= PERS_COM_SUCCESS;

	/* Check if access is already locked */
	if(	true == persadmin_IsPCLAccessLocked())
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING("PCL access already locked."));

		/* Access already locked, return error */
		sRetVal = PERS_COM_ERR_ACCESS_DENIED;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Block DBus client registration only when all applications are notified */
		if(NIL == appName)
		{
			if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
				g_bBlockClientReg = true;
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("DBus client registration blocked."));

				pthread_mutex_unlock (&persRegClientsListMtx);
			}
		}

		persistenceMode = PERSISTENCE_MODE_LOCK;

		/* Lock */
		sRetVal = persadmin_ChangePersistenceMode(appName,  persistenceMode, true);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Lock request failed with error code : "); DLT_INT(sRetVal));

			/* Rollback - unlock access for all notified clients in case of failure */
			persistenceMode = PERSISTENCE_MODE_UNLOCK;

			persadmin_ChangePersistenceMode(appName, persistenceMode, false);

			/* Unblock DBus client registration */
			if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
				g_bBlockClientReg = false;

				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Client registration unblocked."));

				pthread_mutex_unlock (&persRegClientsListMtx);
			}
		}
		else
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING("Lock performed."));
		}
	}

	return sRetVal;
}


/**
 * \brief Unlocks the memory access for all clients registered to PAS.
 *
 * \param appName		[in] the name of the application to notify. Use NIL for appName to send the request to all registered applications.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t	persadmin_SendUnlockRequestToPCL(const pstr_t			appName)
{
	sint_t 		sRetVal 	= PERS_COM_SUCCESS;

	/* Check if access is already unlocked */
	if(	false == persadmin_IsPCLAccessLocked())
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING("PCL access already unlocked."));

		/* Access already unlocked, return error */
		sRetVal = PERS_COM_ERR_ACCESS_DENIED;
	}
	
	if(PERS_COM_SUCCESS == sRetVal)
	{
		persistenceMode = PERSISTENCE_MODE_UNLOCK;

		/* Unlock */
		sRetVal = persadmin_ChangePersistenceMode(appName, persistenceMode, false);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Unlock request failed with error code : ");
														DLT_INT(sRetVal));
		}
		else
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, DLT_STRING("Unlock performed."));
		}

		/* Unblock client registration */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&persRegClientsListMtx))
      {
         DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to lock mutex."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         g_bBlockClientReg = false;

         DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Client registration unblocked."));

         pthread_mutex_unlock (&persRegClientsListMtx);
      }

		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Client registration unblocked."));
	}

	return sRetVal;
}
