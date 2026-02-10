/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila[at]continental-corporation.com
*
* Implementation of pers_ipc_dbus_low_if.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date             Author              Reason
* 2014.01.08	   uidu0250			   CSP_WZ#8075 :  Reuse available PCL clientIDs in PAS.
* 2013.10.24	   uidu0250			   CSP_WZ#6327 :  Change error handling for missing PCL clients
* 2013.10.10       uidu0250            CSP_WZ#4689 :  Initial creation
*
**********************************************************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <poll.h>
#include <sys/timerfd.h>
#include <sys/eventfd.h>
#include <dbus/dbus.h>
#include <dlt.h>

#include "persComErrors.h"
#include "persComTypes.h"
#include "persComIpc.h"
#include "pers_ipc_dbus_if.h"
#include "pers_ipc_dbus_low_if.h"

/* ---------- local defines, macros, constants and type definitions ------------ */

#define LT_HDR                          				"COMMON_IPC >>"

#define	 OS_SUCCESS_CODE								0
#define  OS_ERROR_CODE               					(-1)
#define	 OS_INVALID_HANDLE								(-1)

#define	 PERS_IPC_INIT_DBUS_INFO_ARRAY_SIZE				((uint32_t)24)

#define  DBUS_MAIN_LOOP_THREAD_FLAG_CLEAR				0
#define	 DBUS_MAIN_LOOP_THREAD_FLAG_SET					1

#define	 PERS_IPC_POLL_TIMEOUT							(-1) /* infinite time for poll */
#define	 PERS_IPC_POLL_TIMEOUT_RET_VAL					0	 /* timeout occurrence for poll call */
#define	 PERS_IPC_POLL_FD_ARRAY_SIZE					10

#define	 PERS_IPC_EFD_BUFF_SIZE							8	/* buffer used by eventfd */

#define	 PERS_IPC_DEFAULT_DBUS_TIMEOUT					500 /* ms */

/* DBus client info */
typedef struct persIpcDBusClientInfo_s_
{
	pstr_t								busName;
	pstr_t								objName;
}persIpcDBusClientInfo_s;

/* watch object types */
typedef enum eDBusObjType_
{
	DBusObjType_None = 0,
	DBusObjType_Watch,
	DBusObjType_Timeout
} eDBusObjectType;

/* PAS requests */
typedef enum ePASRequest_
{
   PAS_REQUEST_NONE = 0,                    /* none */
   PAS_REQUEST_QUIT                         /* quit request */
} ePASRequest;

/* ----------global variables. initialization of global contexts ------------ */

DLT_IMPORT_CONTEXT(persComIpcDLTCtx);

static PersAdminPASInitInfo_s					g_pPersIpcPASInfo;		/* PAS IPC initialization struct */
static PersAdminPCLInitInfo_s					g_pPersIpcPCLInfo;		/* PCL IPC initialization struct */

static persIpcDBusClientInfo_s					**g_persIpcDBusClientInfoArray		= NIL;
static uint32_t									g_persIpcDBusClientInfoArraySize	= 0;
static pthread_mutex_t 							g_persIpcDBusClientInfoArrayMtx;	 	 		/* mutex for the access to the DBus client info array */
static uint32_t									g_persIpcDBusClientInfoMaxArraySize = 0;

static DBusConnection   						*g_pDBusConnection     				= NIL;		/* DBus connection */
static bool_t									g_bDBusConnInit						= false;
static pthread_t           						g_hDBusThread            			= 0;		/* DBus main loop thread */
static int 										g_DBusMainLoopThreadFlag;
static pthread_cond_t 							g_DBusMainLoopThreadFlagCV;
static pthread_mutex_t 							g_DBusMainLoopThreadFlagMtx;

static sint_t									g_efd;											/* event file descriptor */
static struct pollfd							g_fdPoll[PERS_IPC_POLL_FD_ARRAY_SIZE];
static sint_t 									g_snoFds							= 0;
static eDBusObjectType 							g_DBusObjType[PERS_IPC_POLL_FD_ARRAY_SIZE];		/* libdbus object type */
static DBusWatch 								* g_pWatch[PERS_IPC_POLL_FD_ARRAY_SIZE];      	/* watch "object" */
static DBusTimeout 								* g_pTimeout[PERS_IPC_POLL_FD_ARRAY_SIZE];  	/* timeout "object" */



/* ---------------------- local functions declaration ---------------------------------- */


/* PAS DBus loop thread */
static void*		persIpcPASLoopThread(void *lpParam);

/* PCL DBus loop thread */
static void* 		persIpcPCLLoopThread(void *lpParam);

/**
 * \brief 	PCL DBus initialization function
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t 		persIpcInitPCL_DBus_low(void);

/**
 * \brief 	Get DBus client ID
 *
 * \param	busName 	client DBus name
 * \param	objName		client DBus object name
 * \param	clientID	output parameter containing the associated id of the specified
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t		persIpcGetIdForDBusInfo(const 		pstr_t	busName,
											const 		pstr_t	objName,
											uint32_t			*clientID);
/**
 * \brief 	Setup the PAS DBus connection
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t		persIpcPASSetupDBusConnection(void);

/**
 * \brief 	Process DBus message queue
 *
 * \return void
 */
static void 		persIpcProcessDBusMsgQueue(void);

/**
 * \brief 	Wait for a main loop event
 *
 * \return the same as poll (-1 in case of error, positive number in case of success)
 */
static sint_t 		persIpcWaitForMainLoopEvent(void);

/**
 * \brief 	Handle timeout event
 *
 * \param	eventIdx 	index of the event object
 *
 * \return  void
 */
static void			persIpcHandleTimeoutEvent(sint_t	eventIdx);

/**
 * \brief 	Handle custom event
 *
 * \param	eventIdx 	index of the event object
 *
 * \return  true if successful, false if a QUIT request was processed
 */
static bool_t		persIpcHandleCustomRequest(sint_t eventIdx);

/**
 * \brief 	Process main loop event
 *
 * \param	eventIdx 	index of the event object
 *
 * \return  true if successful, false if a QUIT request was processed
 */
static bool_t 		persIpcProcessMainLoopEvent(sint_t	eventIdx);

/**
 * \brief 	Check main loop events
 *
 * \return  true if successful, false if a QUIT request was processed
 */
static bool_t 		persIpcCheckMainLoopEvents(void);

/**
 * \brief 	Run DBus main loop
 *
 * \return  void
 */
static void			persIpcRunMainLoop(void);

/**
 * \brief 	Setup the PCL DBus connection
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t		persIpcPCLSetupDBusConnection(void);

/**
 * \brief 	Release DBus client info
 *
 * \return 	void
 */
static void			persIpcReleaseDBusClientInfo(void);

/*-------------------------------------------------------------------------*/

/* Function to begin monitoring a new descriptor */
static dbus_bool_t 	persIpcAddWatch(DBusWatch *watch, void *data);

/* Function to stop monitoring a descriptor */
static void 		persIpcRemoveWatch(DBusWatch *watch, void *data);

/*-------------------------------------------------------------------------*/

/* Function to add a timeout */
static dbus_bool_t 	persIpcAddTimeout(DBusTimeout *timeout, void *data);

/* Function to set the timeout */
static dbus_bool_t 	persIpcSetTimeout(DBusTimeout *timeout, sint_t	sInterval);

/* Function to remove a timeout */
static void 		persIpcRemoveTimeout(DBusTimeout *timeout, void *data);

/* Callback for libdbus when timeout changed */
static void 		persIpcTimeoutToggled(DBusTimeout *timeout, void *data);

/*-------------------------------------------------------------------------*/

/* Function to unregister object path message handler */
static void 				persIpcUnregisterMsgHandler(DBusConnection *connection, void *user_data);

/* Function to unregister object path fallback */
static void  				persIpcUnregisterObjectPathFallback(DBusConnection *connection, void *user_data);

/* PAS handler for received messages */
static DBusHandlerResult 	persIpcPASMsgHandler(DBusConnection * connection, DBusMessage * message, void * user_data);

/* PCL handler for received messages */
static DBusHandlerResult 	persIpcPCLMsgHandler(DBusConnection * connection, DBusMessage * message, void * user_data);

/* Catches messages that are not directed to any of the registered object paths */
static DBusHandlerResult 	persIpcObjPathMsgFallbackHandler(DBusConnection * connection, DBusMessage * message, void * user_data);

/*-------------------------------------------------------------------------*/

/**
 * \brief 	Add the DBus client specified by pBusName and pObjName to the list
 * 			of DBus clients
 *
 * \param	pBusName 	client DBus name
 * \param	pObjName	client DBus object name
 * \param	pClientId	output parameter containing the id of the added client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcAddDBusClient(	pstr_t		pBusName,
									pstr_t		pObjName,
									puint32_t	pClientId);

/**
 * \brief 	Remove the DBus client specified by clientId
 *
 * \param	clientId 	the id of the DBus client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcRemoveDBusClient(	uint32_t	clientId );

/**
 * \brief 	Reallocate the DBus client list
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcReallocDBusClientList(void);

/**
 * \brief 	RegisterPersAdminNotification DBus method handler
 *
 * \param	pConnection DBus connection
 * \param	pMsg		DBus message received
 *
 * \return	see values for enum DBusHandlerResult
 */
static DBusHandlerResult persIpcHandleRegisterPersAdminNotification (	DBusConnection 	*pConnection,
																		DBusMessage 	*pMsg	);

/**
 * \brief 	UnregisterPersAdminNotification DBus method handler
 *
 * \param	pConnection DBus connection
 * \param	pMsg		DBus message received
 *
 * \return	see values for enum DBusHandlerResult
 */
static DBusHandlerResult persIpcHandleUnRegisterPersAdminNotification (	DBusConnection 	*pConnection,
																		DBusMessage 	*pMsg	);


/**
 * \brief 	PersAdminRequestCompleted DBus method handler
 *
 * \param	pConnection DBus connection
 * \param	pMsg		DBus message received
 *
 * \return	see values for enum DBusHandlerResult
 */
static DBusHandlerResult persIpcHandlePersAdminRequestCompleted (	DBusConnection 	*pConnection,
																	DBusMessage 	*pMsg	);

/**
 * \brief 	PersAdminRequest DBus method handler
 *
 * \param	pConnection DBus connection
 * \param	pMsg		DBus message received
 *
 * \return	see values for enum DBusHandlerResult
 */
static DBusHandlerResult persIpcHandlePersAdminRequest(	DBusConnection 	*pConnection,
														DBusMessage 	*pMsg );


/* ---------------------- implementation of public functions ---------------------------------- */

