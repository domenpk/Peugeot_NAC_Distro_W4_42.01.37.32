/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Test application for the low level DBus API implementation of pers_common_ipc
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date             Author              Reason
* 2015.01.21 		uidu0250  			CSP_WZ#9783:   Added application name parameter for PCL registration to PAS
* 2014.08.20	   uidu0250			   CSP_WZ#10775 : OIP CoC_SSW:Persistence:PCL uses both libdbus and GLib 
* 2014.03.08	   uidu0250			   CSP_WZ#6010 :  Use pers_common flags for communication with PCL
* 2013.07.30      uidu0250          CSP_WZ#4689 :  Initial creation
*
**********************************************************************************************************************/

#include <pthread.h>
#include <dlt.h>
#include <stdlib.h>

#include "NodeStateTypes.h"

#include "persComTypes.h"
#include "persComErrors.h"
#include "persComIpc.h"



/* ---------- local defines, macros, constants and type definitions ------------ */

#define 	LT_HDR                          			"IPC_TEST >>"

#define		OS_SUCCESS_CODE								0


/* ----------global variables. initialization of global contexts ------------ */

DLT_DECLARE_CONTEXT(persIPCTestDLTCtx);

static int             						g_iPASRequestID;
static unsigned int							g_iNSMRequestID;
static pthread_t							g_hNSMConfThread;

/* ---------------------- local functions declarations ---------------------------------- */

/**
 * \brief PAS notification callback
 *
 * \param requestID                     [in] a unique identifier generated for every request
 * \param request                       [in] the request received (bitfield using a valid combination of any of the following flags :
 *                                           ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
static int    	persIpcTest_SendRequestCB(	int             requestID,
                                    		unsigned int    request);

/**
 * \brief Init the PCL IPC module
 *
 * \return 0 for success, negative value for error (see persComErrors.h)
 */
static sint_t	persIpcTest_InitIpc(void);

/**
 * \brief Deinit the PCL IPC module
 *
 * \return 0 for success, negative value for error (see persComErrors.h)
 */
static sint_t	persIpcTest_DeinitIpc(void);

/* Processing thread */
static void*	persIpcTest_ProcThread(void *lpParam);


/* ---------------------- local functions definition ---------------------- */

static int    	persIpcTest_SendRequestCB(	int             requestID,
                                    		unsigned int    request)
{
	sint_t 		iRetVal 						= PERS_COM_SUCCESS;
	pthread_t  	hProcThread            			= 0;

	DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Received PAS request : requestID =");
												DLT_INT(requestID);
												DLT_STRING("request = ");
												DLT_UINT(request));

	g_iPASRequestID 	= requestID;

	if(PERSISTENCE_MODE_LOCK == (PERSISTENCE_MODE_LOCK & request))
	{
		/* Process the request and confirm on a different thread */
		if(OS_SUCCESS_CODE != pthread_create(&hProcThread, NIL, persIpcTest_ProcThread, NIL))
		{

			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
														DLT_STRING("Failed to create processing thread."));

			iRetVal = PERS_COM_FAILURE;
		}
	}

	return iRetVal;
}


static sint_t	persIpcTest_InitIpc(void)
{
	sint_t 					iRetVal 				= PERS_COM_SUCCESS;
	PersAdminPCLInitInfo_s 	persInitInfo;
	uint32_t				u32Flags	= (PERSISTENCE_MODE_LOCK | PERSISTENCE_MODE_SYNC | PERSISTENCE_MODE_UNLOCK);

	persInitInfo.pReqCB			= persIpcTest_SendRequestCB;

	/* Register as a PCL client */
	iRetVal = persIpcRegisterToPAS(	&persInitInfo,
												"pers_svc_ipc_test",
												u32Flags,
												500);		/* ms */
	if(PERS_COM_SUCCESS != iRetVal)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to register to PAS with error code"),
													DLT_INT(iRetVal));
	}

	return iRetVal;
}


static sint_t	persIpcTest_DeinitIpc(void)
{
	sint_t 					iRetVal 				= PERS_COM_SUCCESS;

	/* Un-register from PAS */
	iRetVal = persIpcUnRegisterFromPAS(PERSISTENCE_MODE_LOCK | PERSISTENCE_MODE_SYNC | PERSISTENCE_MODE_UNLOCK);
	if(PERS_COM_SUCCESS != iRetVal)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to unregister from PAS with error code"),
													DLT_INT(iRetVal));
	}

	return iRetVal;
}


static void*	persIpcTest_ProcThread(void *lpParam)
{
	sint_t 					iRetVal 				= PERS_COM_SUCCESS;

	DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Sending a confirmation to PAS for requestID =");
												DLT_INT(g_iPASRequestID);
												DLT_STRING("..."));

	iRetVal = persIpcSendConfirmationToPAS(g_iPASRequestID, PERSISTENCE_STATUS_LOCKED);
	if(PERS_COM_SUCCESS != iRetVal)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to send PAS confirmation with error code");
													DLT_INT(iRetVal));
	}
	else
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Successfully confirmed PAS request.");
													DLT_INT(g_iPASRequestID);
													DLT_STRING("..."));
	}

	return NIL;
}

static void*	persIpcNSMConfThread(void *lpParam)
{
	NsmErrorStatus_e		eNsmErrorStatus = NsmErrorStatus_NotSet;
	struct timespec ts={
							.tv_sec=1,
							.tv_nsec= 0};

	nanosleep(&ts, NULL);

	eNsmErrorStatus = persIpcLifecycleRequestComplete(g_iNSMRequestID, NsmErrorStatus_Ok);
	if(NsmErrorStatus_Ok != eNsmErrorStatus)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to confirm LifecycleRequest with error :");
													DLT_INT(eNsmErrorStatus));
	}

	return NIL;
}

