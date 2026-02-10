/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Implementation of persComIpc.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date             Author              Reason
* 2016.02.03       Cosmin Cernat       Add possibilty for clients to register for change notification for specific resources.
* 2015.04.23       Cosmin Cernat       Fixed compiler warning in function 'persIpcRegisterToPAS'.
* 2015.01.21       Petrica Manoila     CSP_WZ#9783 :  Added application name parameter for PCL registration to PAS
* 2014.08.12       Petrica Manoila     CSP_WZ#10775 : Add registration to NSM. Add PCL change notifications.
* 2014.03.07       Petrica Manoila     CSP_WZ#6010 :  Switch to glib due to libdbus thread safety issues.
* 2013.04.03       Petrica Manoila     CSP_WZ#2739 :  Initial creation
*
**********************************************************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <dlt.h>
#include <pthread.h>
#include "persComErrors.h"
#include "persComTypes.h"
#include "persComIpc.h"
#include "pers_ipc_dbus_if.h"
#include "pers_ipc_dbus_high_if.h"
/* #include "pers_ipc_dbus_low_if.h" */
#include "NodeStateTypes.h"

/* ---------- local defines, macros, constants and type definitions ------------ */

#define	 	OS_SUCCESS_CODE								0

typedef enum persIpcChannel_e_
{
	persIpcChannelDBus_high = 0,
	persIpcChannelDBus_low,
	persIpcChannelSysSyncObj,
	persIpcChannelLastEntry
}persIpcChannel_e;

typedef enum persIpcUser_e_
{
	persIpcUserNone	= 0,
	persIpcUserPAS,
	persIpcUserPCL,
	persIpcUserLastEntry
}persIpcUser_e;

#ifndef	PERS_COM_IPC_PROTOCOL
#define	PERS_COM_IPC_PROTOCOL 	persIpcChannelDBus_high
#endif	/* PERS_COM_IPC_PROTOCOL */

/* PAS - PCL communication */
typedef sint_t 	(*persIpcInitPAS_handler_f)(PersAdminPASInitInfo_s *);
typedef sint_t	(*persIpcSendRequestToPCL_handler_f)(sint_t, sint_t, uint_t);
typedef sint_t 	(*persIpcRegisterToPAS_handler_f)(PersAdminPCLInitInfo_s *, pstr_t, uint_t, uint_t);
typedef	sint_t 	(*persIpcUnRegisterFromPAS_handler_f)(uint_t);
typedef	sint_t 	(*persIpcSendConfirmationToPAS_handler_f)(sint_t, uint_t);

/* Registration to NSM as shutdown client */
typedef sint_t	(*persIpcRegisterShutdownClient_handler_f)(uint_t, uint_t, persIpcLifecycleRequest_f);
typedef sint_t	(*persIpcUnRegisterShutdownClient_handler_f)(uint_t);
typedef sint_t	(*persIpcLifecycleRequestComplete_handler_f)(uint_t, sint_t);

/* Registration for PCL change notifications */
typedef sint_t 	(*persIpcRegisterSpecificNotifyOnChange_handler_f)(persIpcChangeNotif_f, const pstr_t);
typedef sint_t	(*persIpcUnRegisterSpecificNotifyOnChange_handler_f)(const pstr_t);
typedef sint_t	(*persIpcSendChangeNotification_handler_f)(	PersIpcPCLChangeNotif_e, pstr_t, uint_t, uint_t	, uint_t);

/* ----------global variables. initialization of global contexts ------------ */

DLT_DECLARE_CONTEXT(persComIpcDLTCtx);

#define LT_HDR                          					"COMMON_IPC >>"

static persIpcUser_e	g_ePersCommonIpcInitStatus	= persIpcUserNone;				/* PersCommonIPC module initialization status */
static pthread_mutex_t	g_PersCommonIpcInitMtx		= PTHREAD_MUTEX_INITIALIZER;	/* PersCommonIPC module initialization mutex */


/* PAS - PCL communication */

static persIpcInitPAS_handler_f 	persIpcInitPAS_handler[persIpcChannelLastEntry] =
{
	&persIpcInitPAS_DBus_high,
	NIL, /* &persIpcInitPAS_DBus_low, */
	NIL
};