sint_t 		persIpcInitPAS_DBus_low(PersAdminPASInitInfo_s 		*pInitInfo)
{
	sint_t			sRetVal				= PERS_COM_SUCCESS;
	bool_t			bSyncObjInit		= false;

	if(true == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_low call."));
		sRetVal = PERS_COM_FAILURE;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(NIL == pInitInfo)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_low call."));
			sRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if((NIL == pInitInfo->pRegCB) 		||
		   (NIL == pInitInfo->pUnRegCB)		||
		   (NIL == pInitInfo->pReqCompleteCB))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_high call."));
			sRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			g_pPersIpcPASInfo.pRegCB 			= pInitInfo->pRegCB;
			g_pPersIpcPASInfo.pUnRegCB			= pInitInfo->pUnRegCB;
			g_pPersIpcPASInfo.pReqCompleteCB	= pInitInfo->pReqCompleteCB;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Init synchronization objects */
		if(OS_SUCCESS_CODE	!= pthread_mutex_init (&g_persIpcDBusClientInfoArrayMtx, NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create PAS DBus client list mutex."));
			sRetVal = PERS_COM_FAILURE;
		}

		if(PERS_COM_SUCCESS == sRetVal)
		{
			if(OS_SUCCESS_CODE != pthread_mutex_init (&g_DBusMainLoopThreadFlagMtx, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create PAS DBus loop thread mutex."));
				(void)pthread_mutex_destroy(&g_persIpcDBusClientInfoArrayMtx);
				sRetVal = PERS_COM_FAILURE;
			}
		}

		if(PERS_COM_SUCCESS == sRetVal)
		{
			if(OS_SUCCESS_CODE != pthread_cond_init  (&g_DBusMainLoopThreadFlagCV, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create PAS DBus loop thread cond."));
				(void)pthread_mutex_destroy(&g_DBusMainLoopThreadFlagMtx);
				(void)pthread_mutex_destroy(&g_persIpcDBusClientInfoArrayMtx);
				sRetVal = PERS_COM_FAILURE;
			}
		}

		if(PERS_COM_SUCCESS == sRetVal)
		{
			bSyncObjInit = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		g_DBusMainLoopThreadFlag = DBUS_MAIN_LOOP_THREAD_FLAG_CLEAR;

		/* Create DBus main loop thread */
		if(OS_SUCCESS_CODE != pthread_create(&g_hDBusThread, NIL, &persIpcPASLoopThread, NIL))
		{

			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create PAS DBus loop thread."));

			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Wait for DBus connection initialization */
		if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_DBusMainLoopThreadFlagMtx))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to lock PAS DBus loop thread mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			while (DBUS_MAIN_LOOP_THREAD_FLAG_SET != (DBUS_MAIN_LOOP_THREAD_FLAG_SET & (uint32_t)g_DBusMainLoopThreadFlag))
			{
				(void)pthread_cond_wait (&g_DBusMainLoopThreadFlagCV, &g_DBusMainLoopThreadFlagMtx);
			}
			(void)pthread_mutex_unlock (&g_DBusMainLoopThreadFlagMtx);
		}
	}

	if(false == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("PAS DBus connection setup failed."));

		sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_DBUS_ERROR */
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		if(true == bSyncObjInit)
		{
			(void)pthread_cond_destroy(&g_DBusMainLoopThreadFlagCV);
			(void)pthread_mutex_destroy(&g_DBusMainLoopThreadFlagMtx);
			(void)pthread_mutex_destroy(&g_persIpcDBusClientInfoArrayMtx);
		}
	}

	return sRetVal;
}


sint_t		persIpcSendRequestToPCL_DBus_low(	sint_t 			clientID,
												sint_t			requestID,
												uint_t			request)
{
	sint_t								sRetVal					= PERS_COM_SUCCESS;
	sint32_t							s32OutErrorCode			= PERS_COM_SUCCESS;
	DBusError 							errDBus;
	persIpcDBusClientInfo_s	 			dbusClientInfo;
	DBusMessage						   *pDBusMsg				= NIL;
	DBusMessage 					   *pDBusReplyMsg			= NIL;
	bool_t								bLockedClientListMtx	= false;

	memset(&dbusClientInfo, 0, sizeof(dbusClientInfo));

	DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
												DLT_STRING("persIpcSendRequestToPCL_DBus_low called..."));

	if(false == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("DBus connection not initialized."));
		sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_ERR_NO_CONNECTION */
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
													DLT_STRING("get client DBus info..."));

		/* Get client DBus info */

		/* Acquire mutex on array of DBus client info */
		if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to lock mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bLockedClientListMtx = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if((uint32_t)clientID >= g_persIpcDBusClientInfoArraySize)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
														DLT_STRING("Invalid client specified :");
														DLT_INT(clientID));
			sRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(NIL != g_persIpcDBusClientInfoArray[clientID])
		{
			uint32_t	u32StrLen = strlen(g_persIpcDBusClientInfoArray[clientID]->busName);

			dbusClientInfo.busName = (pstr_t)malloc((u32StrLen + 1) * sizeof(*(dbusClientInfo.busName)));
			if(NIL == dbusClientInfo.busName)
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Error allocating memory for client info data."));
				sRetVal = PERS_COM_ERR_MALLOC;
			}
			else
			{
				memset(dbusClientInfo.busName, 0, (u32StrLen + 1) * sizeof(*(dbusClientInfo.busName)));
				memcpy(dbusClientInfo.busName, g_persIpcDBusClientInfoArray[clientID]->busName, u32StrLen * sizeof(*(dbusClientInfo.busName)));
			}

			if(PERS_COM_SUCCESS == sRetVal)
			{
				u32StrLen = strlen(g_persIpcDBusClientInfoArray[clientID]->objName);

				dbusClientInfo.objName = (pstr_t)malloc((u32StrLen + 1) * sizeof(*(dbusClientInfo.objName)));
				if(NIL == dbusClientInfo.objName)
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
															DLT_STRING("Error allocating memory for client info data."));
					sRetVal = PERS_COM_ERR_MALLOC;
				}
				else
				{
					memset(dbusClientInfo.objName, 0, (u32StrLen + 1) * sizeof(*(dbusClientInfo.objName)));
					memcpy(dbusClientInfo.objName, g_persIpcDBusClientInfoArray[clientID]->objName, u32StrLen * sizeof(*(dbusClientInfo.objName)));
				}
			}
		}
	}

	if(true == bLockedClientListMtx)
	{
		/* Release array mutex */
		(void)pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Synchronous call to "PersistenceAdminRequest" */
		pDBusMsg = dbus_message_new_method_call(dbusClientInfo.busName,
												dbusClientInfo.objName,
												PERS_IPC_DBUS_CONSUMER_IFACE,
												PERS_IPC_DBUS_PERS_ADMIN_REQ_METHOD);
		if(NIL == pDBusMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create DBus message for PersistenceAdminRequest call."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		sint32_t	s32TmpRequest 	= (sint32_t)request;
		sint32_t	s32TmpRequestID = (sint32_t)requestID;

		if(FALSE == dbus_message_append_args(	pDBusMsg,
												DBUS_TYPE_INT32,  &s32TmpRequest,
												DBUS_TYPE_INT32,  &s32TmpRequestID,
												DBUS_TYPE_INVALID ))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to append arguments to the DBus message for PersistenceAdminRequest call."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		dbus_error_init(&errDBus);

		pDBusReplyMsg = dbus_connection_send_with_reply_and_block(	g_pDBusConnection,
																	pDBusMsg,
																	(int)PERS_IPC_DEFAULT_DBUS_TIMEOUT,
																	&errDBus);
		if(NIL == pDBusReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_connection_send_with_reply_and_block call failed with error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);

			/* consider that PCL client is not available on DBus */
			sRetVal = PERS_COM_IPC_ERR_PCL_NOT_AVAILABLE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(TRUE == dbus_set_error_from_message(&errDBus, pDBusReplyMsg))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to call PersistenceAdminRequest. Error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);

			/* consider that PCL client is not available on DBus */
			sRetVal = PERS_COM_IPC_ERR_PCL_NOT_AVAILABLE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(FALSE == dbus_message_get_args(	pDBusReplyMsg,
											&errDBus,
											DBUS_TYPE_INT32, &s32OutErrorCode,
											DBUS_TYPE_INVALID))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to get output params after PersistenceAdminRequest call. Error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
														DLT_STRING("Notified client identified by DBus Name : \"");
														DLT_STRING(dbusClientInfo.busName);
														DLT_STRING("\" and Object Path : \"");
														DLT_STRING(dbusClientInfo.objName);
														DLT_STRING("\" Flags=");
														DLT_UINT(request);
														DLT_STRING(" RequestId=");
														DLT_INT(requestID);
														DLT_STRING("\". Client returned ");
														DLT_INT32(s32OutErrorCode));
			sRetVal = s32OutErrorCode;
		}
	}

	if(NIL != pDBusReplyMsg)
	{
		dbus_message_unref(pDBusReplyMsg);
	}

	if(NIL != pDBusMsg)
	{
		dbus_message_unref(pDBusMsg);
	}

	if(NIL != dbusClientInfo.busName)
	{
		(void)free(dbusClientInfo.busName);
		dbusClientInfo.busName = NIL;
	}

	if(NIL != dbusClientInfo.objName)
	{
		(void)free(dbusClientInfo.objName);
		dbusClientInfo.objName = NIL;
	}

	return sRetVal;
}


