/*********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Implementation of DBus for Persistence Administration Service
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date       Author             Reason
* 2014-08-12 uidu0250           CSP_WZ#10775: Use pers_common_ipc for registration to NSM.
* 2014-05-27 uidu0250			OvipRbt#14411:Used glib for watchdog re-triggering
* 2013-09-17 uidu0250			CSP_WZ#5633:  Wait for NSM to start before registration.
* 2013-03-09 uidu0250			CSP_WZ#4480:  Added persadmin_QuitDBusMainLoop function
* 2013-04-04 uidu0250			CSP_WZ#2739:  Moved PAS<->PCL communication to common part under PersCommonIPC.
* 2013.03.26 uidu0250			CSP_WZ#3171:  Update PAS registration to NSM
* 2013.02.15 uidu0250	        CSP_WZ#8849:  Modified PAS<->PCL communication interface
* 2013.02.04 uidu0250	        CSP_WZ#2211:  Rework for QAC compliancy
* 2012.11.28 uidu0250	        CSP_WZ#1280:  Updated implementation according to the updated org.genivi.persistence.admin interface
* 2012.11.13 uidu0250           CSP_WZ#1280:  Initial version
*
**********************************************************************************************************************/ 


#include <stdlib.h>
#include <string.h>
#include <gio/gio.h>
#include <pthread.h>
#include <dlt.h>
#include <systemd/sd-daemon.h>		/* Systemd wdog    */

#include "persComErrors.h"
#include "ssw_pers_admin_dbus.h"
#include "ssw_pers_admin_service.h"


/**********************************************************************************************************************
*
* Local defines, macros, constants and type definitions.
*
**********************************************************************************************************************/
#define	 	OS_SUCCESS_CODE							0

#define		ONE_SEC_IN_US							((uint64_t)1000000)					/* microseconds */
#define		ONE_SEC_IN_MS							(uint64_t)(1000)					/* ms */
#define 	PAS_WATCHDOG_TIMEOUT_DEFAULT_VALUE_US	((uint64_t)(5 * ONE_SEC_IN_US))		/* microseconds */


/**********************************************************************************************************************
*
* Global variables. Initialization of global contexts.
*
**********************************************************************************************************************/
DLT_IMPORT_CONTEXT(persAdminSvcDLTCtx);

static GMainLoop          						*g_pMainLoop          		= NIL;
static GDBusConnection    						*g_pBusConnection     		= NIL;
static pthread_mutex_t 							g_MainLoopInitMtx			= PTHREAD_MUTEX_INITIALIZER;


/**********************************************************************************************************************
*
* Prototypes for local functions (see implementation for description)
*
**********************************************************************************************************************/

/**
 * \brief  Invoked when the name being watched is known not to have an owner.
 *
 * \return void
 **/
static void 		OnNameVanished(	GDBusConnection *connection, const gchar 	*name, gpointer 	user_data);

/**
 * \brief  Get re-trigger rate from environment variable (from .service file)
 *
 * \return re-trigger rate (in seconds)
 **/
static uint32_t 	persadmin_GetWdogRetriggerRate(void);

/**
 * \brief Performs WDOG re-triggering based on the value defined
 *
 * \param user_data : unused, can be NIL
 *
 * \return TRUE if successfulls, FALSE otherwise
 */
static gboolean     persadmin_WDogRetriggerCB (gpointer user_data);


/**********************************************************************************************************************
*
* Invoked when the name being watched is known to have an owner.
*
* \param connection:  The GDBusConnection the name is being watched on.
* \param name:        The name being watched.
* \param name_owner:  Unique name of the owner of the name being watched.
* \param user_data:   Optionally user data
*
* \return void
*
**********************************************************************************************************************/
static void 		OnNameVanished(	GDBusConnection *connection,
									const gchar 	*name,
									gpointer 		user_data)
{
	/* In case the PAS well known name is not present anymore on DBus, leave the main loop. */
	g_main_loop_quit(g_pMainLoop);
}


static uint32_t persadmin_GetWdogRetriggerRate(void)
{
	const char	*sWdogUSec   	= NIL;
	uint64_t   	u64WdogUSec 	= 0;

	sWdogUSec = getenv("WATCHDOG_USEC");
	if(NIL == sWdogUSec)
	{
		/* use default watchdog re-trigger rate */
		u64WdogUSec = PAS_WATCHDOG_TIMEOUT_DEFAULT_VALUE_US;

		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO,	DLT_STRING("Using default watchdog re-trigger rate :");
													DLT_UINT64(u64WdogUSec / 1000);
													DLT_STRING("ms."));
	}
	else
	{
		u64WdogUSec = strtoul(sWdogUSec, NULL, 10);

		/* The min. valid value for systemd is 1 s => WATCHDOG_USEC at least needs to contain 1.000.000 us */
		if(u64WdogUSec < ONE_SEC_IN_US)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR, 	DLT_STRING("Error: Invalid WDOG config: WATCHDOG_USEC:");
														DLT_STRING(sWdogUSec);
														DLT_STRING(".Using default watchdog re-trigger rate :");
														DLT_UINT32(PAS_WATCHDOG_TIMEOUT_DEFAULT_VALUE_US / 1000);
														DLT_STRING("ms"));

			u64WdogUSec = PAS_WATCHDOG_TIMEOUT_DEFAULT_VALUE_US;
		}
		else
		{
			u64WdogUSec /= 2;
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("WDOG retrigger rate [ms]:");
														DLT_UINT32(u64WdogUSec/1000));
		}
	}

	return (uint32_t)(u64WdogUSec / ONE_SEC_IN_US);
}