static persIpcSendRequestToPCL_handler_f persIpcSendRequestToPCL_handler[persIpcChannelLastEntry] =
{
	&persIpcSendRequestToPCL_DBus_high,
	NIL, /* &persIpcSendRequestToPCL_DBus_low, */
	NIL
};

static persIpcRegisterToPAS_handler_f persIpcRegisterToPAS_handler[persIpcChannelLastEntry] =
{
	&persIpcRegisterToPAS_DBus_high,
	NIL, /* &persIpcRegisterToPAS_DBus_low, */
	NIL
};

static persIpcUnRegisterFromPAS_handler_f persIpcUnRegisterFromPAS_handler[persIpcChannelLastEntry] =
{
	&persIpcUnRegisterFromPAS_DBus_high,
	NIL, /* &persIpcUnRegisterFromPAS_DBus_low, */
	NIL
};

static persIpcSendConfirmationToPAS_handler_f persIpcSendConfirmationToPAS_handler[persIpcChannelLastEntry] =
{
	&persIpcSendConfirmationToPAS_DBus_high,
	NIL, /* &persIpcSendConfirmationToPAS_DBus_low, */
	NIL
};


/* Registration to NSM as shutdown client */

static persIpcRegisterShutdownClient_handler_f 		persIpcRegisterShutdownClient_handler[persIpcChannelLastEntry] =
{
	&persIpcRegisterShutdownClient_DBus_high,
	NIL,
	NIL
};

static persIpcUnRegisterShutdownClient_handler_f 	persIpcUnRegisterShutdownClient_handler[persIpcChannelLastEntry] =
{
	&persIpcUnRegisterShutdownClient_DBus_high,
	NIL,
	NIL
};

static persIpcLifecycleRequestComplete_handler_f 	persIpcLifecycleRequestComplete_handler[persIpcChannelLastEntry] =
{
	&persIpcLifecycleRequestComplete_DBus_high,
	NIL,
	NIL
};


/* Registration for PCL change notifications */

static persIpcRegisterSpecificNotifyOnChange_handler_f         persIpcRegisterSpecificNotifyOnChange_handler[persIpcChannelLastEntry] =
{
	&persIpcRegisterSpecificNotifyOnChange_DBus_high,
	NIL,
	NIL
};

static persIpcUnRegisterSpecificNotifyOnChange_handler_f       persIpcUnRegisterSpecificNotifyOnChange_handler[persIpcChannelLastEntry] =
{
	&persIpcUnRegisterSpecificNotifyOnChange_DBus_high,
	NIL,
	NIL
};

static persIpcSendChangeNotification_handler_f                 persIpcSendChangeNotification_handler[persIpcChannelLastEntry] =
{
	&persIpcSendChangeNotification_DBus_high,
	NIL,
	NIL
};


/**
 * \brief Translate persComErrors to NSM NsmErrorStatus_e
 *
 * \param iErrorCode error code from persComErrors.h
 * 
 * \return value from NsmErrorStatus_e associated to the error specified as parameter
 */