sint_t 		persIpcRegisterToPAS_DBus_low(	PersAdminPCLInitInfo_s         *    pInitInfo,
											uint_t 								flags,
											uint_t 								timeout)
{
	sint_t			sRetVal 				= PERS_COM_SUCCESS;
	DBusError 		errDBus;
	DBusMessage		*pDBusMsg				= NIL;
	DBusMessage 	*pDBusReplyMsg			= NIL;
	sint32_t		s32OutErrorCode			= PERS_COM_SUCCESS;
	pstr_t			pUniqueName 			= NIL;

	if(NIL == pInitInfo)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameter in persIpcRegisterToPAS_DBus_low call."));
		sRetVal = PERS_COM_ERR_INVALID_PARAM;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(NIL == pInitInfo->pReqCB)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Invalid parameter in persIpcRegisterToPAS_DBus_low call."));
			sRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		g_pPersIpcPCLInfo.pReqCB			= pInitInfo->pReqCB;

		/* Init DBus connection */
		if(false == g_bDBusConnInit)
		{
			sRetVal = persIpcInitPCL_DBus_low();
			if(PERS_COM_SUCCESS != sRetVal)
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("persIpcInitPCL_DBus_low call failed with error code :");
														DLT_INT(sRetVal));
			}
		}
	}

	/* Get unique DBus name */
	if(PERS_COM_SUCCESS == sRetVal)
	{
		pUniqueName = (pstr_t)dbus_bus_get_unique_name(g_pDBusConnection);
		if(NIL == pUniqueName)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to obtain the unique DBus name."));
			sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_ERR_NO_CONNECTION */
		}
		else
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,	DLT_STRING(LT_HDR);
														DLT_STRING("Successfully obtained unique BusName :");
														DLT_STRING(pUniqueName));
		}
	}

	/* Synchronous call to "RegisterPersAdminNotification" */
	if(PERS_COM_SUCCESS == sRetVal)
	{
		pDBusMsg = dbus_message_new_method_call(PERS_IPC_DBUS_PAS_BUS_NAME,
												PERS_IPC_DBUS_PAS_OBJ_PATH,
												PERS_IPC_DBUS_PAS_IFACE,
												PERS_IPC_DBUS_REGISTER_CLIENT_METHOD);
		if(NIL == pDBusMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create DBus message for RegisterPersAdminNotification call."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		const pstr_t	pObjPath				= PERS_IPC_DBUS_CONSUMER_OBJ_PATH;
		const sint32_t	s32TmpFlags				= (sint32_t)flags;
		const uint32_t	u32TmpTimeout			= (uint32_t)timeout;

		if(FALSE == dbus_message_append_args(	pDBusMsg,
												DBUS_TYPE_STRING, &pUniqueName,
												DBUS_TYPE_STRING, &pObjPath,
												DBUS_TYPE_INT32,  &s32TmpFlags,
												DBUS_TYPE_UINT32, &u32TmpTimeout,
												DBUS_TYPE_INVALID ))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to append arguments to the DBus message for RegisterPersAdminNotification call."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		dbus_error_init(&errDBus);

		pDBusReplyMsg = dbus_connection_send_with_reply_and_block(	g_pDBusConnection,
																	pDBusMsg,
																	(int)PERS_IPC_DEFAULT_DBUS_TIMEOUT,
																	&errDBus);
		if(NIL == pDBusReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_connection_send_with_reply_and_block call failed with error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			if(TRUE == dbus_set_error_from_message(&errDBus, pDBusReplyMsg))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to call RegisterPersAdminNotification. Error :");
														DLT_STRING(errDBus.message));
				dbus_error_free(&errDBus);
				sRetVal = PERS_COM_FAILURE;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(FALSE == dbus_message_get_args(	pDBusReplyMsg,
											&errDBus,
											DBUS_TYPE_INT32, &s32OutErrorCode,
											DBUS_TYPE_INVALID))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to get output params after RegisterPersAdminNotification call. Error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			sRetVal = s32OutErrorCode;


			DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,		DLT_STRING(LT_HDR);
														DLT_STRING("DBus RegisterPersAdminNotification call returned output error code :");
														DLT_INT(s32OutErrorCode));
		}
	}

	if(NIL != pDBusReplyMsg)
	{
		dbus_message_unref(pDBusReplyMsg);
	}

	if(NIL != pDBusMsg)
	{
		dbus_message_unref(pDBusMsg);
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		if(true == g_bDBusConnInit)
		{
			uint64_t	u64Cmd;

			/* Send QUIT request to main loop */
			u64Cmd = (uint64_t)PAS_REQUEST_QUIT;

			if(OS_ERROR_CODE == write(g_efd, &u64Cmd, (sizeof(uint64_t))))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
															DLT_STRING("Failed to send QUIT request to main loop."));
				/* ignore errors received when sending quit request */
			}
			else
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
															DLT_STRING("Sending quit request to main loop."));
			}

		}
	}

	return sRetVal;
}


sint_t 		persIpcUnRegisterFromPAS_DBus_low(	uint_t 		flags)
{
	sint_t			sRetVal 				= PERS_COM_SUCCESS;
	DBusError 		errDBus;
	DBusMessage		*pDBusMsg				= NIL;
	DBusMessage 	*pDBusReplyMsg			= NIL;
	sint32_t		s32OutErrorCode			= PERS_COM_SUCCESS;
	pstr_t			pUniqueName				= NIL;
	uint64_t 		u64Cmd;

	if(false == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("DBus connection not initialized."));
		sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_ERR_NO_CONNECTION */
	}

	/* Get unique DBus name */
	if(PERS_COM_SUCCESS == sRetVal)
	{
		pUniqueName = (pstr_t)dbus_bus_get_unique_name(g_pDBusConnection);
		if(NIL == pUniqueName)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to obtain the unique DBus name."));
			sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_ERR_NO_CONNECTION */
		}
	}

	/* Synchronous call to "UnRegisterPersAdminNotification" */
	if(PERS_COM_SUCCESS == sRetVal)
	{
		pDBusMsg = dbus_message_new_method_call(PERS_IPC_DBUS_PAS_BUS_NAME,
												PERS_IPC_DBUS_PAS_OBJ_PATH,
												PERS_IPC_DBUS_PAS_IFACE,
												PERS_IPC_DBUS_UNREGISTER_CLIENT_METHOD);
		if(NIL == pDBusMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create DBus message for UnRegisterPersAdminNotification call."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			const pstr_t	pObjPath				= PERS_IPC_DBUS_CONSUMER_OBJ_PATH;
			const sint32_t	s32TmpFlags				= (sint32_t)flags;
			const uint32_t	u32TmpTimeout			= 0;

			if(FALSE == dbus_message_append_args(	pDBusMsg,
													DBUS_TYPE_STRING, &pUniqueName,
													DBUS_TYPE_STRING, &pObjPath,
													DBUS_TYPE_INT32,  &s32TmpFlags,
													DBUS_TYPE_UINT32, &u32TmpTimeout,		/* un-relevant */
													DBUS_TYPE_INVALID ))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to append arguments to the DBus message for UnRegisterPersAdminNotification call."));
				sRetVal = PERS_COM_FAILURE;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		dbus_error_init(&errDBus);

		pDBusReplyMsg = dbus_connection_send_with_reply_and_block(	g_pDBusConnection,
																	pDBusMsg,
																	(int)PERS_IPC_DEFAULT_DBUS_TIMEOUT,
																	&errDBus);
		if(NIL == pDBusReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_connection_send_with_reply_and_block call failed with error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			if(TRUE == dbus_set_error_from_message(&errDBus, pDBusReplyMsg))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to call UnRegisterPersAdminNotification. Error :");
														DLT_STRING(errDBus.message));
				dbus_error_free(&errDBus);
				sRetVal = PERS_COM_FAILURE;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(FALSE == dbus_message_get_args(	pDBusReplyMsg,
											&errDBus,
											DBUS_TYPE_INT32, &s32OutErrorCode,
											DBUS_TYPE_INVALID))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to get output params after UnRegisterPersAdminNotification call. Error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			sRetVal = s32OutErrorCode;

			DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
													DLT_STRING("DBus UnRegisterPersAdminNotification call returned output error code :");
													DLT_INT(s32OutErrorCode));
		}
	}

	if(NIL != pDBusReplyMsg)
	{
		dbus_message_unref(pDBusReplyMsg);
	}

	if(NIL != pDBusMsg)
	{
		dbus_message_unref(pDBusMsg);
	}

	/* Send QUIT request to main loop */
	u64Cmd = (uint64_t)PAS_REQUEST_QUIT;

	if(OS_ERROR_CODE == write(g_efd, &u64Cmd, (sizeof(uint64_t))))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to send QUIT request to main loop."));
		/* ignore errors received when sending quit request */
	}
	else
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("Sending quit request to main loop."));
	}

	return sRetVal;
}


sint_t 		persIpcSendConfirmationToPAS_DBus_low(	sint_t 	requestID,
													uint_t 	status)
{
	sint_t			sRetVal 			= PERS_COM_SUCCESS;
	DBusError 		errDBus;
	DBusMessage		*pDBusMsg			= NIL;
	DBusMessage 	*pDBusReplyMsg		= NIL;
	sint32_t		s32OutErrorCode		= PERS_COM_SUCCESS;

	if(false == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("DBus connection not initialized."));
		sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_ERR_NO_CONNECTION */
	}

	/* Synchronous call to "PersistenceAdminRequestCompleted" */
	if(PERS_COM_SUCCESS == sRetVal)
	{
		pDBusMsg = dbus_message_new_method_call(PERS_IPC_DBUS_PAS_BUS_NAME,
												PERS_IPC_DBUS_PAS_OBJ_PATH,
												PERS_IPC_DBUS_PAS_IFACE,
												PERS_IPC_DBUS_REQUEST_COMPLETED_METHOD);
		if(NIL == pDBusMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create DBus message for PersistenceAdminRequestCompleted call."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			const uint32_t	u32RequestID 	= (uint32_t)requestID;
			const sint32_t	s32Status		= (sint32_t)status;

			if(FALSE == dbus_message_append_args(	pDBusMsg,
													DBUS_TYPE_UINT32, &u32RequestID,
													DBUS_TYPE_INT32, &s32Status,
													DBUS_TYPE_INVALID ))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to append arguments to the DBus message for PersistenceAdminRequestCompleted call."));
				sRetVal = PERS_COM_FAILURE;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		dbus_error_init(&errDBus);

		pDBusReplyMsg = dbus_connection_send_with_reply_and_block(	g_pDBusConnection,
																	pDBusMsg,
																	(int)PERS_IPC_DEFAULT_DBUS_TIMEOUT,
																	&errDBus);
		if(NIL == pDBusReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_connection_send_with_reply_and_block call failed with error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			if(TRUE == dbus_set_error_from_message(&errDBus, pDBusReplyMsg))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to call PersistenceAdminRequestCompleted. Error :");
														DLT_STRING(errDBus.message));
				dbus_error_free(&errDBus);
				sRetVal = PERS_COM_FAILURE;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(FALSE == dbus_message_get_args(	pDBusReplyMsg,
											&errDBus,
											DBUS_TYPE_INT32, &s32OutErrorCode,
											DBUS_TYPE_INVALID))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to get output params after PersistenceAdminRequestCompleted call. Error :");
													DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			sRetVal = s32OutErrorCode;

			DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,	DLT_STRING(LT_HDR);
													DLT_STRING("DBus PersistenceAdminRequestCompleted call returned output error code :");
													DLT_INT(s32OutErrorCode));
		}
	}

	if(NIL != pDBusReplyMsg)
	{
		dbus_message_unref(pDBusReplyMsg);
	}

	if(NIL != pDBusMsg)
	{
		dbus_message_unref(pDBusMsg);
	}

	return sRetVal;
}

/* ---------------------- implementation of local functions ---------------------------------- */