int		persIpcTest_ChangeNotifCB ( PersIpcPCLChangeNotif_s * notifyStruct )
{
	DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Received change notification :");
												DLT_STRING("keyNotifStatus ="); DLT_INT(notifyStruct->keyNotifStatus);
												DLT_STRING("ldbid ="); DLT_UINT(notifyStruct->ldbid);
												DLT_STRING("resourceID ="); DLT_STRING(notifyStruct->resourceID);
												DLT_STRING("userNo ="); DLT_UINT(notifyStruct->userNo);
												DLT_STRING("seatNo ="); DLT_UINT(notifyStruct->seatNo));

	return PERS_COM_SUCCESS;
}

int     persIpcTest_LifecycleRequestCB(   	unsigned int    requestID,
                                        	unsigned int    request )
{
	DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Received shutdown notification. requestID =");
												DLT_UINT(requestID);
												DLT_STRING("request =");
												DLT_UINT(request));
	g_iNSMRequestID = requestID;

	/* Start confirmation thread - will contain a 1s delay  */
	if(OS_SUCCESS_CODE != pthread_create(&g_hNSMConfThread, NIL, &persIpcNSMConfThread, NIL))
	{

		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR,	DLT_STRING(LT_HDR);
													DLT_STRING("Failed to create NSM confirmation thread."));
	}

	return NsmErrorStatus_ResponsePending;
}

int main(void)
{
	sint_t 					iRetVal;
	NsmErrorStatus_e		eNsmErrorStatus = NsmErrorStatus_NotSet;
	bool_t					bInitIpc 		= false;
	bool_t					bRegForNotif	= false;
	bool_t					bRefToNsm		= false;
	uint32_t				u32NSMRegFlags	= (NSM_SHUTDOWNTYPE_NORMAL | NSM_SHUTDOWNTYPE_FAST);

	struct timespec ts={
						.tv_sec=10,
						.tv_nsec= 0};


	/* Initialize the logging interface */
	DLT_REGISTER_APP("IPCT", "pers_common_ipc test application");
	DLT_REGISTER_CONTEXT(persIPCTestDLTCtx, "IPCT", "pers_common_ipc context");

	DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("Registering to PAS as a PCL client..."));

	/* Init PCL IPC module */
	iRetVal = persIpcTest_InitIpc();
	if(PERS_COM_SUCCESS != iRetVal)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to establish IPC protocol for PCL with error code");
													DLT_INT(iRetVal));
	}
	else
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("Successfully established IPC protocol for PCL."));

		bInitIpc = true;
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		/* Register as shutdown client */
		eNsmErrorStatus = persIpcRegisterShutdownClient (	u32NSMRegFlags,
															5000,
															&persIpcTest_LifecycleRequestCB );
		if(NsmErrorStatus_Ok != eNsmErrorStatus)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to register as shutdown client. Error:");
														DLT_INT(eNsmErrorStatus));
			iRetVal = PERS_COM_FAILURE;
		}
		else
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("Successfully registered as shutdown client."));

			bRefToNsm = true;
		}
	}


	if(PERS_COM_SUCCESS == iRetVal)
	{
		/* Register for change notifications */
		iRetVal = persIpcRegisterNotifyOnChange(&persIpcTest_ChangeNotifCB);
		if(PERS_COM_SUCCESS != iRetVal)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to register for change notifications. Error:");
														DLT_INT(iRetVal));
		}
		else
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("Successfully registered for change notifications."));

			bRegForNotif = true;
		}
	}

	if(PERS_COM_SUCCESS == iRetVal)
	{
		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("sleep for 10 seconds..."));
		nanosleep(&ts, NULL);

		/* Send a change notification */
		iRetVal = persIpcSendChangeNotification(	PersIpcPCLChangeNotif_Changed,
													"resourceX",
													0x00,
													1,
													1);
		if(PERS_COM_SUCCESS != iRetVal)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to send change notification. Error:");
														DLT_INT(iRetVal));
		}
		else
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("Sent change notification."));
		}

		DLT_LOG(persIPCTestDLTCtx, DLT_LOG_INFO, DLT_STRING("sleep for 10 seconds..."));
		nanosleep(&ts, NULL);
	}

	if(true == bRegForNotif)
	{
		/* Unregister from change notifications */
		iRetVal = persIpcUnRegisterNotifyOnChange();
		if(PERS_COM_SUCCESS != iRetVal)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to unregister from change notification. Error:");
														DLT_INT(iRetVal));
		}
	}

	if(true == bRefToNsm)
	{
		/* Unregister from NSM shutdown notifications */
		eNsmErrorStatus = persIpcUnRegisterShutdownClient(u32NSMRegFlags);
		if(NsmErrorStatus_Ok != eNsmErrorStatus)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to unregister from NSM with error code"),
														DLT_INT(eNsmErrorStatus));
		}
	}

	if(true == bInitIpc)
	{
		/* Deinit PCL IPC module */
		iRetVal = persIpcTest_DeinitIpc();
		if(PERS_COM_SUCCESS != iRetVal)
		{
			DLT_LOG(persIPCTestDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Failed to deinit the IPC protocol for PCL. Error:");
														DLT_INT(iRetVal));
		}
	}

	return EXIT_SUCCESS;
}