static NsmErrorStatus_e persIpcGetNSMErrorForPersCommonError(sint_t	iErrorCode);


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
int persIpcInitPAS(	PersAdminPASInitInfo_s 		*pInitInfo)
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;
	bool_t	bInitDltCtx			= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if(persIpcUserNone != g_ePersCommonIpcInitStatus)
		{
			/* IPC module already initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		/* Initialize the logging interface for PAS */
		DLT_REGISTER_CONTEXT(persComIpcDLTCtx, "PCOM", "PersistenceCommonIPC Context");

		bInitDltCtx = true;

		if(NIL == pInitInfo)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Invalid parameter in persIpcInitPAS call."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcInitPAS_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcInitPAS."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcInitPAS_handler[PERS_COM_IPC_PROTOCOL](pInitInfo);
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		g_ePersCommonIpcInitStatus = persIpcUserPAS;
	}
	else
	{
		if(true == bInitDltCtx)
		{
			DLT_UNREGISTER_CONTEXT(persComIpcDLTCtx);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}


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
                                unsigned int    request)
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if(persIpcUserPAS != g_ePersCommonIpcInitStatus)
		{
			/* IPC module not initialized for PAS */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcSendRequestToPCL_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcSendRequestToPCL."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcSendRequestToPCL_handler[PERS_COM_IPC_PROTOCOL](	clientID,
																				requestID,
																				request);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}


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
                          unsigned    int                 timeout)
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;
	bool_t	bInitDltCtx			= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if(persIpcUserNone != g_ePersCommonIpcInitStatus)
		{
			/* IPC module already initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		/* Initialize the logging interface for PCL */
		DLT_REGISTER_CONTEXT(persComIpcDLTCtx, "PCOM", "PersistenceCommonIPC Context");

		bInitDltCtx = true;

		if((NIL == pInitInfo) || (NIL == appName))
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Invalid parameter in persIpcRegisterToPAS call."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcRegisterToPAS_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcRegisterToPAS."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal =  persIpcRegisterToPAS_handler[PERS_COM_IPC_PROTOCOL](   pInitInfo,
			                                                                  (pstr_t)appName,
			                                                                  flags,
			                                                                  timeout);
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		g_ePersCommonIpcInitStatus = persIpcUserPCL;
	}
	else
	{
		if(true == bInitDltCtx)
		{
			DLT_UNREGISTER_CONTEXT(persComIpcDLTCtx);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}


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
int persIpcUnRegisterFromPAS(   unsigned    int     flags )
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if(persIpcUserPCL != g_ePersCommonIpcInitStatus)
		{
			/* IPC module not initialized for PCL */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcUnRegisterFromPAS_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcUnRegisterFromPAS."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcUnRegisterFromPAS_handler[PERS_COM_IPC_PROTOCOL](flags);
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		g_ePersCommonIpcInitStatus = persIpcUserNone;

		/* De-init the logging interface */
		DLT_UNREGISTER_CONTEXT(persComIpcDLTCtx);
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}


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
                                    unsigned    int     status)
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if(persIpcUserPCL != g_ePersCommonIpcInitStatus)
		{
			/* IPC module not initialized for PCL */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcSendConfirmationToPAS_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcSendConfirmationToPAS."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcSendConfirmationToPAS_handler[PERS_COM_IPC_PROTOCOL](requestID, status);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}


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
									persIpcLifecycleRequest_f	pLifecycleRequestCB)
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if((g_ePersCommonIpcInitStatus <= persIpcUserNone) || (g_ePersCommonIpcInitStatus >= persIpcUserLastEntry))
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == pLifecycleRequestCB)
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Invalid parameter in persIpcRegisterShutdownClient call."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcRegisterShutdownClient_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcRegisterShutdownClient."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcRegisterShutdownClient_handler[PERS_COM_IPC_PROTOCOL](shutdownMode, timeoutMs, pLifecycleRequestCB);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return persIpcGetNSMErrorForPersCommonError(iRetVal);
}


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
int persIpcUnRegisterShutdownClient( unsigned int 				shutdownMode )
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if((g_ePersCommonIpcInitStatus <= persIpcUserNone) || (g_ePersCommonIpcInitStatus >= persIpcUserLastEntry))
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcUnRegisterShutdownClient_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcRegisterShutdownClient."));
			iRetVal = PERS_COM_FAILURE;
		}
		else
		{
			iRetVal = persIpcUnRegisterShutdownClient_handler[PERS_COM_IPC_PROTOCOL](shutdownMode);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return persIpcGetNSMErrorForPersCommonError(iRetVal);
}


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
									  int						status )
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if((g_ePersCommonIpcInitStatus <= persIpcUserNone) || (g_ePersCommonIpcInitStatus >= persIpcUserLastEntry))
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcLifecycleRequestComplete_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcLifecycleRequestComplete."));
			iRetVal = PERS_COM_FAILURE;
		}
		else
		{
			iRetVal = persIpcLifecycleRequestComplete_handler[PERS_COM_IPC_PROTOCOL](requestID, status);
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return persIpcGetNSMErrorForPersCommonError(iRetVal);
}