static sint_t persIpcInitPCL_DBus_low(void)
{

	sint_t			sRetVal					= PERS_COM_SUCCESS;
	bool_t			bSyncInitialized		= false;

	if(true == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_low call."));
		sRetVal = PERS_COM_FAILURE;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(0 != pthread_mutex_init (&g_DBusMainLoopThreadFlagMtx, NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			if(0 != pthread_cond_init  (&g_DBusMainLoopThreadFlagCV, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create thread cond."));
				(void)pthread_mutex_destroy(&g_DBusMainLoopThreadFlagMtx);
				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
				bSyncInitialized = true;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		g_DBusMainLoopThreadFlag = 0;

		if(0 != pthread_create(&g_hDBusThread, NIL, &persIpcPCLLoopThread, NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create thread."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			/* Wait for DBus connection */
			if(0 != pthread_mutex_lock (&g_DBusMainLoopThreadFlagMtx))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Failed to lock mutex."));
				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
				while (DBUS_MAIN_LOOP_THREAD_FLAG_SET != g_DBusMainLoopThreadFlag)
				{
					(void)pthread_cond_wait (&g_DBusMainLoopThreadFlagCV, &g_DBusMainLoopThreadFlagMtx);
				}
				(void)pthread_mutex_unlock (&g_DBusMainLoopThreadFlagMtx);
			}
		}
	}

	/* Check DBus connection status */
	if(false == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("PCL DBus connection setup failed."));

		if(PERS_COM_SUCCESS != sRetVal)
		{
			sRetVal = PERS_COM_FAILURE; /* PERS_COM_IPC_DBUS_ERROR */
		}
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		if(true == bSyncInitialized)
		{
			(void)pthread_cond_destroy(&g_DBusMainLoopThreadFlagCV);
			(void)pthread_mutex_destroy(&g_DBusMainLoopThreadFlagMtx);
		}
	}

	return sRetVal;
}


static DBusHandlerResult persIpcHandlePersAdminRequest(	DBusConnection 	*pConnection,
														DBusMessage 	*pMsg )
{
	sint_t					sRetVal			= PERS_COM_SUCCESS;
	sint32_t				s32RequestId;
	sint32_t				s32Request;
	DBusMessage 			*pReplyMsg;
	DBusError 				errDBus;
	bool_t					bContinue		= true;
	bool_t					bReplySent		= false;

	dbus_error_init (&errDBus);

	/* Get arguments */
	if(FALSE == dbus_message_get_args(	pMsg, &errDBus,	DBUS_TYPE_INT32,  	&s32Request,
														DBUS_TYPE_INT32, 	&s32RequestId,
														DBUS_TYPE_INVALID))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_args call failed with error:");
													DLT_STRING(errDBus.message));

		pReplyMsg = dbus_message_new_error(pMsg, errDBus.name, errDBus.message);
		if(NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_get_args call failed."));
		}
		else
		{
			if(FALSE == dbus_connection_send(pConnection, pReplyMsg, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
			}
			else
			{
				dbus_connection_flush(pConnection);
			}

			dbus_message_unref(pReplyMsg);
		}

		dbus_error_free(&errDBus);

		bContinue	= false;
		bReplySent	= true;
	}

	if(true == bContinue)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("PersAdminRequest called with requestId=");
													DLT_INT32(s32RequestId);
													DLT_STRING("and request=");
													DLT_INT32(s32Request));

		/* Forward the call to the PCL callback */
		sRetVal = g_pPersIpcPCLInfo.pReqCB(	s32RequestId,
											(uint_t)s32Request );
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("PersistenceAdminRequest client callback failed with error code :");
													DLT_INT(sRetVal));
		}
	}

	/* Send reply message */
	if(false == bReplySent)
	{
		pReplyMsg = dbus_message_new_method_return(pMsg);
		if (NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_new_method_return call failed."));
		}
		else
		{
			if (FALSE == dbus_message_append_args(pReplyMsg, 	DBUS_TYPE_INT32, &sRetVal,
																DBUS_TYPE_INVALID))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_append_args call failed."));
			}
			else
			{
				if (FALSE == dbus_connection_send(pConnection, pReplyMsg, 0))
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
				}
				else
				{
					dbus_connection_flush(pConnection);
				}
			}

			dbus_message_unref(pReplyMsg);
		}
	}

	return DBUS_HANDLER_RESULT_HANDLED;

}


static dbus_bool_t persIpcAddWatch(DBusWatch *watch, void *data)
{
	dbus_bool_t bRetVal 	= FALSE;
	bool_t		bContinue	= true;

	if(NIL == watch)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameters received in AddWatch callback!"));
		bContinue = false;
	}

	if(true == bContinue)
	{
		if(PERS_IPC_POLL_FD_ARRAY_SIZE <= g_snoFds)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
													DLT_STRING("Not enough memory to add watch!"));
			bContinue = false;
		}
	}

	if(true == bContinue)
	{
		/* check what conditions should be monitored on the fd */
		uint_t sWatchFlags = dbus_watch_get_flags(watch);

		g_DBusObjType[g_snoFds] = DBusObjType_Watch;
		g_pWatch[g_snoFds]		= watch;
		g_fdPoll[g_snoFds].fd	= dbus_watch_get_unix_fd(watch);

		if(TRUE == dbus_watch_get_enabled(watch))
		{
			if(DBUS_WATCH_READABLE == (DBUS_WATCH_READABLE & sWatchFlags))
			{
				g_fdPoll[g_snoFds].events |= POLLIN;
			}

			if(DBUS_WATCH_WRITABLE == (DBUS_WATCH_WRITABLE & sWatchFlags))
			{
				g_fdPoll[g_snoFds].events |= POLLOUT;
			}

			++g_snoFds;
		}

		bRetVal = TRUE;
	}

	return bRetVal;
}


static void persIpcRemoveWatch(DBusWatch *watch, void *data)
{
	sint_t	idx;

	if(NIL == watch)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameters received in RemoveWatch callback!"));
	}
	else
	{
		for(idx = g_snoFds - 1; idx > 0; --idx)
		{
			if(watch == g_pWatch[idx])
			{
				break;
			}
		}

		if(idx > 0)
		{
			--g_snoFds;
			while(g_snoFds > idx)
			{
				g_fdPoll[idx] 		= g_fdPoll[idx + 1];
				g_DBusObjType[idx]	= g_DBusObjType[idx + 1];
				g_pWatch[idx] 		= g_pWatch[idx + 1];
				g_pTimeout[idx]		= g_pTimeout[idx + 1];
				++idx;
			}

			g_fdPoll[g_snoFds].fd 	= OS_INVALID_HANDLE;
			g_DBusObjType[g_snoFds]	= DBusObjType_None;
		}
	}
}


static dbus_bool_t persIpcSetTimeout(DBusTimeout *timeout, sint_t	sInterval)
{
	dbus_bool_t bRetVal 	= FALSE;

	sint_t	fdTimer = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
	if(OS_ERROR_CODE == fdTimer)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("timerfd_create call failed with error :");
													DLT_STRING(strerror(errno)));
	}else
	{
		struct itimerspec its = { .it_value= {sInterval/1000, sInterval%1000} };

		if(OS_ERROR_CODE == timerfd_settime(fdTimer, 0, &its, NULL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("timerfd_settime call failed with error :");
														DLT_STRING(strerror(errno)));
		}
		else
		{
			g_DBusObjType[g_snoFds] 	= DBusObjType_Timeout;
			g_pTimeout[g_snoFds]		= timeout;
			g_fdPoll[g_snoFds].fd		= fdTimer;
			g_fdPoll[g_snoFds].events	|= POLLIN;

			++g_snoFds;

			bRetVal = TRUE;
		}
	}

	return bRetVal;
}


static dbus_bool_t persIpcAddTimeout(DBusTimeout *timeout, void *data)
{
	dbus_bool_t bRetVal 	= FALSE;
	bool_t		bContinue	= true;

	if(NIL == timeout)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameters received in AddTimeout callback!"));
		bContinue = false;
	}

	if(true == bContinue)
	{
		if(PERS_IPC_POLL_FD_ARRAY_SIZE <= g_snoFds)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
													DLT_STRING("Not enough memory to add timeout!"));
			bContinue = false;
		}
	}

	if(true == bContinue)
	{
		sint_t	sInterval = dbus_timeout_get_interval(timeout);

		if(sInterval > 0)
		{
			if(TRUE == dbus_timeout_get_enabled(timeout))
			{
				bRetVal = persIpcSetTimeout(timeout, sInterval);
			}
		}
	}

   return bRetVal;
}


static void persIpcRemoveTimeout(DBusTimeout *timeout, void *data)
{
	sint_t	idx;

	if(NIL == timeout)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameters received in RemoveTimeout callback!"));
	}
	else
	{
		for(idx = g_snoFds - 1; idx > 0; --idx)
		{
			if(timeout == g_pTimeout[idx])
			{
				break;
			}
		}

		if(idx > 0)
		{
			if(OS_ERROR_CODE == close(g_fdPoll[idx].fd))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("Failed to close fd with error :");
															DLT_STRING(strerror(errno)));
			}

			--g_snoFds;
			while(g_snoFds > idx)
			{
				g_fdPoll[idx] 		= g_fdPoll[idx + 1];
				g_DBusObjType[idx]	= g_DBusObjType[idx + 1];
				g_pWatch[idx] 		= g_pWatch[idx + 1];
				g_pTimeout[idx]		= g_pTimeout[idx + 1];
				++idx;
			}

			g_fdPoll[g_snoFds].fd 	= OS_INVALID_HANDLE;
			g_DBusObjType[g_snoFds]	= DBusObjType_None;
		}
	}
}


static void persIpcTimeoutToggled(DBusTimeout *timeout, void *data)
{
	sint_t	idx;

	if(NIL == timeout)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,	DLT_STRING(LT_HDR);
												DLT_STRING("Invalid parameters received in TimeoutToggled callback!"));
	}
	else
	{
		for(idx = g_snoFds; idx > 0; --idx)
		{
			if(timeout == g_pTimeout[idx])
			{
				break;
			}
		}

		if(idx > 0)
		{
			sint_t	sInterval = (TRUE==dbus_timeout_get_enabled(timeout))?dbus_timeout_get_interval(timeout):0;
			struct itimerspec its = { .it_value= {sInterval/1000, sInterval%1000} };

			DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
														DLT_STRING("persIpcTimeoutToggled called. enabled =");
														DLT_INT(TRUE == dbus_timeout_get_enabled(timeout) ? 1 : 0);
														DLT_STRING("interval =");
														DLT_INT(dbus_timeout_get_interval(timeout));
														DLT_STRING("ms");
														DLT_INT(idx);
														DLT_STRING("of");
														DLT_INT(g_snoFds));

			if(OS_ERROR_CODE == timerfd_settime(g_fdPoll[idx].fd, 0, &its, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("timerfd_settime call failed with error :");
															DLT_STRING(strerror(errno)));
			}
		}
	}
}