static gboolean    persadmin_WDogRetriggerCB (gpointer user_data)
{
	sd_notify(0, "WATCHDOG=1");

	DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_INFO, 	DLT_STRING("Triggered systemd WDOG"));

	return (TRUE);
}


/**
 * \brief Starts the main DBus loop. Returns when the DBus connection is closed
 *
 * \return void
 */
void persadmin_RunDBusMainLoop(void)
{
	gchar 		*pDBusAddress		= NIL;
	GError 		*pGError 			= NIL;
	guint 		watcherId;
	bool_t		bContinue			= true;
	bool_t		bNameWatched		= false;

	GBusNameWatcherFlags 	flags =  G_BUS_NAME_WATCHER_FLAGS_NONE;

	/* Initialize GLib */
	g_type_init();			/* deprecated. Since GLib 2.36, the type system is initialized automatically and this function does nothing.*/

	pDBusAddress = g_dbus_address_get_for_bus_sync (PERSISTENCE_ADMIN_SVC_BUS_TYPE,
													NIL,
													&pGError);

	if(NIL == pDBusAddress)
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,	DLT_STRING("Failed to get bus address. Error :");
													DLT_STRING(pGError->message));
		g_error_free(pGError);
		bContinue = false;
	}


	if(true == bContinue)
	{
		/* Connect to D-Bus */
		g_pBusConnection = g_dbus_connection_new_for_address_sync(	pDBusAddress,
																	G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
																	NIL,
																	NIL,
																	&pGError );
		if(NIL == g_pBusConnection)
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,	DLT_STRING("Failed to obtain a DBus connection. Error :");
														DLT_STRING(pGError->message));
			g_error_free(pGError);
			bContinue = false;
		}
	}

	if(true == bContinue)
	{
		uint32_t 		u32RetriggerRate;

		/* Add a callback to watch if the PAS DBus well known name vanishes */
		watcherId = g_bus_watch_name (	PERSISTENCE_ADMIN_SVC_BUS_TYPE,
										PERSISTENCE_ADMIN_SVC_BUS_NAME,
										flags,
										NIL,
										&OnNameVanished,
										NIL,
										NIL);

		bNameWatched = true;

		/* Get watchdog retrigger rate */
		u32RetriggerRate = persadmin_GetWdogRetriggerRate();

		/* Add WDOG re-triggering callback */
		g_timeout_add(	u32RetriggerRate * ONE_SEC_IN_MS,
						&persadmin_WDogRetriggerCB,
						NIL);

		if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopInitMtx))
		{
			DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,	DLT_STRING("Failed to lock DBus connection initialization mutex."));
		}
		else
		{
			/* Create the main loop */
			g_pMainLoop = g_main_loop_new(NIL, FALSE);
			if(NIL == g_pMainLoop)
			{
				DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,	DLT_STRING("Failed to create main loop."));
				bContinue = false;
			}

			pthread_mutex_unlock(&g_MainLoopInitMtx);
		}
	}

	if(true == bContinue)
	{
		/* The main loop is only canceled if the Node is completely shut down or the D-Bus connection fails */
		g_main_loop_run(g_pMainLoop);

	}

	/* The main loop returned, clean up */

	if(true == bNameWatched)
	{
		g_bus_unwatch_name (watcherId);
	}

	if(NIL != g_pMainLoop)
	{
		g_main_loop_unref(g_pMainLoop);
	}
	
	if(NIL != g_pBusConnection)
	{
		g_object_unref(g_pBusConnection);
	}
	
	if(NIL != pDBusAddress)
	{
		g_free(pDBusAddress);
	}
}


/**
 * \brief Quits the main loop
 *
 * \return void
 */
void persadmin_QuitDBusMainLoop(void)
{
	if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopInitMtx))
	{
		DLT_LOG(persAdminSvcDLTCtx, DLT_LOG_ERROR,	DLT_STRING("Failed to lock DBus connection initialization mutex."));
	}
	else
	{
		if(NIL != g_pMainLoop)
		{
			g_main_loop_quit(g_pMainLoop);
		}

		pthread_mutex_unlock(&g_MainLoopInitMtx);
	}
}