static NsmErrorStatus_e persIpcGetNSMErrorForPersCommonError(sint_t	iErrorCode)
{
	NsmErrorStatus_e eNSMErrorCode = NsmErrorStatus_NotSet;

	switch(iErrorCode)
	{
		case PERS_COM_SUCCESS:
		{
			eNSMErrorCode = NsmErrorStatus_Ok;
		}
		break;

		case PERS_COM_ERR_INVALID_PARAM:
		{
			eNSMErrorCode = NsmErrorStatus_Parameter;
		}
		break;

		default :
		{
			eNSMErrorCode = NsmErrorStatus_Error;
		}
		break;
	}

	return eNSMErrorCode;
}


/**
 * \brief Register for change notifications
 * \note  Registers the PCL (Persistence Client Library) client application to notifications for change of persistent data.
 * \since version 1.1.0.0
 * \deprecated since 2.1.0.0
 * \param pNotifyCallback               [in] notification callback. Will be called when a shared resource is modified.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcRegisterNotifyOnChange(	persIpcChangeNotif_f		pNotifyCallback )
{
	return persIpcRegisterSpecificNotifyOnChange ( pNotifyCallback, NIL );
}

/**
 * \brief Register for change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load
 *        Only one callback function supported in one context. If a new callback has to be used an unregister action has to be executed in front of the new registration
 * \since version 2.1.0.0
 *
 * \param pNotifyCallback               [in] notification callback. Will be called when a shared resource is modified.
 * \param resourceId                    [in] resource ID, if NULL all resource change are notified
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcRegisterSpecificNotifyOnChange( 	persIpcChangeNotif_f		pNotifyCallback , const char *resourceId )
{
	sint_t iRetVal = PERS_COM_SUCCESS;
	bool_t bLockedIPCInitMtx = false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if( persIpcUserPCL != g_ePersCommonIpcInitStatus )
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcRegisterSpecificNotifyOnChange_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcRegisterSpecificNotifyOnChange."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcRegisterSpecificNotifyOnChange_handler[PERS_COM_IPC_PROTOCOL](	pNotifyCallback, (const pstr_t)resourceId );
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}

/**
 * \brief Un-Register for change notifications
 * \note  Un-Registers the PCL (Persistence Client Library) client application from notifications for change of persistent data.
 * \since version 1.1.0.0
 * \deprecated since 2.1.0.0
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcUnRegisterNotifyOnChange( void )
{
	return persIpcUnRegisterSpecificNotifyOnChange ( NIL );
}

/**
 * \brief Un-Register from change notifications for a particular resourceId
 * \note  This interface function allows dedicated notification for specific resource and avoid system load
 * \since version 2.1.0.0
 *
 * \param resourceId                    [in] resource ID, if NULL unregister from all resource change
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
int persIpcUnRegisterSpecificNotifyOnChange( const char *resourceId )
{
	sint_t iRetVal = PERS_COM_SUCCESS;
	bool_t bLockedIPCInitMtx = false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if( persIpcUserPCL != g_ePersCommonIpcInitStatus )
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcUnRegisterSpecificNotifyOnChange_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcUnRegisterSpecificNotifyOnChange."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcUnRegisterSpecificNotifyOnChange_handler[PERS_COM_IPC_PROTOCOL]( (const pstr_t)resourceId );
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}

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
									unsigned int				seatNo )
{
	sint_t 	iRetVal 			= PERS_COM_SUCCESS;
	bool_t	bLockedIPCInitMtx	= false;

	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_PersCommonIpcInitMtx))
	{
		iRetVal = PERS_COM_FAILURE;
	}
	else
	{
		bLockedIPCInitMtx = true;

		if( persIpcUserPCL != g_ePersCommonIpcInitStatus )
		{
			/* IPC module not initialized */
			iRetVal = PERS_COM_FAILURE;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		if(NIL == persIpcSendChangeNotification_handler[PERS_COM_IPC_PROTOCOL])
		{
			DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR),
													DLT_STRING("Internal configuration error. No handler for persIpcSendChangeNotification."));
			iRetVal = PERS_COM_ERR_INVALID_PARAM;
		}
		else
		{
			iRetVal = persIpcSendChangeNotification_handler[PERS_COM_IPC_PROTOCOL](	notifyReason,
																					(const pstr_t)resourceId,
																					ldbid,
																					userNo,
																					seatNo );
		}
	}

	if(true == bLockedIPCInitMtx)
	{
		pthread_mutex_unlock (&g_PersCommonIpcInitMtx);
	}

	return iRetVal;
}