static void persIpcUnregisterMsgHandler(DBusConnection *connection, void *user_data)
{
	DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
												DLT_STRING("persIpcUnregisterMsgHandler called"));
}


static void  persIpcUnregisterObjectPathFallback(DBusConnection *connection, void *user_data)
{
	DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
												DLT_STRING("persIpcUnregisterObjectPathFallback called"));
}


static DBusHandlerResult persIpcPASMsgHandler(DBusConnection * connection, DBusMessage * message, void * user_data)
{
   DBusHandlerResult 	result 		= DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
   pstr_t				pIfName		= NIL;
   pstr_t				pMethodName = NIL;
   bool_t				bContinue	= true;


   if(DBUS_MESSAGE_TYPE_METHOD_CALL != dbus_message_get_type(message))
   {
	   /* Ignore messages different than method calls */
	   bContinue = false;
   }

   if(true == bContinue)
   {
	   /* Check DBus interface */
	   pIfName = (pstr_t)dbus_message_get_interface(message);
	   if(NIL == pIfName)
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_interface call failed."));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   if(0 != strcmp(PERS_IPC_DBUS_PAS_IFACE, pIfName))
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
													DLT_STRING("Unknown message. Invalid interface specified :");
													DLT_STRING(pIfName));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   /* Check DBus method */
	   pMethodName = (pstr_t)dbus_message_get_member(message);
	   if(NIL == pMethodName)
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_member call failed."));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   if(0 == strcmp(PERS_IPC_DBUS_REGISTER_CLIENT_METHOD, pMethodName))
	   {
		   result = persIpcHandleRegisterPersAdminNotification(connection, message);
	   }
	   else
	   {
		   if(0 == strcmp(PERS_IPC_DBUS_UNREGISTER_CLIENT_METHOD, pMethodName))
		   {
			   result = persIpcHandleUnRegisterPersAdminNotification(connection, message);
		   }
		   else
		   {
			   if(0 == strcmp(PERS_IPC_DBUS_REQUEST_COMPLETED_METHOD, pMethodName))
			   {
				   result = persIpcHandlePersAdminRequestCompleted(connection, message);
			   }
		   }
	   }
   }

   return result;
}


static DBusHandlerResult persIpcPCLMsgHandler(DBusConnection * connection, DBusMessage * message, void * user_data)
{
   DBusHandlerResult 	result 		= DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
   pstr_t				pIfName		= NIL;
   pstr_t				pMethodName = NIL;
   bool_t				bContinue	= true;

   if(DBUS_MESSAGE_TYPE_METHOD_CALL != dbus_message_get_type(message))
   {
	   /* ignore messages different than method calls */
	   bContinue = false;
   }

   if(true == bContinue)
   {
	   /* Check DBus interface */
	   pIfName = (pstr_t)dbus_message_get_interface(message);
	   if(NIL == pIfName)
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_interface call failed."));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   if(0 != strcmp(PERS_IPC_DBUS_CONSUMER_IFACE, pIfName))
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
													DLT_STRING("Unknown message. Invalid interface specified :");
													DLT_STRING(pIfName));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   /* Check DBus method */
	   pMethodName = (pstr_t)dbus_message_get_member(message);
	   if(NIL == pMethodName)
	   {
		   DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_member call failed."));
		   bContinue = false;
	   }
   }

   if(true == bContinue)
   {
	   if(0 == strcmp(PERS_IPC_DBUS_PERS_ADMIN_REQ_METHOD, pMethodName))
	   {
		   result = persIpcHandlePersAdminRequest(connection, message);
	   }
   }

   return result;
}


static DBusHandlerResult persIpcObjPathMsgFallbackHandler(DBusConnection * connection, DBusMessage * message, void * user_data)
{
   DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;

   return result;
}


static sint_t persIpcAddDBusClient(	pstr_t		pBusName,
									pstr_t		pObjName,
									puint32_t	pClientId)
{
	sint_t					sRetVal					= PERS_COM_SUCCESS;
	bool_t					bClientListMtxLocked	= false;
	bool_t					bContinue				= true;
	bool_t					bFoundFreeSpot			= false;
	uint32_t				u32ClientIdx			= 0;

	persIpcDBusClientInfo_s	 *pNewClientInfo					= NIL;

	/* Acquire mutex on array of DBus client info */
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("Failed to lock mutex."));
		sRetVal	  	= PERS_COM_FAILURE;
		bContinue 	= false;
	}
	else
	{
		bClientListMtxLocked = true;
	}

	if(true == bContinue)
	{
		/* Check for unused ids */
		for(u32ClientIdx = 0; u32ClientIdx < g_persIpcDBusClientInfoArraySize; ++u32ClientIdx)
		{
			if(NIL == g_persIpcDBusClientInfoArray[u32ClientIdx])
			{
				bFoundFreeSpot = true;
				break;
			}
		}

		/* Realloc the DBus client list if needed */
		if((false == bFoundFreeSpot) && (g_persIpcDBusClientInfoArraySize >= g_persIpcDBusClientInfoMaxArraySize))
		{
			sRetVal = persIpcReallocDBusClientList();
			if(PERS_COM_SUCCESS != sRetVal)
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("Error reallocating DBus client list."));
				bContinue = false;
			}
		}
	}

	if(true == bContinue)
	{
		/* Add DBus info for the new client */
		pNewClientInfo = (persIpcDBusClientInfo_s*)malloc(sizeof(*pNewClientInfo));
		if(NIL == pNewClientInfo)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Error allocating memory for client info."));
			sRetVal 	= PERS_COM_ERR_MALLOC;
			bContinue 	= false;
		}
		else
		{
			memset(pNewClientInfo, 0, sizeof(*pNewClientInfo));
		}
	}

	if(true == bContinue)
	{
		uint32_t	u32StrLen = strlen(pBusName);

		/* received Bus Name should be a null terminated string */
		pNewClientInfo->busName = (pstr_t)malloc((u32StrLen + 1) * sizeof(*(pNewClientInfo->busName)));
		if(NIL == pNewClientInfo->busName)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Error allocating memory for client info data (busName)."));
			sRetVal 	= PERS_COM_ERR_MALLOC;
			bContinue 	= false;
		}
		else
		{
			memset(pNewClientInfo->busName, 0, (u32StrLen + 1) * sizeof(*(pNewClientInfo->busName)));
			memcpy(pNewClientInfo->busName, pBusName, (u32StrLen * sizeof(*(pNewClientInfo->busName))));
		}
	}

	if(true == bContinue)
	{
		uint32_t	u32StrLen = strlen(pObjName);

		/* received object name should be a null terminated string */
		pNewClientInfo->objName = (pstr_t)malloc((u32StrLen + 1) * sizeof(*(pNewClientInfo->objName)));
		if(NIL == pNewClientInfo->objName)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Error allocating memory for client info data (objName)."));
			sRetVal 	= PERS_COM_ERR_MALLOC;
			bContinue 	= false;
		}
		else
		{
			memset(pNewClientInfo->objName, 0, (u32StrLen + 1) * sizeof(*(pNewClientInfo->objName)));
			memcpy(pNewClientInfo->objName, pObjName, (u32StrLen * sizeof(*(pNewClientInfo->objName))));
		}
	}

	if(true == bContinue)
	{
		if(true == bFoundFreeSpot)
		{
			*pClientId = u32ClientIdx;
		}
		else
		{
			*pClientId = g_persIpcDBusClientInfoArraySize++;
		}

		g_persIpcDBusClientInfoArray[*pClientId] = pNewClientInfo;
		pNewClientInfo = NIL;

		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("ClientId :");
													DLT_UINT32(*pClientId);
													DLT_STRING("for BusName :");
													DLT_STRING(pBusName);
													DLT_STRING("and ObjName :");
													DLT_STRING(pObjName));
	}

	if(true == bClientListMtxLocked)
	{
		(void)pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
	}

	if(NIL != pNewClientInfo)
	{
		if(NIL != pNewClientInfo->busName)
		{
			(void)free(pNewClientInfo->busName);
		}

		if(NIL != pNewClientInfo->objName)
		{
			(void)free(pNewClientInfo->objName);
		}

		(void)free(pNewClientInfo);

		pNewClientInfo = NIL;
	}

	return sRetVal;
}


static sint_t persIpcRemoveDBusClient(	uint32_t	clientId )
{
	sint_t					sRetVal					= PERS_COM_SUCCESS;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("Failed to lock mutex."));
		sRetVal = PERS_COM_FAILURE;
	}
	else
	{
		if(NIL != g_persIpcDBusClientInfoArray[clientId])
		{
			if(NIL != g_persIpcDBusClientInfoArray[clientId]->busName)
			{
				(void)free(g_persIpcDBusClientInfoArray[clientId]->busName);
			}

			if(NIL != g_persIpcDBusClientInfoArray[clientId]->objName)
			{
				(void)free(g_persIpcDBusClientInfoArray[clientId]->objName);
			}

			(void)free(g_persIpcDBusClientInfoArray[clientId]);
			g_persIpcDBusClientInfoArray[clientId] = NIL;
		}

		(void)pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
	}

	return sRetVal;
}


static sint_t persIpcReallocDBusClientList(void)
{
	sint_t					sRetVal									= PERS_COM_SUCCESS;
	persIpcDBusClientInfo_s	**tmpPersIpcDBusClientInfoArray			= NIL;
	uint32_t				tmpPersIpcDBusClientInfoMaxArraySize	= g_persIpcDBusClientInfoMaxArraySize;

	if(g_persIpcDBusClientInfoArraySize > 0)
	{
		g_persIpcDBusClientInfoMaxArraySize *= 2;
	}
	else
	{
		g_persIpcDBusClientInfoMaxArraySize = PERS_IPC_INIT_DBUS_INFO_ARRAY_SIZE;
	}

	tmpPersIpcDBusClientInfoArray = (persIpcDBusClientInfo_s **)realloc(g_persIpcDBusClientInfoArray, g_persIpcDBusClientInfoMaxArraySize * sizeof(*g_persIpcDBusClientInfoArray));
	if(NIL == tmpPersIpcDBusClientInfoArray)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("Error re-allocating memory for client info mapping list."));
		g_persIpcDBusClientInfoMaxArraySize = tmpPersIpcDBusClientInfoMaxArraySize;
		sRetVal 	= PERS_COM_ERR_MALLOC;
	}
	else
	{
		g_persIpcDBusClientInfoArray = tmpPersIpcDBusClientInfoArray;
		memset(g_persIpcDBusClientInfoArray + tmpPersIpcDBusClientInfoMaxArraySize, 0, (g_persIpcDBusClientInfoMaxArraySize - tmpPersIpcDBusClientInfoMaxArraySize) * sizeof(*g_persIpcDBusClientInfoArray));
	}

	return sRetVal;
}


static DBusHandlerResult persIpcHandleRegisterPersAdminNotification (	DBusConnection 	*pConnection,
																		DBusMessage 	*pMsg	)
{
	sint_t					sRetVal				= PERS_COM_SUCCESS;
	sint_t					tmpRetVal;
	uint32_t				clientId;

	DBusMessage 			*pReplyMsg;
	DBusError 				errDBus;
	pstr_t					pBusName 			= NIL;
	pstr_t					pObjName			= NIL;
	sint32_t				sNotificationFlag;
	uint32_t				uTimeoutMs;
	bool_t					bContinue				= true;
	bool_t					bReplySent				= false;


	dbus_error_init (&errDBus);

	/* Get arguments */
	if(FALSE == dbus_message_get_args(	pMsg, &errDBus, DBUS_TYPE_STRING, &pBusName,
														DBUS_TYPE_STRING, &pObjName,
														DBUS_TYPE_INT32,  &sNotificationFlag,
														DBUS_TYPE_UINT32, &uTimeoutMs,
														DBUS_TYPE_INVALID))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_args call failed with error:");
													DLT_STRING(errDBus.message));

		pReplyMsg = dbus_message_new_error(pMsg, errDBus.name, errDBus.message);
		if(NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_get_args call failed."));
		}
		else
		{
			if(FALSE == dbus_connection_send(pConnection, pReplyMsg, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
			}
			else
			{
				dbus_connection_flush(pConnection);
			}

			dbus_message_unref(pReplyMsg);
		}

		dbus_error_free(&errDBus);

		bContinue	= false;
		bReplySent	= true;
	}

	if(true == bContinue)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("RegisterPersAdminNotification called for BusName :");
													DLT_STRING(pBusName);
													DLT_STRING("and ObjName :");
													DLT_STRING(pObjName);
													DLT_STRING("with params : NotificationFlag=");
													DLT_INT(sNotificationFlag);
													DLT_STRING(" TimeoutMs=");
													DLT_UINT(uTimeoutMs));

		/* Check if the client is already registered */
		tmpRetVal = persIpcGetIdForDBusInfo(pBusName,
											pObjName,
											&clientId);
		if(PERS_COM_SUCCESS == tmpRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR);
													DLT_STRING("DBus client already registered with BusName :");
													DLT_STRING(pBusName);
													DLT_STRING("and ObjName :");
													DLT_STRING(pObjName));
			bContinue = false;
			/* do not return an error. the status is "already done" */
		}
	}

	if(true == bContinue)
	{
		/* Add the DBus client to the list */
		sRetVal = persIpcAddDBusClient(	pBusName,
										pObjName,
										&clientId);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to add the DBus client to the list. Error :");
														DLT_INT(sRetVal));
			bContinue = false;
		}
	}

	if(true == bContinue)
	{
		/* Forward the call to the PAS callback */
		sRetVal = g_pPersIpcPASInfo.pRegCB(	(sint_t)clientId,				/* clientId is the array index */
											(uint_t)sNotificationFlag,
											uTimeoutMs);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
														DLT_STRING("RegisterPersAdminNotification client callback failed with error code :");
														DLT_INT(sRetVal));

			/*
			 * remove the registered client if the PAS callback returned an error,
			 * and forward the error to the PCL client
			 */
			(void)persIpcRemoveDBusClient(clientId);
		}
	}

	if(false == bReplySent)
	{
		/* Send reply message */
		pReplyMsg = dbus_message_new_method_return(pMsg);
		if (NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_new_method_return call failed."));
		}
		else
		{
			if (FALSE == dbus_message_append_args(pReplyMsg, DBUS_TYPE_INT32, &sRetVal, DBUS_TYPE_INVALID))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_append_args call failed."));
			}else
			{
				if (FALSE == dbus_connection_send(pConnection, pReplyMsg, 0))
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
				}
				else
				{
					dbus_connection_flush(pConnection);
				}
			}

			dbus_message_unref(pReplyMsg);
		}
	}

	return DBUS_HANDLER_RESULT_HANDLED;

}


static DBusHandlerResult persIpcHandleUnRegisterPersAdminNotification (	DBusConnection 	*pConnection,
																		DBusMessage 	*pMsg	)
{
	sint_t				sRetVal				= PERS_COM_SUCCESS;
	sint_t				tmpRetVal;
	uint32_t			clientId;

	DBusMessage 		*pReplyMsg;
	DBusError 			errDBus;
	pstr_t				pBusName 			= NIL;
	pstr_t				pObjName			= NIL;
	sint32_t			sNotificationFlag;
	uint32_t			uTimeoutMs;
	bool_t				bContinue			= true;
	bool_t				bReplySent			= false;


	dbus_error_init (&errDBus);

	/* Get arguments */
	if(FALSE == dbus_message_get_args(	pMsg, &errDBus, DBUS_TYPE_STRING, &pBusName,
														DBUS_TYPE_STRING, &pObjName,
														DBUS_TYPE_INT32,  &sNotificationFlag,
														DBUS_TYPE_UINT32, &uTimeoutMs,
														DBUS_TYPE_INVALID))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_args call failed with error:");
													DLT_STRING(errDBus.message));

		pReplyMsg = dbus_message_new_error(pMsg, errDBus.name, errDBus.message);
		if(NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_get_args call failed."));
		}
		else
		{
			if(FALSE == dbus_connection_send(pConnection, pReplyMsg, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
			}
			else
			{
				dbus_connection_flush(pConnection);
			}

			dbus_message_unref(pReplyMsg);
		}

		dbus_error_free(&errDBus);

		bContinue	= false;
		bReplySent	= true;
	}

	if(true == bContinue)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("UnregisterPersAdminNotification called for BusName :");
													DLT_STRING(pBusName);
													DLT_STRING("and ObjName :");
													DLT_STRING(pObjName);
													DLT_STRING("with params : NotificationFlag=");
													DLT_INT(sNotificationFlag);
													DLT_STRING("TimeoutMs=");
													DLT_UINT(uTimeoutMs));

		/* Check if client is registered */
		tmpRetVal = persIpcGetIdForDBusInfo((pstr_t)pBusName,
											(pstr_t)pObjName,
											&clientId);
		if(PERS_COM_SUCCESS != tmpRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN, 		DLT_STRING(LT_HDR);
															DLT_STRING("DBus client not registered. BusName :");
															DLT_STRING(pBusName);
															DLT_STRING("and ObjName :");
															DLT_STRING(pObjName));
			sRetVal 	= PERS_COM_ERR_NOT_FOUND;
			bContinue	= false;
		}
	}

	if(true == bContinue)
	{
		/* Forward the call to the PAS callback */
		sRetVal = g_pPersIpcPASInfo.pUnRegCB(	(sint_t)clientId,				/* clientId is the array index */
												(uint_t)sNotificationFlag);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING(LT_HDR);
														DLT_STRING("UnregisterPersAdminNotification client callback failed with error code :");
														DLT_INT(sRetVal));
		}
		else
		{
			/* remove the registered client if the PAS callback returned success */
			(void)persIpcRemoveDBusClient(clientId);
		}
	}

	/* Send reply message */
	if(false == bReplySent)
	{
		pReplyMsg = dbus_message_new_method_return(pMsg);
		if (NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_new_method_return call failed."));
		}
		else
		{
			if (FALSE == dbus_message_append_args(pReplyMsg, DBUS_TYPE_INT32, &sRetVal, DBUS_TYPE_INVALID))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_append_args call failed."));
			}
			else
			{
				if (FALSE == dbus_connection_send(pConnection, pReplyMsg, 0))
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
				}
				else
				{
					dbus_connection_flush(pConnection);
				}
			}

			dbus_message_unref(pReplyMsg);
		}
	}

	return DBUS_HANDLER_RESULT_HANDLED;
}


static DBusHandlerResult persIpcHandlePersAdminRequestCompleted (	DBusConnection 	*pConnection,
																	DBusMessage 	*pMsg	)
{
	sint_t					sRetVal				= PERS_COM_SUCCESS;
	sint_t					tmpRetVal;
	uint32_t				clientId;

	pstr_t					pSenderBusName		= NIL;
	DBusMessage 			*pReplyMsg			= NIL;
	DBusError 				errDBus;
	uint32_t				uRequestId;
	sint32_t				sStatusFlag;
	bool_t					bContinue			= true;
	bool_t					bReplySent			= false;

	dbus_error_init (&errDBus);

	/* Get arguments */
	if(FALSE == dbus_message_get_args(	pMsg, &errDBus, DBUS_TYPE_UINT32,&uRequestId,
														DBUS_TYPE_INT32, &sStatusFlag,
														DBUS_TYPE_INVALID))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_get_args call failed with error:");
													DLT_STRING(errDBus.message));

		pReplyMsg = dbus_message_new_error(pMsg, errDBus.name, errDBus.message);
		if(NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_get_args call failed."));
		}
		else
		{
			if(FALSE == dbus_connection_send(pConnection, pReplyMsg, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
			}
			else
			{
				dbus_connection_flush(pConnection);
			}

			dbus_message_unref(pReplyMsg);
		}

		dbus_error_free(&errDBus);

		bContinue	= false;
		bReplySent	= true;
	}

	if(true == bContinue)
	{
		/* Get the sender BusName */
		pSenderBusName = (pstr_t)dbus_message_get_sender(pMsg);
		if(NIL == pSenderBusName)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_get_sender call failed."));
			sRetVal 	= PERS_COM_FAILURE;
			bContinue 	= false;
		}
	}

	if(true == bContinue)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, 	DLT_STRING(LT_HDR);
													DLT_STRING("PersistenceAdminRequestCompleted called by ");
													DLT_STRING(pSenderBusName);
													DLT_STRING("with params : RequestId=");
													DLT_UINT32(uRequestId);
													DLT_STRING("and StatusFlag=");
													DLT_INT(sStatusFlag));

		tmpRetVal = persIpcGetIdForDBusInfo((pstr_t)pSenderBusName,
											NIL,
											&clientId);
		if(PERS_COM_SUCCESS != tmpRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("DBus client not registered. BusName :");
													DLT_STRING(pSenderBusName));
			sRetVal 	= PERS_COM_ERR_NOT_FOUND;
			bContinue 	= false;
		}
	}

	if(true == bContinue)
	{
		/* Forward the call to the PAS callback */
		sRetVal = g_pPersIpcPASInfo.pReqCompleteCB( (sint_t)clientId,
													(sint_t)uRequestId,
													(uint_t)sStatusFlag);
		if(PERS_COM_SUCCESS != sRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("PersistenceAdminRequestCompleted client callback failed with error code :");
													DLT_INT(sRetVal));
		}
	}

	/* Send reply message */
	if(false == bReplySent)
	{
		pReplyMsg = dbus_message_new_method_return(pMsg);
		if (NIL == pReplyMsg)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("dbus_message_new_method_return call failed."));
		}
		else
		{
			if (FALSE == dbus_message_append_args(pReplyMsg, DBUS_TYPE_INT32, &sRetVal, DBUS_TYPE_INVALID))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
														DLT_STRING("dbus_message_append_args call failed."));
			}else
			{
				if (FALSE == dbus_connection_send(pConnection, pReplyMsg, 0))
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
															DLT_STRING("dbus_connection_send call failed."));
				}
				else
				{
					dbus_connection_flush(pConnection);
				}
			}

			dbus_message_unref(pReplyMsg);
		}
	}

	return DBUS_HANDLER_RESULT_HANDLED;
}


static void*	persIpcPASLoopThread(void *lpParam)
{
	sint_t				sRetVal 			= PERS_COM_SUCCESS;
	bool_t				bCommInitialized	= false;			/* status of the DBus communication */

	/* Setup DBus connection */
	sRetVal = persIpcPASSetupDBusConnection();
	if(PERS_COM_SUCCESS != sRetVal)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to setup PAS DBus connection."));
	}
	else
	{
		bCommInitialized = true;
	}

	/* Notify about the status of the DBus connection */
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_DBusMainLoopThreadFlagMtx))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to lock PAS DBus loop mutex."));
		/* Ignore pthread_mutex_lock call failure */
	}

	if(true == bCommInitialized)
	{
		g_bDBusConnInit = true;
	}
	else
	{
		g_bDBusConnInit = false;
	}

	g_DBusMainLoopThreadFlag = DBUS_MAIN_LOOP_THREAD_FLAG_SET;
	(void)pthread_cond_signal (&g_DBusMainLoopThreadFlagCV);
	(void)pthread_mutex_unlock (&g_DBusMainLoopThreadFlagMtx);

	if(true == bCommInitialized)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,DLT_STRING(LT_HDR);
												DLT_STRING("PAS successfully connected to DBus."));

		/* Run DBus main loop */
		persIpcRunMainLoop();

		DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,DLT_STRING(LT_HDR);
												DLT_STRING("PAS DBus connection closed."));

		g_bDBusConnInit = false;

		(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH);
		(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH_ROOT);

		(void)close(g_efd);
		dbus_connection_close(g_pDBusConnection);
		dbus_connection_unref(g_pDBusConnection);

		/* Release DBus client info */
		persIpcReleaseDBusClientInfo();
	}

	return NIL;
}


static sint_t		persIpcPASSetupDBusConnection(void)
{
	sint_t				sRetVal 			= PERS_COM_SUCCESS;
	sint_t				sFctRetVal;
	DBusError 			errDBus;
	bool_t				bRegObjPath			= false;

	/* PERS_IPC_DBUS_PAS_OBJ_PATH handler  */
	static const struct DBusObjectPathVTable vtablePAS
	  = {&persIpcUnregisterMsgHandler, &persIpcPASMsgHandler, NULL, };

	/* fallback */
	static const struct DBusObjectPathVTable vtableFallback
	   = {&persIpcUnregisterObjectPathFallback, &persIpcObjPathMsgFallbackHandler, NULL, };

	g_efd = OS_INVALID_HANDLE;

	/* Initialize threads synchronization */
	(void)dbus_threads_init_default();

	/* Initialize the error structure */
	dbus_error_init(&errDBus);

	/* Connect to the D-Bus. */
	g_pDBusConnection = dbus_bus_get_private(PERS_IPC_DBUS_LOW_BUS_TYPE, &errDBus);
	if (dbus_error_is_set(&errDBus))
	{
		/* Error: the connection could not be established. */
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to establish PAS D-Bus connection. Error : ");
													DLT_STRING(errDBus.message));
		dbus_error_free(&errDBus);
		sRetVal = PERS_COM_FAILURE;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(NIL == g_pDBusConnection)
		{
			/* Error: the DBus connection could not be established. */
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to establish PAS D-Bus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Obtain the bus name, to offer PAS objects */
		sFctRetVal = dbus_bus_request_name(	g_pDBusConnection,
											PERS_IPC_DBUS_PAS_BUS_NAME,
											DBUS_NAME_FLAG_REPLACE_EXISTING | DBUS_NAME_FLAG_DO_NOT_QUEUE ,
											&errDBus);
		if (dbus_error_is_set(&errDBus))
		{
			/* Error: connection established, but name not obtained. This might be a second instance of the application */
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to obtain PAS D-Bus name :");
														DLT_STRING(PERS_IPC_DBUS_PAS_BUS_NAME);
														DLT_STRING("Error :");
														DLT_STRING(errDBus.message));
			dbus_error_free(&errDBus);
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if (DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER != sFctRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to obtain PAS D-Bus name :");
														DLT_STRING(PERS_IPC_DBUS_PAS_BUS_NAME);
														DLT_STRING("Returned :");
														DLT_INT(sFctRetVal));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Setup communication with handlers */
		g_efd = eventfd(0, 0);
		if (OS_INVALID_HANDLE == g_efd)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create event. Error :");
														DLT_STRING(strerror(errno)));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		memset(&g_fdPoll, 0, sizeof(g_fdPoll));
		g_snoFds			= 1;
		g_fdPoll[0].fd 		= g_efd;
		g_fdPoll[0].events 	= POLLIN;


		/* Register for messages */
		if(FALSE == dbus_connection_register_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH, &vtablePAS, NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to register PAS handler for obj. path :");
														DLT_STRING(PERS_IPC_DBUS_PAS_OBJ_PATH));

			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			if(FALSE == dbus_connection_register_fallback(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH_ROOT, &vtableFallback, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("Failed to register PAS handler for obj. path :");
															DLT_STRING(PERS_IPC_DBUS_PAS_OBJ_PATH_ROOT));
				(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH);

				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
				bRegObjPath = true;
			}
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Set watch functions */
		if(FALSE == dbus_connection_set_watch_functions(	g_pDBusConnection,
															&persIpcAddWatch,
															&persIpcRemoveWatch,
															NIL,
															NIL,
															NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to set watch functions for PAS DBus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Set timeout functions */
		if(FALSE == dbus_connection_set_timeout_functions(	g_pDBusConnection,
															&persIpcAddTimeout,
															&persIpcRemoveTimeout,
															&persIpcTimeoutToggled,
															NIL,
															NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to set timeout functions for DBus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		if(true == bRegObjPath)
		{
			(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH_ROOT);
			(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_PAS_OBJ_PATH);
		}

		if(OS_INVALID_HANDLE == g_efd)
		{
			(void)close(g_efd);
		}

		if(NIL != g_pDBusConnection)
		{
			dbus_connection_close(g_pDBusConnection);
			dbus_connection_unref(g_pDBusConnection);
			g_pDBusConnection = NIL;
		}
	}

	return sRetVal;
}


static void persIpcProcessDBusMsgQueue(void)
{
	DBusDispatchStatus	dbusDispStatus;

	do
	{
		dbusDispStatus = dbus_connection_dispatch(g_pDBusConnection);

		if(DBUS_DISPATCH_NEED_MEMORY == dbusDispStatus)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Not enough memory to process DBus messages."));
		}
	}
	while(DBUS_DISPATCH_DATA_REMAINS == dbusDispStatus);
}


static sint_t persIpcWaitForMainLoopEvent(void)
{
	sint_t				sRetVal;
	sint_t				errnoVal;

	do
	{
		sRetVal = poll(g_fdPoll, (nfds_t)g_snoFds, PERS_IPC_POLL_TIMEOUT);
		if(OS_ERROR_CODE == sRetVal)
		{
			errnoVal = errno;
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("poll failed with error :");
														DLT_STRING(strerror(errnoVal)));

			if(EINTR != errnoVal)
			{
				break;
			}
		}
	}while(OS_ERROR_CODE == sRetVal);

	return sRetVal;
}


static void		persIpcHandleTimeoutEvent(sint_t	eventIdx)
{
	uint64_t	u64ExpCount = 0;

	if((ssize_t)sizeof(u64ExpCount) != read(g_fdPoll[eventIdx].fd, &u64ExpCount, sizeof(u64ExpCount)))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Read from eventfd failed."));
	}

	DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,		DLT_STRING(LT_HDR);
												DLT_STRING("Timeout in DBus main loop."));

	if (FALSE == dbus_timeout_handle(g_pTimeout[eventIdx]))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("dbus_timeout_handle call failed."));
	}
}


static bool_t	persIpcHandleCustomRequest(sint_t eventIdx)
{
	bool_t				bRetVal	= true;
	sint_t				sFctRetVal;
	sint_t				errnoVal;


	/* request */
	if(POLLIN == (POLLIN & g_fdPoll[eventIdx].revents))
	{
		uint8_t 	u8MsgBuffer[PERS_IPC_EFD_BUFF_SIZE];
		do
		{
			sFctRetVal = read(g_fdPoll[eventIdx].fd, u8MsgBuffer, PERS_IPC_EFD_BUFF_SIZE);
			if(OS_ERROR_CODE == sFctRetVal)
			{
				errnoVal = errno;
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("read failed with error :");
															DLT_STRING(strerror(errnoVal)));

				if(EINTR != errnoVal)
				{
					break;
				}
			}
		}while(OS_ERROR_CODE == sFctRetVal);

		if(OS_ERROR_CODE != sFctRetVal)
		{
			switch(u8MsgBuffer[0])
			{
				case PAS_REQUEST_QUIT:
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,		DLT_STRING(LT_HDR);
																DLT_STRING("QUIT request received."));
					bRetVal = false;
				}
				break;

				default:
				{
					DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,		DLT_STRING(LT_HDR);
																DLT_STRING("Invalid request received :");
																DLT_UINT8(u8MsgBuffer[0]));
					/* ignore invalid requests */
				}
				break;
			}
		}
	}

	return bRetVal;
}


static bool_t 	persIpcProcessMainLoopEvent(sint_t	eventIdx)
{
	bool_t		bRetVal	= true;

	if(DBusObjType_Timeout == g_DBusObjType[eventIdx])
	{
		/* time-out occurred */
		persIpcHandleTimeoutEvent(eventIdx);
	}
	else if(g_fdPoll[eventIdx].fd == g_efd)
	{
		/* request */
		bRetVal = persIpcHandleCustomRequest(eventIdx);
	}
	else
	{
		uint_t flags = 0;
		if (POLLIN == (g_fdPoll[eventIdx].revents & POLLIN))
		{
			flags |= DBUS_WATCH_READABLE;
		}
		if (POLLOUT == (g_fdPoll[eventIdx].revents & POLLOUT))
		{
			flags |= DBUS_WATCH_WRITABLE;
		}
		if (POLLERR == (g_fdPoll[eventIdx].revents & POLLERR))
		{
			flags |= DBUS_WATCH_ERROR;
		}
		if (POLLHUP == (g_fdPoll[eventIdx].revents & POLLHUP))
		{
			flags |= DBUS_WATCH_HANGUP;
		}

		bRetVal = dbus_watch_handle(g_pWatch[eventIdx], flags);
	}

	return bRetVal;
}


static bool_t persIpcCheckMainLoopEvents(void)
{
	sint_t				idx;
	bool_t				bRetVal = true;


	for (idx=0; idx < g_snoFds; ++idx)
	{
		if(0 != g_fdPoll[idx].revents)
		{
			bRetVal = persIpcProcessMainLoopEvent(idx);
			if(false == bRetVal)
			{
				break;
			}
		}
	}

	return bRetVal;
}


static void	persIpcRunMainLoop(void)
{
	sint_t				sFctRetVal;
	bool_t				bRunMainLoop		= true;

	/* Main loop */
	do
	{
		/* Clear the entire message queue */
		persIpcProcessDBusMsgQueue();

		/* Wait for an event*/
		sFctRetVal = persIpcWaitForMainLoopEvent();

		/* exit loop */
		if(OS_ERROR_CODE == sFctRetVal)
		{
			break;
		}

		/*  timeout */
		if(PERS_IPC_POLL_TIMEOUT_RET_VAL == sFctRetVal)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
														DLT_STRING("poll timeout"));
		}

		/* Check events */
		bRunMainLoop = persIpcCheckMainLoopEvents();

	}while(true == bRunMainLoop);

}


static void* 	persIpcPCLLoopThread(void *lpParam)
{
	sint_t				retVal;

	/* Setup DBus connection */
	retVal = persIpcPCLSetupDBusConnection();
	if(PERS_COM_SUCCESS != retVal)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to setup PCL DBus connection."));
	}
	else
	{
		g_bDBusConnInit = true;
	}

	/* Notify about the status of the DBus connection */
	if(0 != pthread_mutex_lock (&g_DBusMainLoopThreadFlagMtx))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to lock PCL DBus loop mutex."));
		/* Ignore pthread_mutex_lock call failure */
	}

	g_DBusMainLoopThreadFlag = DBUS_MAIN_LOOP_THREAD_FLAG_SET;
	(void)pthread_cond_signal (&g_DBusMainLoopThreadFlagCV);
	(void)pthread_mutex_unlock (&g_DBusMainLoopThreadFlagMtx);

	if(true == g_bDBusConnInit)
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
													DLT_STRING("PCL connected successfully to DBus."));

		/* Run DBus main loop */
		persIpcRunMainLoop();

		g_bDBusConnInit = false;

		DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,	DLT_STRING(LT_HDR);
													DLT_STRING("PCL DBus connection closed."));

		/* Fallback handled in the context of PCL */
		/*
		(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH_ROOT);
		*/
		(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH);

		(void)close(g_efd);

		dbus_connection_close(g_pDBusConnection);
		dbus_connection_unref(g_pDBusConnection);
	}

	return NIL;
}


static sint_t	persIpcPCLSetupDBusConnection(void)
{
	sint_t				sRetVal				= PERS_COM_SUCCESS;
	DBusError 			errDBus;
	bool_t				bEventFdInit		= false;
	bool_t				bRegObjPath			= false;

	/* PERS_IPC_DBUS_CONSUMER_OBJ_PATH handler  */
	static const struct DBusObjectPathVTable vtablePCL
	  = {&persIpcUnregisterMsgHandler, &persIpcPCLMsgHandler, NULL, };

	/* Fallback handled in the context of PCL */
	/* fallback */
	/*
	static const struct DBusObjectPathVTable vtableFallback
	   = {&persIpcUnregisterObjectPathFallback, &persIpcObjPathMsgFallbackHandler, NULL, };
	*/

	/* Initialize threads synchronization */
	(void)dbus_threads_init_default();

	/* Initialize the error structure */
	dbus_error_init(&errDBus);

	/* Connect to the D-Bus. */
	g_pDBusConnection = dbus_bus_get_private(PERS_IPC_DBUS_LOW_BUS_TYPE, &errDBus);
	if (dbus_error_is_set(&errDBus))
	{
		/* Error: the connection could not be established. */
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to establish PCL D-Bus connection. Error : ");
													DLT_STRING(errDBus.message));
		dbus_error_free(&errDBus);
		sRetVal = PERS_COM_FAILURE;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		if(NIL == g_pDBusConnection)
		{
			/* Error: the DBus connection could not be established. */
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to establish PCL D-Bus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Setup communication with handlers */
		g_efd = eventfd(0, 0);
		if (OS_ERROR_CODE == g_efd)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create event. Error :");
														DLT_STRING(strerror(errno)));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bEventFdInit = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* disable exit on disconnect */
		dbus_connection_set_exit_on_disconnect(g_pDBusConnection, FALSE);

		memset(&g_fdPoll, 0, sizeof(g_fdPoll));
		g_snoFds			= 1;
		g_fdPoll[0].fd 		= g_efd;
		g_fdPoll[0].events 	= POLLIN;

		/* Register for messages */
		if(FALSE == dbus_connection_register_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH, &vtablePCL, NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to register handler for obj. path :");
														DLT_STRING(PERS_IPC_DBUS_CONSUMER_OBJ_PATH));

			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			/* Fallback handled in the context of PCL */
			/*
			if(FALSE == dbus_connection_register_fallback(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH_ROOT, &vtableFallback, NIL))
			{
				DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
															DLT_STRING("Failed to register handler for obj. path :");
															DLT_STRING(PERS_IPC_DBUS_CONSUMER_OBJ_PATH_ROOT));
				(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH);
				sRetVal = PERS_COM_FAILURE;
			}
			else
			{
			*/
				bRegObjPath = true;
			/*
			}
			*/
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Set watch functions */
		if(FALSE == dbus_connection_set_watch_functions(	g_pDBusConnection,
															&persIpcAddWatch,
															&persIpcRemoveWatch,
															NIL,
															NIL,
															NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to set watch functions for PCL DBus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Set timeout functions */
		if(FALSE == dbus_connection_set_timeout_functions(	g_pDBusConnection,
															&persIpcAddTimeout,
															&persIpcRemoveTimeout,
															&persIpcTimeoutToggled,
															NIL,
															NIL))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to set timeout functions for DBus connection."));
			sRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS != sRetVal)
	{
		if(true == bRegObjPath)
		{
			/* Fallback handled in the context of PCL */
			/*
			(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH_ROOT);
			*/
			(void)dbus_connection_unregister_object_path(g_pDBusConnection, PERS_IPC_DBUS_CONSUMER_OBJ_PATH);
		}

		if(true == bEventFdInit)
		{
			(void)close(g_efd);
		}

		if(NIL != g_pDBusConnection)
		{
			dbus_connection_close(g_pDBusConnection);
			dbus_connection_unref(g_pDBusConnection);
			g_pDBusConnection = NIL;
		}
	}

	return sRetVal;

}


static sint_t		persIpcGetIdForDBusInfo(const 		pstr_t	busName,
											const 		pstr_t	objName,
											uint32_t			*clientID)
{
	sint_t				sRetVal					= PERS_COM_SUCCESS;
	uint32_t			clientIdx;
	bool_t				bClientListMtxLocked 	= false;
	bool_t				bClientFound			= false;

	if((NIL == busName) || (NIL == clientID))
	{
		sRetVal = PERS_COM_ERR_INVALID_PARAM;
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Acquire mutex on array of DBus client info */
		if(0 != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
													DLT_STRING("Failed to lock mutex."));
			sRetVal = PERS_COM_FAILURE;
		}
		else
		{
			bClientListMtxLocked = true;
		}
	}

	if(PERS_COM_SUCCESS == sRetVal)
	{
		/* Check if client already registered */
		for(clientIdx = 0; clientIdx < g_persIpcDBusClientInfoArraySize; ++clientIdx)
		{
			bClientFound = false;

			if(NIL != g_persIpcDBusClientInfoArray[clientIdx])
			{
				if(0 == strcmp(busName, g_persIpcDBusClientInfoArray[clientIdx]->busName))
				{
					bClientFound = true;
				}
			}

			if(true == bClientFound)
			{
				if(NIL != objName)
				{
					if(0 != strcmp(objName, g_persIpcDBusClientInfoArray[clientIdx]->objName))
					{
						bClientFound = false;
					}
				}
			}

			if(true == bClientFound)
			{
				(*clientID) = clientIdx;
				break;
			}
		}

		if(false == bClientFound)
		{
			sRetVal = PERS_COM_ERR_NOT_FOUND;
		}
	}

	if(true == bClientListMtxLocked)
	{
		/* Release array mutex */
		(void)pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
	}

	return sRetVal;
}


static void	persIpcReleaseDBusClientInfo(void)
{
	uint32_t			clientIdx;

	if(0 != pthread_mutex_lock(&g_persIpcDBusClientInfoArrayMtx))
	{
		DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
												DLT_STRING("Failed to lock mutex."));
	}
	else
	{
		for(clientIdx = 0; clientIdx < g_persIpcDBusClientInfoArraySize; clientIdx++)
		{
			if((NIL != g_persIpcDBusClientInfoArray[clientIdx]) && (NIL != g_persIpcDBusClientInfoArray[clientIdx]->busName))
			{
				(void)free(g_persIpcDBusClientInfoArray[clientIdx]->busName);
			}

			if((NIL != g_persIpcDBusClientInfoArray[clientIdx]) && (NIL != g_persIpcDBusClientInfoArray[clientIdx]->objName))
			{
				(void)free(g_persIpcDBusClientInfoArray[clientIdx]->objName);
			}
		}

		(void)pthread_mutex_unlock(&g_persIpcDBusClientInfoArrayMtx);
	}
}
