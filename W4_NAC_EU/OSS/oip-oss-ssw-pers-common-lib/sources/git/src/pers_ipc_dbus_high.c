/**********************************************************************************************************************
*
* Copyright (C) 2012 Continental Automotive Systems, Inc.
*
* Author: Petrica.Manoila@continental-corporation.com
*
* Implementation of pers_ipc_dbus_if.h
*
* This Source Code Form is subject to the terms of the Mozilla Public
* License, v. 2.0. If a copy of the MPL was not distributed with this
* file, You can obtain one at http://mozilla.org/MPL/2.0/.
*
* Date            Author            Reason
* 2017.02.21      Cosmin Cernat     Excluded deprecated g_type_init() with compiler directive
* 2017.02.02      Cosmin Cernat     GWM_Sha#3676:
*                                   A summary of the problem which occurs sporadically (very rarely) in the product:
*                                   -The method call RegisterPersAdminNotification message is sent from PAS client to the DBus daemon.
*                                   -The DBus daemon forwards the method call to PAS.
*                                   -The method RegisterPersAdminNotification reply message is sent from PAS to the DBus daemon.
*                                   -The DBus daemon receives the method RegisterPersAdminNotification reply message and
*                                    does NOT send it as it should to the process that made the method call.
*
*                                    Perform a RegisterPersAdminNotification retry in case of operation timed out in order to increase robustness.
*
* 2016.12.12      Danut Hurjui      MRNEVSgp#31812: Add instrumentation to prove that persistence administrator service calls complete on dbus
* 2016.08.31      Cosmin Cernat     MRNEVSgp#26983 : Respond with PERSISTENCE_STATUS_LOCKED to PAS from async call persIpcSendRequestToPCL callback
*                                   in case PERS_COM_SUCCESS is returned from PCL.
* 2016.04.04      Cosmin Cernat     Name all the threads created with pthread_create(). By default they inherit the program name.
* 2016.02.17      Cosmin Cernat     Fixed minor bug in management of the shared memory notification list.
* 2016.02.16      Cosmin Cernat     MRNEVSgp#10796: Decrease synchronous calls timeout form 5 to 2 seconds.
*                                   There are some PCL clients which are using a value of 5 seconds for systemd watchdog. From these
*                                   reason a timeout in a sync call from PCOM will lead to application crash.
* 2016.02.03      Cosmin Cernat     MRNEVSgp#8146: Improving runtime performance by minimizing impact of notifications in the system
*                                   Use a shared memory segment for keeping track of clients registration for each key.
* 2015.08.25      Danut Hurjui      CSP_WZ#16313: Added GError instrumentation at proxy creation
* 2015.08.07      Cosmin Cernat     CSP_WZ#17254 : Wrong glib usage leads to lost dbus messages.
* 2015.07.15      Cosmin Cernat     Remove g_variant_unref() call from OnHandlePersistenceResChange().
*                                   Call g_free() in order to fix memory leak in OnHandlePersistenceResChange() DBus callback.
* 2015.07.13      Danut Hurjui      Synchronize the NSM shutdown done over g_NSMVariableMtx:
*                                  - in case where persIpcLifecycleRequestComplete_DBus_high is executed earlier than OnHandleLifecycleRequest return,
*                                   the g_bLifecycleCompleteToEarly (TRUE) inform to return NsmErrorStatus_Ok instead of response pending.
* 2015.04.02      Cosmin Cernat     Fixed memory leak in OnHandlePersistenceResChange() DBus callback.
* 2015.01.22      Petrica Manoila   OvipRbt#28134 : Not waiting for event from async. callback in case the DBus call is canceled (due to timeout).
* 2015.01.21      Petrica Manoila   CSP_WZ#9783 :  Added application name parameter for PCL registration to PAS.
* 2014.08.12      Petrica Manoila   CSP_WZ#10775 : Add registration to NSM. Add PCL change notifications.
* 2014.07.19      Petrica Manoila   CSP_WZ#11204 : Move DBus IF export under custom context
* 2014.07.15      Petrica Manoila   OvipRbt#18227: Optimize PCL notification mechanism.
* 2014.06.25      Petrica Manoila   CSP_WZ#10762:  Added g_main_context_wakeup call to trigger the return of g_main_loop_run.
* 2014.05.28      Petrica Manoila   CSP_WZ#10539:  Remove DBus communication overhead.
* 2014.05.22      Petrica Manoila   CSP_WZ#9788 :  Use asynchronous communication in pers_common_ipc. Use CLOCK_MONOTONIC for timeout calculation.
* 2014.03.24      Petrica Manoila   CSP_WZ#8755 :  Notify PCL about a PAS restart.
* 2014.03.07      Petrica Manoila   CSP_WZ#6010 :  Fixed various issues. Fixed KW deviations.
* 2013.04.03      Petrica Manoila   CSP_WZ#2739 :  Initial creation
*
**********************************************************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
#include <gio/gio.h>
#include <dlt.h>
#include <sys/mman.h>
#include <sys/stat.h> /* For mode constants */
#include <fcntl.h> /* For O_* constants */
#include <sys/file.h> /* for flock */
#include <sys/prctl.h>

#include "persComErrors.h"
#include "persComTypes.h"
#include "persComIpc.h"
#include "PasClientNotificationGen.h"
#include "pers_ipc_dbus_if.h"
#include "pers_ipc_dbus_high_if.h"
#include "NodeStateTypes.h"
#include "NodeStateConsumer.h"
#include "NodeStateLifecycleConsumer.h"


/* ---------- local defines, macros, constants and type definitions ------------ */

#define        OS_SUCCESS_CODE                        0

#define        NOTIF_FLAG_CLEAR                       0
#define        NOTIF_FLAG_SET                         1

#define        ONE_SEC_IN_MS                          ((sint64_t)1000)                          /* one second in ms */
#define        ONE_MS_IN_NS                           ((sint64_t)1000000)                       /* one ms in ns */
#define        ONE_SEC_IN_NS                          ((sint64_t)ONE_SEC_IN_MS * ONE_MS_IN_NS)  /* one second in ns */

#define        DBUS_SYNC_RESP_TIMEOUT_MS              (2 * ONE_SEC_IN_MS)                       /* 2s */

#define        PERS_IPC_INIT_DBUS_INFO_ARRAY_SIZE     ((uint32_t)24)

#define        LT_HDR                                 "COMMON_IPC >>"

#define        RESOURCE_ID_MAX_SIZE                   64  /* The maximum length of the resourceId */
#define        DBUS_NAME_MAX_SIZE                     16  /* The maximum length of the application DBus name */
#define        APP_NAME_MAX_SIZE                      32  /* The maximum length of the application name registered for a resourceId change notification */
#define        MAX_REGISTERED_APPS_COUNT              8   /* The maximum count of applications which can be registered for a resourceId change notification */
#define        MAX_RESOURCES_COUNT                    128 /* The maximum count of resourcesId's for which applications can register for change notification */
#define        NOTIFICATION_LIST_STATUS_SIZE          8
#define        NO_KEY                                 "NO_RESOURCE_ID"
#define        NO_DBUS_NAME                           "NO_DBUS_NAME"
#define        NO_APP_NAME                            "NO_APP_NAME"
#define        NOTIFICATION_LIST_DIRTY                "DIRTY" /* Notification list shared memory initialization was started but not finished */
#define        NOTIFICATION_LIST_CLEAN                "CLEAN" /* Notification list shared memory initialization was started and finished with success */

/* This define gives the name for the resources notification list shared memory. */
#define        DBUS_NOTIFICATION_LIST_SHM             "/persIpcDBusNotificationListSHM"

/* File name used for the syncronization of the shared memory management */
#define        DBUS_NOTIFICATION_LIST_SYNC            "/tmp/.persIpcDBusNotificationListSync"

/* Macro for array length */
#define        ITEMS_IN_ARRAY(array) (sizeof((array)) / sizeof((array)[0]))

#define        STRNCPY_SAFE(destination, source, size) \
               memset((destination), '\0', (size)); \
               strncpy((destination), (source), (size) - 1);

typedef struct persIpcDBusClientInfo_s_
{
   pstr_t                              busName;
   pstr_t                              objName;
   pstr_t                              appName;
   OipPersistenceAdminconsumerProxy *  pIpcDBusPCLProxy;    /* PersadminConsumer proxy object */
   GCancellable                     *  pPASRequestCancel;   /* PAS async request cancellable object */
   bool_t                              bRequestInProgress;  /* indicates if the PCL client received the request */
   sint_t                              requestID;           /* identifies the current request id */
}persIpcDBusClientInfo_s;

typedef struct persIpcDBusPASReqCtx_s_
{
   sint_t         clientID;
   sint_t         requestID;
   uint_t         request;
}persIpcDBusPASReqCtx_s;

/* Notification list contains multiple notification items. A notification item contains a resource name and the registered app names with their DBus unique name */
typedef struct persIpcDBusRegisteredApp_s_
{
   char dbusUniqueName[DBUS_NAME_MAX_SIZE];
   char appName[APP_NAME_MAX_SIZE];
}persIpcDBusRegisteredApp_s;

typedef struct persIpcDBusNotificationItem_s_
{
   char resourceId[RESOURCE_ID_MAX_SIZE];
   persIpcDBusRegisteredApp_s registeredAppList[MAX_REGISTERED_APPS_COUNT];
}persIpcDBusNotificationItem_s;

typedef struct persIpcDBusNotificationList_s_
{
   char notifListStatus[NOTIFICATION_LIST_STATUS_SIZE];
   persIpcDBusNotificationItem_s notifItems[MAX_RESOURCES_COUNT];
}persIpcDBusNotificationList_s;

typedef struct persIpcDBusNotifListSupport_s_
{
   int    iFdNotifListSync;      /* File descriptor used to synchronize access from different processes to DBUS_NOTIFICATION_LIST_SHM */
   uint_t uRegisteredResCount;   /* Number of resources for which current application is registered*/
   bool_t bNotifListShmInit;     /* Flag indicating whether the notification list shared memory area it's initialized */
}persIpcDBusNotifListSupport_s;

/* ----------global variables. initialization of global contexts ------------ */

DLT_IMPORT_CONTEXT(persComIpcDLTCtx);


/* ------------------------------ PAS specific ------------------------------ */

/* Init */
static PersAdminPASInitInfo_s                   g_pPersIpcPASInfo;                     /* PAS IPC initialization struct */

/* Client info management */
static persIpcDBusClientInfo_s               ** g_persIpcDBusClientInfoArray        = NIL;
static uint32_t                                 g_persIpcDBusClientInfoArraySize    = 0;
static uint32_t                                 g_persIpcDBusClientInfoMaxArraySize = 0;
static pthread_mutex_t                          g_persIpcDBusClientInfoArrayMtx     = PTHREAD_MUTEX_INITIALIZER;    /* mutex for the access to the DBus client info array */

/* DBus */
static OipPersistenceAdminSkeleton            * g_pPersAdminSkeleton                      = NIL;       /* PAS skeleton */
static gulong                                   g_ulRegPersAdminNotifSignalHandlerID      = 0;
static gulong                                   g_ulUnRegPersAdminNotifSignalHandlerID    = 0;
static gulong                                   g_ulPersAdminReqCompletedSignalHandlerID  = 0;


/* ------------------------------ PCL specific ------------------------------ */

/* Init */
static PersAdminPCLInitInfo_s                   g_pPersIpcPCLInfo;      /* PCL IPC initialization struct */

/* Client state */
static bool_t                                   g_bRegToPAS                      = false;    /* PCL registration status */
static pstr_t                                   g_pAppName                       = NIL;      /* PCL registration app name */
static uint_t                                   g_uPCLRegFlags;                              /* PCL registration flags */
static uint_t                                   g_uPCLRegTimeout;                            /* PCL registration timeout */
static pthread_t                                g_hReconnectThread               = 0;

/* DBus */
static OipPersistenceAdminconsumerSkeleton    * g_pPersAdminConsumerSkeleton     = NIL;
static OipPersistencePclSkeleton              * g_pPersPclSkeleton               = NIL;
static OipPersistenceAdminProxy               * g_pPersAdminProxy                = NIL;
static guint                                    g_uPersResChangeSignalHandlerID        = 0;
static gulong                                   g_ulPersAdminRequestSignalHandlerID    = 0;
static gulong                                   g_ulServiceRestartSignalHandlerID      = 0;

/* PersistenceResChange notification specific global variable */
static persIpcDBusNotificationList_s          * g_pDBusNotifList   = NIL;
static persIpcDBusNotifListSupport_s            g_notifListSupport = {-1, 0, false};

/* ------------------------------ Common ----------------------------- */

static volatile int                             g_MainLoopThreadFlag       = NOTIF_FLAG_CLEAR;
static pthread_cond_t                           g_MainLoopThreadFlagCV;
static pthread_mutex_t                          g_MainLoopThreadFlagMtx    = PTHREAD_MUTEX_INITIALIZER;

/* DBus - connection */
static GDBusConnection                        * g_pDBusConnection          = NIL;      /* DBus connection */
static bool_t                                   g_bDBusConnInit            = false;    /* DBus connection initialization status */

/* DBus - main loop */
static pthread_t                                g_hMainLoopThread          = 0;        /* main loop thread */
static GMainLoop                              * g_pMainLoop                = NIL;      /* main loop */
static GMainContext                           * g_pMainContext             = NIL;      /* main context */

/* Context invocation */
static volatile int                             g_ContextInvokeRespFlag        = NOTIF_FLAG_CLEAR;
static pthread_cond_t                           g_ContextInvokeRespFlagCV;
static pthread_mutex_t                          g_ContextInvokeRespFlagMtx     = PTHREAD_MUTEX_INITIALIZER;
static sint_t                                   g_iContextInvokeRetVal         = PERS_COM_SUCCESS;

/* Syncronize the shutdown responses to NSM */
static bool_t                                   g_bLifecycleCompleteBeforePending      = false; /* Determinates if the persistence client finished the shutdown before the pending response is send. */

static bool_t                                   g_bResponsePendingStatus               = false; /* The Status of the Response Pending*/
static pthread_mutex_t                          g_NSMVariableMtx                       = PTHREAD_MUTEX_INITIALIZER;

/* Registration to NSM as shutdown client */
static NodeStateLifeCycleConsumerSkeleton     * g_pNSLCSkeleton                        = NIL;
static NodeStateConsumerProxy                 * g_pNSCProxy                            = NIL;
static gulong                                   g_ulLifecycleRequestSignalHandlerID    = 0;

static persIpcLifecycleRequest_f                g_pLifecycleRequestCB                  = NIL;

/* Registration for PCL change notifications */
static persIpcChangeNotif_f                     g_pPCLChangeNotifCB                    = NIL;


/* ---------------------- PAS local functions ---------------------------------- */

static void       OnBusAcquired_cb(   GDBusConnection *connection, const gchar     *name, gpointer user_data);
static void       OnNameAcquired_cb(   GDBusConnection *connection, const gchar     *name, gpointer user_data);
static void       OnNameLost_cb(   GDBusConnection *connection, const gchar     *name, gpointer     user_data);


/* RegisterPersAdminNotification method handler - signature based on generated code */
static gboolean   OnHandleRegisterPersAdminNotification (   OipPersistenceAdmin        *object,
                                                            GDBusMethodInvocation      *invocation,
                                                            const gchar                *arg_BusName,
                                                            const gchar                *arg_ObjName,
                                                            const gchar                *arg_AppName,
                                                            gint                       arg_NotificationFlag,
                                                            guint                      arg_TimeoutMs);

/* UnregisterPersAdminNotification method handler - signature based on generated code */
static gboolean   OnHandleUnregisterPersAdminNotification(  OipPersistenceAdmin           *object,
                                                            GDBusMethodInvocation         *invocation,
                                                            const gchar                   *arg_BusName,
                                                            const gchar                   *arg_ObjName,
                                                            gint                          arg_NotificationFlag);

/* PersistenceAdminRequestCompleted method handler - signature based on generated code */
static gboolean   OnHandlePersAdminRequestCompleted(  OipPersistenceAdmin           *object,
                                                      GDBusMethodInvocation         *invocation,
                                                      guint                         arg_RequestId,
                                                      gint                          arg_StatusFlag);

/* Callback for async PersistenceAdminRequest call result */
static void       persIpcPersAdminRequestCB (   GObject        *source_object,
                                                GAsyncResult   *res,
                                                gpointer       user_data);

/**
 * \brief    Export org.genivi.persistence.admin interface
 *
 * \param   connection   PAS DBus connection
 *
 * \return    true for success, false otherwise
 */
static bool_t     persIpcExportPersistenceAdminIF(GDBusConnection       *connection);

/**
 * \brief    Unexport interface org.genivi.persistence.admin
 *
 * \return    void
 */
static void       persIpcUnexportPersistenceAdminIF(void);

/* PAS DBus loop thread */
static void*      persIpcPASLoopThread(void *lpParam);

/**
 * \brief   Get a client ID for the provided DBus info
 *
 * \param   busName  client DBus name
 * \param   objName  client DBus object name
 * \param   clientID output parameter containing the id of the client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcGetIdForDBusInfo(const pstr_t      busName,
                                          const pstr_t      objName,
                                          uint32_t       *  clientID);

/**
 * \brief    Get client ID for application name
 *
 * \param   appName     client application name
 * \param   clientID    output parameter containing the id of the client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcGetIdForAppName( const pstr_t         appName,
                                          uint32_t          *  clientID);

/**
 * \brief    Update DBus info for specified client ID
 *
 * \param   clientID    the id of the client (returned by persIpcGetIdForAppName)
 * \param   busName     client DBus name
 * \param   objName     client DBus object name
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcUpdateDBusInfo(  const uint32_t             clientID,
                                          const pstr_t               busName,
                                          const pstr_t               objName);

/**
 * \brief    Add a new client with the specified info to the list of DBus clients
 *
 * \param   busName     client DBus name
 * \param   objName     client DBus object name
 * \param   appName     client application name
 * \param   pClientId   output parameter containing the id of the added client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcAddDBusClient(const pstr_t      busName,
                                       const pstr_t      objName,
                                       const pstr_t      appName,
                                       puint32_t         pClientId);

/**
 * \brief    Remove the DBus client specified by clientId
 *
 * \param   clientId    the id of the DBus client
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcRemoveDBusClient(   uint32_t   clientId );

/**
 * \brief    Reallocate the DBus client list
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcReallocDBusClientList(void);

/**
 * \brief    Release the list containing the DBus client info
 *
 * \return    void
 */
static void       persIpcReleaseDBusClientInfo(void);

/**
 * \brief Initialize a cond variable using a CLOCK_MONOTONIC clock id for the clock attribute
 *
 * \param cond : pointer to cond var
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint32_t   initCondMonotonic(pthread_cond_t *cond);


/* ---------------------- PCL local functions ---------------------------------- */

/* PersAdminRequest method handler - signature based on generated code */
static gboolean   OnHandlePersAdminRequest ( OipPersistenceAdminconsumer   *  object,
                                             GDBusMethodInvocation         *  invocation,
                                             gint                             arg_Request,
                                             gint                             arg_RequestId);

/* ServiceRestart signal handler - signature based on generated code */
static void       OnHandleServiceRestart   (   OipPersistenceAdmin *object );

/* PersistenceResChange signal handler - signature based on GDBus API */
static void       OnHandlePersistenceResChange (GDBusConnection   *  connection,
                                                const gchar       *  sender_name,
                                                const gchar       *  object_path,
                                                const gchar       *  interface_name,
                                                const gchar       *  signal_name,
                                                GVariant          *  parameters,
                                                gpointer             user_data);

/**
 * \brief    Export org.genivi.persistence.adminconsumer interface
 *
 * \param   connection   PCL DBus connection
 *
 * \return    true for success, false otherwise
 */
static bool_t     persIpcExportPersistenceAdminConsumerIF(GDBusConnection       *connection);

/**
 * \brief    Unexport org.genivi.persistence.adminconsumer interface
 *
 * \return    void
 */
static void       persIpcUnexportPersistenceAdminConsumerIF(void);

/**
 * \brief    Export org.genivi.persistence.pcl interface
 *
 * \param   connection   PCL DBus connection
 *
 * \return    true for success, false otherwise
 */
static bool_t     persIpcExportPersistencePclIF(GDBusConnection    *connection);

/**
 * \brief    Unexport org.genivi.persistence.pcl interface
 *
 * \return    void
 */
static void       persIpcUnexportPersistencePclIF(void);

/* PCL main loop thread */
static void*      persIpcPCLLoopThread(void *lpParam);

/* PCL DBus initialization function */
static sint_t     persIpcInitPCL_DBus_high(void);

/* PCL DBus deinit function */
static sint_t     persIpcDeinitPCL_DBus_high(void);

/* Reconnect to PAS thread (try to register again for persistence notifications) */
static void*      persIpcPCLReconnectThread(void *lpParam);


/* ---------------------- Common local functions ---------------------------------- */

/* LifecycleRequest DBus handler - signature based on generated code */
static gboolean   OnHandleLifecycleRequest ( NodeStateLifeCycleConsumer    *  object,
                                             GDBusMethodInvocation         *  invocation,
                                             guint                            arg_Request,
                                             guint                            arg_RequestId);

/**
 * \brief    Export org.genivi.NodeStateManager.LifeCycleConsumer interface
 *
 * \param   connection   PCL DBus connection
 *
 * \return    true for success, false otherwise
 */
static bool_t     persIpcExportNSMConsumerIF(GDBusConnection             *connection);

/**
 * \brief    Unexport org.genivi.NodeStateManager.LifeCycleConsumer interface
 *
 * \return    void
 */
static void       persIpcUnexportNSMConsumerIF(void);

/**
 * \brief    Wait for response from the function invoked by g_main_context_invoke()
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t     persIpcWaitContextInvokeResp(void);

/**
 * \brief    Set DBus async response and notify that the response is ready
 *
 * \param    sResp   the response code received from the function invoked by g_main_context_invoke()
 *
 * \return    void
 */
static void       persIpcSetContextInvokeResp(sint_t      sResp);

/**
 * \brief    Function passed to g_main_context_invoke()
 *
 * \param    data   data to pass to function
 *
 * \return   FALSE in order to remove the GSource from the main loop
 */
static gboolean persIpcDbusSignalSubscribe(gpointer data);

/**
 * \brief    Function passed to g_main_context_invoke()
 *
 * \param    data   data to pass to function
 *
 * \return   FALSE in order to remove the GSource from the main loop
 */
static gboolean persIpcDbusPersistenceAdminRequest(gpointer data);

/**
 * \brief    Register a Dbus unique name for a resource ID change notification
 *
 * \param    resourceId         [in] The resource ID for which change notification is required
 * \param    pDbusUniqueName    [in] The DBus unquie name which needs to be notified when resourceId value changes
 * \param    pAppName           [in] The application name
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcAddDBusNameForResource(const pstr_t  resourceId, const pstr_t  pDbusUniqueName, const pstr_t pAppName);

/**
 * \brief    Un-Register a Dbus unique name for a resource ID change notification
 *
 * \param    resourceId         [in] The resource ID for which change notification is not required anymore
 * \param    pDbusUniqueName    [in] The DBus unquie name which no longer need to be notified when resourceId value changes
 * \param    pAppName           [in] The application name
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcRemoveDBusNameForResource(const pstr_t resourceId, const pstr_t  pDbusUniqueName, const pstr_t pAppName);

/**
 * \brief    Broadcast PersistenceResChange DBus signal to all clients registered for resourceId change notification
 *
 * \param notifyReason                 [in] the modification performed on the key
 * \param resourceId                   [in] resource ID
 * \param ldbid                        [in] logical database ID
 * \param userNo                       [in] the user ID; userNo=0 can not be used as user-ID because ‘0’ is defined as System/node
 * \param seatNo                       [in] the seat number
 *
 * \return   FALSE in order to remove the GSource from the main loop
 */
static sint_t persIpcDBusSendSpecificNotification(PersIpcPCLChangeNotif_e      notifyReason,
                                                  const pstr_t                 resourceId,
                                                  uint_t                       ldbid,
                                                  uint_t                       userNo,
                                                  uint_t                       seatNo);

/**
 * \brief    Take exclusive lock on file DBUS_NOTIFICATION_LIST_SYNC pointed by iFdNotifListSync
 *
 * \return   true on success, false for error
 */
static bool_t persIpcLockShmSyncFile(void);

/**
 * \brief    Release exclusive lock on file DBUS_NOTIFICATION_LIST_SYNC pointed by iFdNotifListSync
 *
 * \return   true on success, false for error
 */
static bool_t persIpcUnlockShmSyncFile(void);

/**
 * \brief    Open the file DBUS_NOTIFICATION_LIST_SYNC or create it if it does not exist.
 *           Open the shared memory DBUS_NOTIFICATION_LIST_SHM or create it if it does not exist.
 *
 * \param    pAppName   [in] The application name
 *
 * \return   true on success, false for error
 */
static bool_t persIpcInitNotificationListShm(const pstr_t pAppName);

/**
 * \brief    Close file DBUS_NOTIFICATION_LIST_SYNC. Unmap DBUS_NOTIFICATION_LIST_SHM.
 *
 * \return   void
 */
static void persIpcDeInitNotificationList(void);

/**
 * \brief Initialize PAS IPC DBus component
 *
 * \note : The function creates the DBus connection and tries to obtain the DBus name
 *          and exports the org.genivi.persistence.admin interface.
 *         It runs the DBus main loop on a second thread.
 *
 * \param  pInitInfo   [in] pointer to a \ref PersAdminPASInitInfo_s structure containing
 *                           the supported callbacks
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t       persIpcInitPAS_DBus_high(PersAdminPASInitInfo_s       *pInitInfo)
{
   sint_t         sRetVal       = PERS_COM_SUCCESS;
   bool_t         bSyncObjInit   = false;
   bool_t         bThreadStarted   = false;

   if(true == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("PAS DBus connection already initialized."));
      sRetVal = PERS_COM_FAILURE;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(NIL == pInitInfo)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_high call."));
         sRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if((NIL == pInitInfo->pRegCB)       ||
         (NIL == pInitInfo->pUnRegCB)      ||
         (NIL == pInitInfo->pReqCompleteCB))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Invalid parameter in persIpcInitPAS_DBus_high call."));
         sRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      g_pPersIpcPASInfo.pRegCB           = pInitInfo->pRegCB;
      g_pPersIpcPASInfo.pUnRegCB         = pInitInfo->pUnRegCB;
      g_pPersIpcPASInfo.pReqCompleteCB   = pInitInfo->pReqCompleteCB;

      /* Init main loop thread cond */
      sRetVal = initCondMonotonic(&g_MainLoopThreadFlagCV);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to init PAS main loop thread cond. Error :");
                                          DLT_INT(sRetVal));
      }
      else
      {
         /* Init async response cond */
         sRetVal = initCondMonotonic(&g_ContextInvokeRespFlagCV);
         if(PERS_COM_SUCCESS != sRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                             DLT_STRING("Failed to init async response cond. Error :");
                                             DLT_INT(sRetVal));

            pthread_cond_destroy(&g_MainLoopThreadFlagCV);
         }
         else
         {
            /* Released by the PAS loop thread, if the thread is created */
            bSyncObjInit = true;
         }
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Create DBus main loop thread */
      if(OS_SUCCESS_CODE != pthread_create(&g_hMainLoopThread, NIL, persIpcPASLoopThread, NIL))
      {

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to create PAS loop thread."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bThreadStarted = true;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Wait for DBus connection initialization */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock main loop mutex for wait."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         while (NOTIF_FLAG_SET != (NOTIF_FLAG_SET & g_MainLoopThreadFlag))
         {
            pthread_cond_wait (&g_MainLoopThreadFlagCV, &g_MainLoopThreadFlagMtx);
         }
         g_MainLoopThreadFlag = NOTIF_FLAG_CLEAR;
         pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
      }
   }

   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("PAS DBus connection setup failed."));

      sRetVal = PERS_COM_FAILURE;
   }

   /* Error handling */
   if(PERS_COM_SUCCESS != sRetVal)
   {
      if(true == g_bDBusConnInit)
      {
         /* Quit main loop */
         g_main_loop_quit(g_pMainLoop);

         /* The g_main_loop_quit call does not always trigger g_main_loop_run to return -> use g_main_context_wakeup */
         g_main_context_wakeup(g_pMainContext);
      }

      if(true == bThreadStarted)
      {
         /* Issue with g_main_loop_run - it does not always return after the call to g_main_loop_quit
          * The thread is not waited anymore, in order to avoid a hang.
          */
         /* Wait for persIpcPASLoopThread */
         /* pthread_join(g_hMainLoopThread, NIL); */

         /* Release PAS main loop context */
         /*
            g_main_context_unref(g_pMainContext);
            g_pMainContext = NIL;
         */
      }
      else
      {
         if(true == bSyncObjInit)
         {
            pthread_cond_destroy(&g_ContextInvokeRespFlagCV);
            pthread_cond_destroy(&g_MainLoopThreadFlagCV);
         }
      }
   }
   else
   {
      /* Send a notification that the service started */
      oip_persistence_admin_emit_service_restart((OipPersistenceAdmin*)g_pPersAdminSkeleton);
   }

   return sRetVal;
}


/**
 * \brief Sends over DBus a request to the PCL client specified by clientId.
 * \note : Each requestId should be unique.
 *
 * \param clientID                   [in] the client ID returned by the supplied pRegCB callback
 * \param requestID                   [in] a unique identifier generated for every request
 * \param request                   [in] the request to be sent (bitfield using a valid
 *                                           combination of any of the following flags : 
 *                                           ::PERSISTENCE_MODE_LOCK, ::PERSISTENCE_MODE_SYNC and ::PERSISTENCE_MODE_UNLOCK)
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 *   PERS_COM_IPC_ERR_PCL_NOT_AVAILABLE is returned in case the client is not responding or is not present on DBus
 */
sint_t      persIpcSendRequestToPCL_DBus_high(  sint_t            clientID,
                                                sint_t            requestID,
                                                uint_t            request)
{
   sint_t                        iRetVal                = PERS_COM_SUCCESS;
   persIpcDBusPASReqCtx_s       *pIpcDBusPASReqCtx      = NIL;


   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Create the user_data content to pass to invoked function witin g_main_context_invoke() call*/
      pIpcDBusPASReqCtx = (persIpcDBusPASReqCtx_s   *)malloc(sizeof(*pIpcDBusPASReqCtx));
      if(NIL == pIpcDBusPASReqCtx)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to allocate memory for request context."));
         iRetVal = PERS_COM_ERR_OUT_OF_MEMORY;
      }
      else
      {
         pIpcDBusPASReqCtx->clientID    = clientID;
         pIpcDBusPASReqCtx->requestID   = requestID;
         pIpcDBusPASReqCtx->request     = request;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Invokes a function in such a way that context g_pMainContext is owned during the invocation of function persIpcDbusPersistenceAdminRequest().
      An idle source is created to call function persIpcDbusPersistenceAdminRequest() and that source is attached to context g_pMainContext (presumably to be run in another thread).
      The idle source is attached with G_PRIORITY_DEFAULT priority. */
      g_main_context_invoke (g_pMainContext, persIpcDbusPersistenceAdminRequest, pIpcDBusPASReqCtx);

      /* Wait for response from persIpcDbusPersistenceAdminRequest() call */
      iRetVal = persIpcWaitContextInvokeResp();
   }

   return iRetVal;
}

static gboolean persIpcDbusPersistenceAdminRequest(gpointer data)
{
   sint_t                              iRetVal                 = PERS_COM_SUCCESS;
   bool_t                              bLockedClientListMtx    = false;
   persIpcDBusPASReqCtx_s             *pIpcDBusPASReqCtx       = NIL;
   sint_t                              clientID;
   sint_t                              requestID;
   uint_t                              request;
   GError                             *pGError                 = NIL;

   if(NIL == data)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Invalid parameter received in PersAdminRequestCB."));
      iRetVal = PERS_COM_ERR_INVALID_PARAM;
   }
   else
   {
      pIpcDBusPASReqCtx = (persIpcDBusPASReqCtx_s   *)data;

      clientID = pIpcDBusPASReqCtx->clientID;
      requestID = pIpcDBusPASReqCtx->requestID;
      request = pIpcDBusPASReqCtx->request;
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(false == g_bDBusConnInit)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus connection not initialized."));
         iRetVal = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Get client DBus info */

      /* Acquire mutex on array of DBus client info */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock DBus client info list mutex."));
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bLockedClientListMtx = true;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if((clientID >= g_persIpcDBusClientInfoArraySize) || (NIL == g_persIpcDBusClientInfoArray[clientID]))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Invalid client specified :");
                                          DLT_INT(clientID));
         iRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Get the PCL proxy object - if not already available */
      if(NIL == g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy)
      {
         g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy = (OipPersistenceAdminconsumerProxy *)oip_persistence_adminconsumer_proxy_new_sync(   g_pDBusConnection,
                                                                                                                     G_DBUS_PROXY_FLAGS_DO_NOT_LOAD_PROPERTIES | G_DBUS_PROXY_FLAGS_DO_NOT_CONNECT_SIGNALS,
                                                                                                                     g_persIpcDBusClientInfoArray[clientID]->busName,
                                                                                                                     g_persIpcDBusClientInfoArray[clientID]->objName,
                                                                                                                     NIL,
                                                                                                                     &pGError);
         if(NIL == g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus PersAdminConsumer proxy creation failed with error:");
                                          DLT_STRING(pGError->message));
            g_error_free(pGError);
            iRetVal = PERS_COM_FAILURE;
         }
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Build async request cancellable object - if not already available */
      if(NIL == g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel)
      {
         g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel = g_cancellable_new();
         if(NIL == g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus async request cancellable object creation failed."));
            iRetVal = PERS_COM_FAILURE;
         }
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {

      /* Cancel any request in progress sent to this client */
      if(true == g_persIpcDBusClientInfoArray[clientID]->bRequestInProgress)
      {
         g_cancellable_cancel (g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel);

      }

      /* Reset request cancellable object */
      g_cancellable_reset(g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel);

      /* Asynchronous call to "PersistenceAdminRequest" */
      oip_persistence_adminconsumer_call_persistence_admin_request(   (OipPersistenceAdminconsumer *)g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy,
                                                      (gint)request,
                                                      (guint)requestID,
                                                      g_persIpcDBusClientInfoArray[clientID]->pPASRequestCancel,
                                                      &persIpcPersAdminRequestCB,
                                                      pIpcDBusPASReqCtx );
      pIpcDBusPASReqCtx = NIL;

      /* Set the "request in progress" flag along with the current request */
      g_persIpcDBusClientInfoArray[clientID]->bRequestInProgress    = true;
      g_persIpcDBusClientInfoArray[clientID]->requestID         = requestID;

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                    DLT_STRING("Sent async request to application : ");
                                    DLT_STRING(g_persIpcDBusClientInfoArray[clientID]->appName);
                                    DLT_STRING("with Bus Name : \"");
                                    DLT_STRING(g_persIpcDBusClientInfoArray[clientID]->busName);
                                    DLT_STRING("\" and Object Path : \"");
                                    DLT_STRING(g_persIpcDBusClientInfoArray[clientID]->objName);
                                    DLT_STRING("\" Flags=");
                                    DLT_INT(request);
                                    DLT_STRING(" RequestId=");
                                    DLT_INT(requestID);
                                    DLT_STRING("\"."));

      /* Do not wait for the PCL response */
      iRetVal = PERS_COM_ERR_RESPONSE_PENDING;
   }

   if(true == bLockedClientListMtx)
   {
      /* Release array mutex */
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   if(NIL != pIpcDBusPASReqCtx)
   {
      /* Release if the request is not sent */
      free(pIpcDBusPASReqCtx);
   }

   /* Notify the thread waiting for the result */
   persIpcSetContextInvokeResp(iRetVal);

   /* Remove the GSource from the main loop in which g_pMainContext is running*/
   return FALSE;
}


/**
 * \brief Register PCL client to PAS over DBus
 *
 * \note : An additional thread is created for communication purposes.
 *          Initialize members of the supplied PersAdminPCLInitInfo_s structure before calling this function.
 * 
 * \param pInitInfo                    [in] pointer to a \ref PersAdminPCLInitInfo_s structure containing the supported callbacks
 * \param appName                      [in] the same application name specified in the pclInitLibrary call (the name must be unique in the system)
 * \param flags                        [in] supported notification flags
 * \param timeout                      [in] maximum time needed to process any supported request
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t       persIpcRegisterToPAS_DBus_high( PersAdminPCLInitInfo_s         *    pInitInfo,
                                             const pstr_t                        appName,
                                             uint_t                              flags,
                                             uint_t                              timeout)
{
   sint_t          sRetVal       = PERS_COM_SUCCESS;
   const gchar    *gUniqueName   = NIL;
   bool_t          bAlreadyInit  = false;
   GError         *pGError       = NIL;

   if((NIL == pInitInfo) || (NIL == appName))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Invalid parameter in persIpcRegisterToPAS_DBus_high call."));
      sRetVal = PERS_COM_ERR_INVALID_PARAM;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(NIL == pInitInfo->pReqCB)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Invalid parameter in persIpcRegisterToPAS_DBus_high call."));
         sRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      g_pPersIpcPCLInfo.pReqCB         = pInitInfo->pReqCB;

      /* Init DBus connection */
      if(false == g_bDBusConnInit)
      {
         sRetVal = persIpcInitPCL_DBus_high();
         if(PERS_COM_SUCCESS != sRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                          DLT_STRING("persIpcInitPCL_DBus_high call failed with error code :");
                                          DLT_INT(sRetVal));
         }
      }
      else
      {
         bAlreadyInit = true;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      gUniqueName = g_dbus_connection_get_unique_name(g_pDBusConnection);
      if(NIL == gUniqueName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to obtain the unique DBus name."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully obtained unique bus name :");
                                       DLT_STRING(gUniqueName));
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {

      if(NIL == g_pPersAdminProxy)
      {
         /* Get the PAS proxy object */
         g_pPersAdminProxy = (OipPersistenceAdminProxy *)oip_persistence_admin_proxy_new_sync(   g_pDBusConnection,
                                                                           G_DBUS_PROXY_FLAGS_DO_NOT_LOAD_PROPERTIES | G_DBUS_PROXY_FLAGS_DO_NOT_CONNECT_SIGNALS,
                                                                           PERS_IPC_DBUS_PAS_BUS_NAME,
                                                                           PERS_IPC_DBUS_PAS_OBJ_PATH,
                                                                           NIL,
                                                                           &pGError);
         if(NIL == g_pPersAdminProxy)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus PersAdmin proxy creation failed with error: ");
                                          DLT_STRING(pGError->message));
            g_error_free(pGError);
            sRetVal = PERS_COM_FAILURE;
         }
         else
         {
            g_dbus_proxy_set_default_timeout((GDBusProxy *)g_pPersAdminProxy, DBUS_SYNC_RESP_TIMEOUT_MS);

            /* Connect to the ServiceRestart signal */
            g_ulServiceRestartSignalHandlerID = g_signal_connect (   g_pPersAdminProxy, "service-restart", G_CALLBACK (OnHandleServiceRestart), NIL);
            if(g_ulServiceRestartSignalHandlerID <= 0)
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                                DLT_STRING("Failed to connect signal handler for ServiceRestart."));
               g_object_unref(g_pPersAdminProxy);
               g_pPersAdminProxy = NIL;

               sRetVal = PERS_COM_FAILURE;
            }
         }
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      gboolean    gbRetVal           = false;
      GError     *pError             = NIL;
      bool_t      bIsRetryRequired   = false;
      uint_t      uRetryCounter      = 0;
      gint        outErrorCode;

      do
      {
         bIsRetryRequired = false;

         /* Synchronous call to "RegisterPersAdminNotification" */
         gbRetVal = oip_persistence_admin_call_register_pers_admin_notification_sync((OipPersistenceAdmin *)g_pPersAdminProxy,
                                                                  gUniqueName,
                                                                  PERS_IPC_DBUS_CONSUMER_OBJ_PATH,
                                                                  appName,
                                                                  (gint)flags,
                                                                  (guint)timeout,
                                                                  &outErrorCode,
                                                                  NIL,
                                                                  &pError);
         if(false == gbRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus RegisterPersAdminNotification sync call failed with DBus error :");
                                          DLT_STRING(pError->message));

            /* Operation timed out */
            if(G_IO_ERROR_TIMED_OUT == pError->code)
            {
               bIsRetryRequired = true;
            }

            g_error_free(pError);
            sRetVal = PERS_COM_FAILURE;
         }
         else
         {
            sRetVal = (sint32_t)outErrorCode;

            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus RegisterPersAdminNotification sync call returned output error code :");
                                          DLT_INT(outErrorCode));
         }
      }while((true == bIsRetryRequired) && (++uRetryCounter <= 1)); /* Perform a single retry in case of operation timed out */
   }


   /* Error handling */
   if(PERS_COM_SUCCESS != sRetVal)
   {
      if((false == bAlreadyInit) && (true == g_bDBusConnInit))
      {
         /* De-initialize the PCL DBus connection - ignore any error */
         persIpcDeinitPCL_DBus_high();

         /* Issue with g_main_loop_run - it does not always return after the call to g_main_loop_quit
          * The thread is not waited anymore, in order to avoid a hang.
          */
         /* Wait for persIpcPCLLoopThread */
         /* pthread_join(g_hMainLoopThread, NIL); */

         /* Release PCL main loop context */
         /*
         g_main_context_unref(g_pPCLDBusMainContext);
         g_pPCLDBusMainContext = NIL;
         */
      }
   }
   else
   {
      uint32_t u32StrSizeInBytes = (strlen(appName) + 1) * sizeof(*g_pAppName);

         /* Retain the data needed for reconnect */

         if(NIL != g_pAppName)
      {
         free(g_pAppName);
         g_pAppName = NIL;
      }

      g_pAppName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == g_pAppName)
      {
          DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING("Failed to allocate memory for application name."));
          /* ignore error - handled where g_pAppName is used */
      }
      else
      {
         snprintf(g_pAppName, u32StrSizeInBytes, "%s", appName);
      }

      g_uPCLRegFlags      = flags;
      g_uPCLRegTimeout    = timeout;
      g_bRegToPAS         = true;
   }

   return sRetVal;
}


/**
 * \brief Initialize PCL IPC DBus component
 *
 * \note : An additional thread is created for communication purposes.
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t persIpcInitPCL_DBus_high(void)
{

   sint_t         sRetVal          = PERS_COM_SUCCESS;
   bool_t         bSyncObjInit     = false;
   bool_t         bThreadStarted   = false;

   if(true == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("PCL DBus connection already initialized."));
      sRetVal = PERS_COM_FAILURE;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Init main loop thread cond */
      sRetVal = initCondMonotonic(&g_MainLoopThreadFlagCV);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to init the PCL main loop thread cond. Error :");
                                          DLT_INT(sRetVal));
      }
      else
      {
         /* Init context invoke response cond */
         sRetVal = initCondMonotonic(&g_ContextInvokeRespFlagCV);
         if(PERS_COM_SUCCESS != sRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                             DLT_STRING("Failed to init PCL async response cond. Error :");
                                             DLT_INT(sRetVal));
            sRetVal = PERS_COM_FAILURE;

            pthread_cond_destroy(&g_MainLoopThreadFlagCV);
         }
         else
         {
            /* Released in PCL main loop thread in case the thread is created */
            bSyncObjInit = true;
         }
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(OS_SUCCESS_CODE != pthread_create(&g_hMainLoopThread, NIL, persIpcPCLLoopThread, NIL))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to create PCL DBus thread."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bThreadStarted = true;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Wait for DBus connection */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock main loop thread mutex."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         while (NOTIF_FLAG_SET != (NOTIF_FLAG_SET & g_MainLoopThreadFlag))
         {
            pthread_cond_wait (&g_MainLoopThreadFlagCV, &g_MainLoopThreadFlagMtx);
         }
         g_MainLoopThreadFlag = NOTIF_FLAG_CLEAR;
         pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
      }
   }

   /* Check DBus connection status */
   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("PCL DBus connection setup failed."));
      /* change to error code in case of success */
      if(PERS_COM_SUCCESS == sRetVal)
      {
         sRetVal = PERS_COM_FAILURE;
      }
   }

   /* Error handling */
   if(PERS_COM_SUCCESS != sRetVal)
   {
      if(true == g_bDBusConnInit)
      {
         /* De-initialize the PCL DBus connection - ignore any error */
         persIpcDeinitPCL_DBus_high();
      }

      if(true == bThreadStarted)
      {
         /* Issue with g_main_loop_run - it does not always return after the call to g_main_loop_quit
          * The thread is not waited anymore, in order to avoid a hang.
          */
         /* Wait for persIpcPCLLoopThread */
         /* pthread_join(g_hMainLoopThread, NIL); */

         /* Release PCL main loop context */
         /*
         g_main_context_unref(g_pPCLDBusMainContext);
         g_pPCLDBusMainContext = NIL;
         */
      }
      else
      {
         if(true == bSyncObjInit)
         {
            pthread_cond_destroy(&g_ContextInvokeRespFlagCV);
            pthread_cond_destroy(&g_MainLoopThreadFlagCV);
         }
      }
   }

   return sRetVal;
}


/**
 * \brief De-initialize PCL IPC DBus component
 *
 * \note : The PCL GLib main loop is stopped
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
static sint_t       persIpcDeinitPCL_DBus_high(void)
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("PCL DBus connection not initialized."));
      iRetVal = PERS_COM_FAILURE;
   }
   else
   {
      if(NIL != g_pMainLoop)
      {
         /* Quit DBus main loop */
         g_main_loop_quit(g_pMainLoop);

         /* The g_main_loop_quit call does not always trigger g_main_loop_run to return -> use g_main_context_wakeup */
         g_main_context_wakeup(g_pMainContext);
      }
   }

   return iRetVal;
}


/**
 * \brief Un-Register PCL client application from PAS over DBus
 * \note : The additional thread created for communication purposes is stopped.
 *
 * \param flags                      [in] supported notification flags
 *
 * \return 0 for success, negative value for error (\ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t       persIpcUnRegisterFromPAS_DBus_high(   uint_t       flags)
{
   sint_t         sRetVal           = PERS_COM_SUCCESS;
   bool_t         bQuitLoop         = true;
   const gchar   *gUniqueName       = NIL;

   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("PCL DBus connection not initialized."));
      sRetVal    = PERS_COM_FAILURE;
      bQuitLoop    = false;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(NIL == g_pPersAdminProxy)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus PersAdmin proxy not available."));
         sRetVal = PERS_COM_FAILURE;
         bQuitLoop    = false;
      }
   }

   /* Get unique DBus name */
   if(PERS_COM_SUCCESS == sRetVal)
   {
      gUniqueName = g_dbus_connection_get_unique_name(g_pDBusConnection);
      if(NIL == gUniqueName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to obtain the unique DBus name."));
         sRetVal = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      gboolean    gbRetVal      = false;
      GError     *pError        = NIL;
      gint        outErrorCode;

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR);
                                    DLT_STRING("DBus UnRegisterPersAdminNotification sync called."));

      /* Synchronous call to "UnRegisterPersAdminNotification" */
      gbRetVal = oip_persistence_admin_call_un_register_pers_admin_notification_sync(  (OipPersistenceAdmin *)g_pPersAdminProxy,
                                                                  gUniqueName,
                                                                  PERS_IPC_DBUS_CONSUMER_OBJ_PATH,
                                                                  (gint)flags,
                                                                  &outErrorCode,
                                                                  NIL,
                                                                  &pError);
      if(false == gbRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus UnRegisterPersAdminNotification sync call failed with DBus error :");
                                       DLT_STRING(pError->message));
         g_error_free(pError);
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         sRetVal = outErrorCode;

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus UnRegisterPersAdminNotification sync call returned output error code :");
                                       DLT_INT(outErrorCode));
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Should not try to reconnect after unregister */
      g_bRegToPAS   = false;

      if(NIL != g_pAppName)
         {
            free(g_pAppName);
           g_pAppName = NIL;
         }
   }

   if(true == g_notifListSupport.bNotifListShmInit)
   {
      persIpcDeInitNotificationList();

      g_notifListSupport.bNotifListShmInit = false;
   }

   if(true == bQuitLoop)
   {
      /* De-initialize the PCL DBus connection - ignore any error */
      persIpcDeinitPCL_DBus_high();

      /* Issue with g_main_loop_run - it does not always return after the call to g_main_loop_quit
       * The thread is not waited anymore, in order to avoid a hang.
       */
      /* Wait for persIpcPCLLoopThread */
      /* pthread_join(g_hMainLoopThread, NIL); */

      /* Release PCL main loop context */
      /*
         g_main_context_unref(g_pPCLDBusMainContext);
         g_pPCLDBusMainContext = NIL;
      */

      /* ignore the error code in this situation */
      sRetVal = PERS_COM_SUCCESS;
   }

   return sRetVal;
}


/**
 * \brief Send 'request processed' confirmation to PAS over DBus
 * \note : Send confirmation to PAS that the request specified by requestId has been processed.
 *          The status parameter should reflect this request and could also return an error.
 *
 * \param requestID                   [in] the ID of the processed request
 * \param status                   [in] the status of the request processed by PCL
 *                                           - In case of success: bitfield using any of the following flags, depending on the request : ::PERSISTENCE_STATUS_LOCKED.
 *                                           - In case of error: the sum of ::PERSISTENCE_STATUS_ERROR and an error code \ref PERS_COM_IPC_DEFINES_ERROR is returned.
 *
 * \return 0 for success, negative value for error (see \ref PERS_COM_ERROR_CODES_DEFINES)
 */
sint_t       persIpcSendConfirmationToPAS_DBus_high(   sint_t    requestID,
                                       uint_t    status)
{
   sint_t      sRetVal       = PERS_COM_SUCCESS;

   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("PCL DBus connection not initialized."));
      sRetVal = PERS_COM_FAILURE;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(NIL == g_pPersAdminProxy)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus PersAdmin proxy not available."));
         sRetVal = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      gboolean    gbRetVal      = false;
      GError     *pError        = NIL;
      gint        outErrorCode;

      /* Synchronous call to "PersistenceAdminRequestCompleted" */
      gbRetVal = oip_persistence_admin_call_persistence_admin_request_completed_sync(  (OipPersistenceAdmin *)g_pPersAdminProxy,
                                                                  (guint)requestID,
                                                                  (gint)status,
                                                                  &outErrorCode,
                                                                  NIL,
                                                                  &pError);
      if(false == gbRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus PersistenceAdminRequestCompleted sync call failed with DBus error :");
                                       DLT_STRING(pError->message));
         g_error_free(pError);
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         sRetVal = outErrorCode;

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus PersistenceAdminRequestCompleted sync call returned output error code :");
                                       DLT_INT(outErrorCode));
      }

   }

   return sRetVal;
}


/**
 * \brief Connection to DBus callback
 *
 * \note  The function is called when a connection to the D-Bus could be established.
 *         According to the documentation the objects should be exported here.
 *
 * \param connection                [in] Connection, which was Acquired
 * \param name                      [in] Bus name
 * \param user_data                   [in] Optionally user data
 *
 * \return void
 */
static void OnBusAcquired_cb(   GDBusConnection *connection,
                        const gchar     *name,
                        gpointer         user_data)
{
   bool_t   bRetVal;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                 DLT_STRING("Successfully connected to DBus"));

   /* Store the connection. */
   g_pDBusConnection = connection;

   /* Export the org.genivi.persistence.admin interface over DBus */
   bRetVal = persIpcExportPersistenceAdminIF(connection);
   if(false == bRetVal)
   {

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to export object for org.genivi.persistence.admin"));

        g_main_loop_quit(g_pMainLoop);
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                    DLT_STRING("Successfully exported object for org.genivi.persistence.admin"));
   }

   if(true == bRetVal)
   {
      /* Export the org.genivi.NodeStateManager.LifeCycleConsumer interface over DBus */
      bRetVal = persIpcExportNSMConsumerIF(connection);
      if(false == bRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export object for org.genivi.NodeStateManager.LifeCycleConsumer"));
         g_main_loop_quit(g_pMainLoop);
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully exported object for org.genivi.NodeStateManager.LifeCycleConsumer"));
      }
   }

}


/**
 * \brief    DBus name obtained callback
 *
 * \note    The function is called when the "bus name" could be acquired on the D-Bus.
 * 
 * \param connection                [in] Connection over which the bus name was acquired
 * \param name                      [in] Acquired bus name
 * \param user_data                   [in] Optionally user data
 *
 * \return void
 */
static void OnNameAcquired_cb(   GDBusConnection *connection,
                          const gchar     *name,
                          gpointer         user_data)
{
   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                 DLT_STRING("Successfully obtained D-Bus name:");
                                 DLT_STRING(name));

   /* DBus connection initialized */
   g_bDBusConnInit = true;

   /* Notify that the DBus connection is ready */
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock main loop mutex."));
   }
   else
   {
      g_MainLoopThreadFlag = NOTIF_FLAG_SET;
      pthread_cond_signal (&g_MainLoopThreadFlagCV);
      pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
   }
}


/**
 * \brief    DBus name lost callback
 *
 * \note    The function is called if either no connection to D-Bus could be established or
 *          the bus name could not be acquired.
 * 
 * \param connection                [in] Connection. If it is NIL, no D-Bus connection could be established.
 *                                  Otherwise the bus name was lost.
 * \param name                      [in] Bus name
 * \param user_data                   [in] Optionally user data
 *
 * \return void
 */
static void OnNameLost_cb(   GDBusConnection *connection,
                     const gchar     *name,
                     gpointer         user_data )
{
   if(NIL == connection)
   {
      /* Error: the connection could not be established. */
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to establish D-Bus connection."));
   }
   else
   {
      /* Error: connection established, but name not obtained. This might be a second instance of the application */
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to obtain / Lost D-Bus name :");
                                    DLT_STRING(name));
   }

   /* DBus connection lost */
   g_bDBusConnInit = false;

   /* In both cases leave the main loop. */
   g_main_loop_quit(g_pMainLoop);

   /* Notify the DBus connection is not ready */
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock main loop mutex."));
   }
   else
   {
      g_MainLoopThreadFlag = NOTIF_FLAG_SET;
      pthread_cond_signal (&g_MainLoopThreadFlagCV);
      pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
   }
}

/**
 * \brief    RegisterPersAdminNotification DBus method callback
 *
 * \note    Handler for RegisterPersAdminNotification.
 *          Signature based on generated code.
 */
static gboolean   OnHandleRegisterPersAdminNotification (   OipPersistenceAdmin        *object,
                                                            GDBusMethodInvocation      *invocation,
                                                            const gchar                *arg_BusName,
                                                            const gchar                *arg_ObjName,
                                                            const gchar                *arg_AppName,
                                                            gint                       arg_NotificationFlag,
                                                            guint                      arg_TimeoutMs)
{
   sint_t               sRetVal          = PERS_COM_SUCCESS;
   sint_t               sFctRetVal;
   uint32_t             clientId         = 0;
   bool_t               bContinue        = true;

   if((NIL == arg_BusName) || (NIL == arg_ObjName) || (NIL == arg_AppName))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Invalid parameter in RegisterPersAdminNotification handler."));
      sRetVal = PERS_COM_ERR_INVALID_PARAM;
      bContinue = false;
   }

   if(true == bContinue)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                       DLT_STRING("RegisterPersAdminNotification called for BusName :");
                                       DLT_STRING(arg_BusName);
                                       DLT_STRING("ObjName :");
                                       DLT_STRING(arg_ObjName);
                                       DLT_STRING("AppName :");
                                       DLT_STRING(arg_AppName);
                                       DLT_STRING("with params : NotificationFlag=");
                                       DLT_INT(arg_NotificationFlag);
                                       DLT_STRING(" TimeoutMs=");
                                       DLT_INT(arg_TimeoutMs));

      /* Check if the client is already registered */
      sFctRetVal = persIpcGetIdForAppName( (const pstr_t)arg_AppName, &clientId );
      if(PERS_COM_SUCCESS == sFctRetVal)
      {
         /* TO DO : handle the update of the client registration flags in this case */

         /* Update DBus info for clientId*/
         sFctRetVal = persIpcUpdateDBusInfo( clientId, (const pstr_t)arg_BusName, (const pstr_t)arg_ObjName);
         if(PERS_COM_SUCCESS != sFctRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING("Failed to update DBus info. Error code:"); DLT_INT(sFctRetVal));
            sRetVal = sFctRetVal;
         }

         /* do not return an error if DBus info updated. The status is "already done" */
         bContinue = false;
      }
   }

   if(true == bContinue)
   {
      /* Add the DBus client to the list */
      sRetVal = persIpcAddDBusClient(  (const pstr_t)arg_BusName, (const pstr_t)arg_ObjName, (const pstr_t)arg_AppName, &clientId);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR); DLT_STRING("Failed to add the DBus client to the list. Error :"); DLT_INT(sRetVal));
         bContinue = false;
      }
   }

   if(true == bContinue)
   {
      /* Forward the call to the PAS callback */
      sRetVal = g_pPersIpcPASInfo.pRegCB( arg_AppName,
                                          clientId,            /* clientId is the array index */
                                          arg_NotificationFlag,
                                          arg_TimeoutMs);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR); DLT_STRING("RegisterPersAdminNotification client callback failed with error code :"); DLT_INT(sRetVal));

         /*
          * remove the registered client if the PAS callback returned an error,
          * and forward the error to the PCL client
          */
         persIpcRemoveDBusClient(clientId);
      }
   }

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR); DLT_STRING("Call RegisterPersAdminNotification complete."));

   oip_persistence_admin_complete_register_pers_admin_notification(   object,
                                                      invocation,
                                                      (gint)sRetVal);

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR); DLT_STRING("Called RegisterPersAdminNotification complete."));

   return(TRUE);
}


/**
 * \brief    UnregisterPersAdminNotification DBus method callback
 *
 * \note    Handler for UnregisterPersAdminNotification.
 *          Signature based on generated code.
 */
static gboolean OnHandleUnregisterPersAdminNotification( OipPersistenceAdmin     *object,
                                                         GDBusMethodInvocation   *invocation,
                                                         const gchar             *arg_BusName,
                                                         const gchar             *arg_ObjName,
                                                         gint                    arg_NotificationFlag)
{
   sint_t                  sRetVal        = PERS_COM_SUCCESS;
   sint_t                  sFctRetVal;
   uint32_t                clientId;
   bool_t                  bContinue      = true;

   if((NIL == arg_BusName) || (NIL == arg_ObjName))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Invalid parameter in UnregisterPersAdminNotification handler."));
      sRetVal = PERS_COM_ERR_INVALID_PARAM;
      bContinue = false;
   }

   if(true == bContinue)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                       DLT_STRING("UnregisterPersAdminNotification called for BusName :");
                                       DLT_STRING(arg_BusName);
                                       DLT_STRING("and ObjName :");
                                       DLT_STRING(arg_ObjName);
                                       DLT_STRING("with params : NotificationFlag=");
                                       DLT_INT(arg_NotificationFlag));

      /* Check if client is registered */
      sFctRetVal = persIpcGetIdForDBusInfo(  (pstr_t)arg_BusName,
                                             (pstr_t)arg_ObjName,
                                             &clientId);
      if(PERS_COM_SUCCESS != sFctRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,       DLT_STRING(LT_HDR);
                                             DLT_STRING("DBus client not registered. BusName :");
                                             DLT_STRING(arg_BusName);
                                             DLT_STRING(" and ObjName :");
                                             DLT_STRING(arg_ObjName));
         sRetVal = PERS_COM_ERR_NOT_FOUND;
         bContinue = false;
      }
   }

   if(true == bContinue)
   {
      /* Forward the call to the PAS callback */
      sRetVal = g_pPersIpcPASInfo.pUnRegCB(   clientId,            /* clientId is the array index */
                                    arg_NotificationFlag);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("UnregisterPersAdminNotification client callback failed with error code :");
                                          DLT_INT(sRetVal));
      }
      else
      {
         /* remove the registered client if the PAS callback returned success */
         persIpcRemoveDBusClient(clientId);
      }
   }

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                          DLT_STRING("Call UnregisterPersAdminNotification complete."));

   oip_persistence_admin_complete_un_register_pers_admin_notification(   object,
                                                      invocation,
                                                      (gint)sRetVal);

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                          DLT_STRING("Called UnregisterPersAdminNotification complete."));

   return(TRUE);
}


/**
 * \brief    PersAdminRequestCompleted DBus method callback
 *
 * \note    Handler for PersistenceAdminRequestCompleted.
 *          Signature based on generated code.
 */
static gboolean  OnHandlePersAdminRequestCompleted(   OipPersistenceAdmin     *  object,
                                                      GDBusMethodInvocation   *  invocation,
                                                      guint                      arg_RequestId,
                                                      gint                       arg_StatusFlag)
{
   sint_t               sRetVal              = PERS_COM_SUCCESS;
   sint_t               sFctRetVal;
   const gchar *        senderBusName        = NIL;
   uint32_t             clientId;


   /* Get the sender BusName */
   senderBusName = g_dbus_method_invocation_get_sender(invocation);
   if(NIL == senderBusName)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("g_dbus_method_invocation_get_sender call failed."));
      sRetVal    = PERS_COM_FAILURE;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                       DLT_STRING("PersistenceAdminRequestCompleted called by ");
                                       DLT_STRING(senderBusName);
                                       DLT_STRING("with params : RequestId=");
                                       DLT_UINT32(arg_RequestId);
                                       DLT_STRING("and StatusFlag=");
                                       DLT_INT(arg_StatusFlag));

      sFctRetVal = persIpcGetIdForDBusInfo(  (pstr_t)senderBusName,
                                             NIL,
                                             &clientId);
      if(PERS_COM_SUCCESS != sFctRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus client not registered. BusName :");
                                       DLT_STRING(senderBusName));
         sRetVal = PERS_COM_ERR_NOT_FOUND;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Forward the call to the PAS callback */
      sRetVal = g_pPersIpcPASInfo.pReqCompleteCB(    clientId,
                                       arg_RequestId,
                                       arg_StatusFlag);
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("PersistenceAdminRequestCompleted client callback failed with error code :");
                                       DLT_INT(sRetVal));
      }
   }

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Call PersistenceAdminRequestCompleted complete."));

   oip_persistence_admin_complete_persistence_admin_request_completed(   object,
                                                      invocation,
                                                      (gint)sRetVal);

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Called PersistenceAdminRequestCompleted complete."));

   return (TRUE);
}


static void       persIpcPersAdminRequestCB (   GObject      *source_object,
                                              GAsyncResult *res,
                                              gpointer      user_data)
{
   sint_t                        iRetVal                = PERS_COM_SUCCESS;
   gint32                        outErrorCode;
   GError                       *gError                 = NIL;
   persIpcDBusPASReqCtx_s       *pIpcDBusPASReqCtx      = NIL;
   bool_t                        bLockedClientListMtx   = false;


   if(NIL == user_data)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Invalid parameter received in PersAdminRequestCB."));
      iRetVal = PERS_COM_ERR_INVALID_PARAM;
   }
   else
   {
      pIpcDBusPASReqCtx = (persIpcDBusPASReqCtx_s   *)user_data;
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Acquire mutex on array of DBus client info */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock DBus client info list mutex."));
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bLockedClientListMtx = true;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Check if the clientID is still valid */
      if((pIpcDBusPASReqCtx->clientID >= g_persIpcDBusClientInfoArraySize) || (NIL == g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Invalid client received :");
                                          DLT_INT(pIpcDBusPASReqCtx->clientID));
         iRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      /* Check if the requestID is still valid */
      if(pIpcDBusPASReqCtx->requestID != g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]->requestID)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Invalid request received :");
                                          DLT_INT(pIpcDBusPASReqCtx->requestID));
         iRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(NIL != g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]->pIpcDBusPCLProxy)
      {
         /* Get result for "PersistenceAdminRequest" */
         gboolean    gbRetVal = oip_persistence_adminconsumer_call_persistence_admin_request_finish(   (OipPersistenceAdminconsumer *)g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]->pIpcDBusPCLProxy,
                                                                              &outErrorCode,
                                                                              res,
                                                                              &gError );
         if(false == gbRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,   DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus PersistenceAdminRequest call failed with DBus error :");
                                          DLT_STRING(gError->message));
            g_error_free(gError);
            /* consider that PCL client is not available on DBus */
            iRetVal = PERS_COM_IPC_ERR_PCL_NOT_AVAILABLE;
         }
         else
         {
            iRetVal = outErrorCode;

            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                                      DLT_STRING("Notified client. DBus PersistenceAdminRequest call for application: ");
                                                      DLT_STRING(g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]->appName);
                                                      DLT_STRING(" returned output error code : ");
                                                      DLT_INT(outErrorCode));

            /* With the current implementation from PAS a confirmation is expected only in case of PERSISTENCE_MODE_LOCK request */
            /* If PERS_COM_ERR_RESPONSE_PENDING is received from PCL then PersAdminRequestCompleted is expected to be called by PCL */
            if((PERSISTENCE_MODE_LOCK == pIpcDBusPASReqCtx->request) && (PERS_COM_ERR_RESPONSE_PENDING != iRetVal))
            {
               gint32 StatusFlag;

               if(PERS_COM_SUCCESS == iRetVal)
               {
                  StatusFlag = PERSISTENCE_STATUS_LOCKED;
               }
               else
               {
                  /* PERS_COM_FAILURE */
                  StatusFlag = PERSISTENCE_STATUS_ERROR;
               }

               /* Forward the call to the PAS callback */
               iRetVal = g_pPersIpcPASInfo.pReqCompleteCB( pIpcDBusPASReqCtx->clientID,
                                                           pIpcDBusPASReqCtx->requestID,
                                                           StatusFlag);
               if(PERS_COM_SUCCESS != iRetVal)
               {
                  DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR);
                                                           DLT_STRING("PersistenceAdminRequestCompleted client callback failed with error code :");
                                                           DLT_INT(iRetVal));
               }
            }
         }

         g_persIpcDBusClientInfoArray[pIpcDBusPASReqCtx->clientID]->bRequestInProgress = false;
      }
   }

   if(true == bLockedClientListMtx)
   {
      /* Release array mutex */
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   /* Release the async request context */
   if(NIL != pIpcDBusPASReqCtx)
   {
      free(pIpcDBusPASReqCtx);
   }
}


/**
 * \brief    PersAdminRequest DBus method callback, from IF org.genivi.persistence.adminconsumer
 *
 * \note    Handler for PersistenceAdminRequest.
 *          Signature based on generated code.
 */
static gboolean  OnHandlePersAdminRequest ( OipPersistenceAdminconsumer    *object,
                                 GDBusMethodInvocation          *invocation,
                                 gint                      arg_Request,
                                 gint                      arg_RequestId)
{
   sint_t               sRetVal             = PERS_COM_SUCCESS;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING(LT_HDR);
                                    DLT_STRING("PersistenceAdminRequest called with params : RequestId=");
                                    DLT_UINT(arg_RequestId);
                                    DLT_STRING("and Request=");
                                    DLT_INT(arg_Request));

   /* Forward the call to the PCL callback */
   sRetVal = g_pPersIpcPCLInfo.pReqCB(   arg_RequestId,
                              arg_Request );
   if((PERS_COM_SUCCESS != sRetVal) && (PERS_COM_ERR_RESPONSE_PENDING != sRetVal))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("PersistenceAdminRequest client callback failed with error code :");
                                    DLT_INT(sRetVal));
   }

   oip_persistence_adminconsumer_complete_persistence_admin_request(   object,
                                                      invocation,
                                                      (gint)sRetVal);

   return (TRUE);
}


/**
 * \brief    ServiceRestart DBus signal callback, from IF org.genivi.persistence.admin
 *
 * \note    Handler for ServiceRestart.
 *          Signature based on generated code.
 */
static void      OnHandleServiceRestart   (   OipPersistenceAdmin *object )
{
   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                 DLT_STRING("PAS start notification received..."));

   /* Check if the PCL was already registered to PAS */
   if(true == g_bRegToPAS)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                    DLT_STRING("Trying to register again to PAS..."));

      /* Reconnect to PAS on a separate thread  */
      if(0 != g_hReconnectThread)
      {
         /* Wait for any started thread */
         pthread_join(g_hReconnectThread, NIL);
         g_hReconnectThread = 0;
      }

      if(OS_SUCCESS_CODE != pthread_create(&g_hReconnectThread, NIL, &persIpcPCLReconnectThread, NIL))
      {

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to create reconnect thread."));
      }
   }
}


/**
 * \brief    PersistenceResChange DBus signal callback, from IF org.genivi.persistence.pcl
 *
 * \note    Handler for PersistenceResChange signal.
 *          Signature based on GDBus API.
 */
static void    OnHandlePersistenceResChange (   GDBusConnection *connection,
                                    const gchar    *sender_name,
                                    const gchar    *object_path,
                                    const gchar    *interface_name,
                                    const gchar    *signal_name,
                                    GVariant       *parameters,
                                    gpointer       user_data)
{
   static PersIpcPCLChangeNotif_s      sPCLChangeNotif;
   static guint                        arg_Status;
   static const gchar                 *arg_Key;
   static guint                        arg_LDBID;
   static guint                        arg_User;
   static guint                        arg_Seat;

   if(NIL != parameters)
   {
      /* Extract parameters */
      arg_Key = NIL;
      g_variant_get(    parameters, "(usuuu)",    &arg_Status, &arg_Key, &arg_LDBID, &arg_User, &arg_Seat);

      if(NIL == arg_Key)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Invalid parameter received in PersistenceResChange."));
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Application ");
                                       DLT_STRING(g_pAppName);
                                       DLT_STRING("received PersistenceResChange DBus notification :");
                                       DLT_STRING("keyNotifStatus ="); DLT_UINT(arg_Status);
                                       DLT_STRING("ldbid ="); DLT_UINT(arg_LDBID);
                                       DLT_STRING("resourceID ="); DLT_STRING(arg_Key);
                                       DLT_STRING("userNo ="); DLT_UINT(arg_User);
                                       DLT_STRING("seatNo ="); DLT_UINT(arg_Seat));

         sPCLChangeNotif.keyNotifStatus    = arg_Status;
         sPCLChangeNotif.ldbid         = arg_LDBID;
         sPCLChangeNotif.resourceID      = arg_Key;
         sPCLChangeNotif.userNo         = arg_User;
         sPCLChangeNotif.seatNo         = arg_Seat;

         /* Forward the call to the provided 'PersistenceResChange' callback */
         if(NIL != g_pPCLChangeNotifCB)
         {
            g_pPCLChangeNotifCB(&sPCLChangeNotif);
         }
         g_free((gchar*)arg_Key);
         arg_Key = NIL;
      }
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                   DLT_STRING("NULL parameter received in PersistenceResChange."));
   }
}

static sint_t      persIpcWaitContextInvokeResp(void)
{
   sint_t      iRetVal = PERS_COM_SUCCESS;

   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_ContextInvokeRespFlagMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock DBus async response mutex for wait."));
      iRetVal = PERS_COM_FAILURE;
   }
   else
   {

      while (NOTIF_FLAG_SET != (NOTIF_FLAG_SET & g_ContextInvokeRespFlag))
      {
         pthread_cond_wait ( &g_ContextInvokeRespFlagCV, &g_ContextInvokeRespFlagMtx);
      }

      if(NOTIF_FLAG_SET == (NOTIF_FLAG_SET & g_ContextInvokeRespFlag))
      {
         iRetVal = g_iContextInvokeRetVal;
      }
      else
      {
         iRetVal = PERS_COM_FAILURE;
      }

      g_ContextInvokeRespFlag = NOTIF_FLAG_CLEAR;
      pthread_mutex_unlock (&g_ContextInvokeRespFlagMtx);
   }

   return iRetVal;
}


static void         persIpcSetContextInvokeResp(sint_t      sResp)
{
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_ContextInvokeRespFlagMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock DBus async response flag mutex."));
   }
   else
   {
      g_iContextInvokeRetVal = sResp;

      g_ContextInvokeRespFlag = NOTIF_FLAG_SET;

     /* The manual states that pthread_cond_signal() function shall have no effect if there are no threads currently blocked on cond.*/
      pthread_cond_signal (&g_ContextInvokeRespFlagCV);
      pthread_mutex_unlock (&g_ContextInvokeRespFlagMtx);
   }
}


static void*   persIpcPCLReconnectThread(void *lpParam)
{
   sint_t                  sRetVal     = PERS_COM_SUCCESS;
   PersAdminPCLInitInfo_s  sInitInfo;

   prctl(PR_SET_NAME, "pcom_reconnect", 0, 0, 0);

   if(NIL != g_pAppName)
   {
      sInitInfo.pReqCB = g_pPersIpcPCLInfo.pReqCB;

      sRetVal = persIpcRegisterToPAS_DBus_high( &sInitInfo,
                                                g_pAppName,
                                                g_uPCLRegFlags,
                                                g_uPCLRegTimeout );
      if(PERS_COM_SUCCESS != sRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING(LT_HDR);
                                                   DLT_STRING("Failed to reconnect to PAS. Error :");
                                                   DLT_INT(sRetVal));
      }
   }

   /* not relevant */
   return NIL;
}


/**
 * \brief Function that exports the org.genivi.persistence.admin interface over DBus
 *
 * \param connection:  Connection over which the interface should be exported
 *
 * \return true if successful, false otherwise
 */
static bool_t      persIpcExportPersistenceAdminIF(GDBusConnection       *connection)
{
   GError    *pError     = NIL;
   bool_t     bRetVal    = true;

   /* Create object to offer on the DBus */
   g_pPersAdminSkeleton = (OipPersistenceAdminSkeleton*) oip_persistence_admin_skeleton_new();
   if(NIL == g_pPersAdminSkeleton)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to create PersistenceAdmin object."));
      bRetVal = false;
   }

   if(true == bRetVal)
   {
      /* Connect signal handler to RegisterPersAdminNotification */
      g_ulRegPersAdminNotifSignalHandlerID = g_signal_connect(g_pPersAdminSkeleton, "handle-register-pers-admin-notification", G_CALLBACK(&OnHandleRegisterPersAdminNotification), NIL);
      if(g_ulRegPersAdminNotifSignalHandlerID <= 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to connect signal handler for RegisterPersAdminNotification"));
         bRetVal = false;
      }
   }

   if(true == bRetVal)
   {
      /* Connect signal handler to UnregisterPersAdminNotification */
      g_ulUnRegPersAdminNotifSignalHandlerID = g_signal_connect(g_pPersAdminSkeleton, "handle-un-register-pers-admin-notification", G_CALLBACK(&OnHandleUnregisterPersAdminNotification), NIL);
      if(g_ulUnRegPersAdminNotifSignalHandlerID <= 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to connect signal handler for UnregisterPersAdminNotification"));
         bRetVal = false;
      }
   }

   if(true == bRetVal)
   {
      /* Connect signal handler to PersAdminRequestCompleted */
      g_ulPersAdminReqCompletedSignalHandlerID = g_signal_connect(g_pPersAdminSkeleton, "handle-persistence-admin-request-completed", G_CALLBACK(&OnHandlePersAdminRequestCompleted), NIL);
      if(g_ulPersAdminReqCompletedSignalHandlerID <= 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to connect signal handler for PersAdminRequestCompleted"));
         bRetVal = false;
      }
   }

   if(true == bRetVal)
   {
      /* Attach interfaces to the objects and export them */
      if(FALSE == g_dbus_interface_skeleton_export(G_DBUS_INTERFACE_SKELETON(g_pPersAdminSkeleton),
                                       connection,
                                       PERS_IPC_DBUS_PAS_OBJ_PATH,
                                       &pError))
      {
         /* Error: PersistenceAdmin interface could not be exported. */
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export PersistenceAdmin interface. Error :");
                                          DLT_STRING(pError->message));
         g_error_free(pError);
         bRetVal = false;
      }
   }

   if(false == bRetVal)
   {
      if(g_ulPersAdminReqCompletedSignalHandlerID > 0)
      {
         g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulPersAdminReqCompletedSignalHandlerID);
         g_ulPersAdminReqCompletedSignalHandlerID = 0;
      }

      if(g_ulUnRegPersAdminNotifSignalHandlerID > 0)
      {
         g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulUnRegPersAdminNotifSignalHandlerID);
         g_ulUnRegPersAdminNotifSignalHandlerID = 0;
      }

      if(g_ulRegPersAdminNotifSignalHandlerID > 0)
      {
         g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulRegPersAdminNotifSignalHandlerID);
         g_ulRegPersAdminNotifSignalHandlerID = 0;
      }

      if(NIL != g_pPersAdminSkeleton)
      {
         g_object_unref(g_pPersAdminSkeleton);
         g_pPersAdminSkeleton = NIL;
      }
   }

   return bRetVal;
}

static void         persIpcUnexportPersistenceAdminIF(void)
{
   if(NIL != g_pPersAdminSkeleton)
   {
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(g_pPersAdminSkeleton));
   }

   if(g_ulPersAdminReqCompletedSignalHandlerID > 0)
   {
      g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulPersAdminReqCompletedSignalHandlerID);
      g_ulPersAdminReqCompletedSignalHandlerID = 0;
   }

   if(g_ulUnRegPersAdminNotifSignalHandlerID > 0)
   {
      g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulUnRegPersAdminNotifSignalHandlerID);
      g_ulUnRegPersAdminNotifSignalHandlerID = 0;
   }

   if(g_ulRegPersAdminNotifSignalHandlerID > 0)
   {
      g_signal_handler_disconnect (g_pPersAdminSkeleton, g_ulRegPersAdminNotifSignalHandlerID);
      g_ulRegPersAdminNotifSignalHandlerID = 0;
   }

   if(NIL != g_pPersAdminSkeleton)
   {
      g_object_unref(g_pPersAdminSkeleton);
      g_pPersAdminSkeleton = NIL;
   }
}


/**
 * \brief Function that exports the org.genivi.persistence.adminconsumer interface over DBus
 *
 * \param connection:  Connection over which the interface should be exported
 *
 * \return true if successful, false otherwise
 */
static bool_t      persIpcExportPersistenceAdminConsumerIF(GDBusConnection       *connection)
{
   GError  *pError    = NIL;
   bool_t   bRetVal   = true;

   /* Create object to offer on the DBus */
   g_pPersAdminConsumerSkeleton = (OipPersistenceAdminconsumerSkeleton*)oip_persistence_adminconsumer_skeleton_new();
   if(NIL == g_pPersAdminConsumerSkeleton)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to create PersistenceAdminconsumer skeleton."));
      bRetVal = false;
   }

   if(true == bRetVal)
   {
      g_ulPersAdminRequestSignalHandlerID = g_signal_connect(g_pPersAdminConsumerSkeleton, "handle-persistence-admin-request", G_CALLBACK(&OnHandlePersAdminRequest), NIL);
      if(g_ulPersAdminRequestSignalHandlerID <= 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to connect signal handler for PersAdminRequest."));
         bRetVal = false;
      }
   }

   if(true == bRetVal)
   {
      /* Attach interfaces to the objects and export them */
      if(FALSE == g_dbus_interface_skeleton_export(   G_DBUS_INTERFACE_SKELETON(g_pPersAdminConsumerSkeleton),
                                          connection,
                                          PERS_IPC_DBUS_CONSUMER_OBJ_PATH,
                                          &pError))
      {
         /* Error: PersistenceAdminConsumer interface could not be exported. */
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export PersistenceAdminconsumer interface. Error :");
                                          DLT_STRING(pError->message));
         g_error_free(pError);
         bRetVal = false;
      }
   }

   if(false == bRetVal)
   {
      if(g_ulPersAdminRequestSignalHandlerID > 0)
      {
         g_signal_handler_disconnect(g_pPersAdminConsumerSkeleton, g_ulPersAdminRequestSignalHandlerID);
      }

      if(NIL != g_pPersAdminConsumerSkeleton)
      {
         g_object_unref(g_pPersAdminConsumerSkeleton);
         g_pPersAdminConsumerSkeleton = NIL;
      }
   }

   return bRetVal;
}


/**
 * \brief    Unexport org.genivi.persistence.adminconsumer interface
 *
 * \return    void
 */
static void         persIpcUnexportPersistenceAdminConsumerIF(void)
{
   if(NIL != g_pPersAdminConsumerSkeleton)
   {
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(g_pPersAdminConsumerSkeleton));
   }

   if(g_ulPersAdminRequestSignalHandlerID > 0)
   {
      g_signal_handler_disconnect (g_pPersAdminConsumerSkeleton, g_ulPersAdminRequestSignalHandlerID);
      g_ulPersAdminReqCompletedSignalHandlerID = 0;
   }
   if(NIL != g_pPersAdminConsumerSkeleton)
   {
      g_object_unref(g_pPersAdminConsumerSkeleton);
      g_pPersAdminConsumerSkeleton = NIL;
   }
}


/**
 * \brief    Export org.genivi.persistence.pcl interface
 *
 * \param   connection   PCL DBus connection
 *
 * \return    true for success, false otherwise
 */
static bool_t      persIpcExportPersistencePclIF(GDBusConnection    *connection)
{
   GError  *pError    = NIL;
   bool_t   bRetVal  = true;

   /* Create object to offer on the DBus */
   g_pPersPclSkeleton = (OipPersistencePclSkeleton*)oip_persistence_pcl_skeleton_new();
   if(NIL == g_pPersPclSkeleton)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to create PersistencePcl skeleton."));
      bRetVal = false;
   }

   if(true == bRetVal)
   {
      /* Attach interfaces to the objects and export them */
      if(FALSE == g_dbus_interface_skeleton_export(   G_DBUS_INTERFACE_SKELETON(g_pPersPclSkeleton),
                                          connection,
                                          PERS_IPC_DBUS_PCL_OBJ_PATH,
                                          &pError))
      {
         /* Error: org.genivi.persistence.pcl interface could not be exported. */
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export PersistencePcl interface. Error :");
                                          DLT_STRING(pError->message));
         g_error_free(pError);
         g_object_unref(g_pPersPclSkeleton);
         g_pPersPclSkeleton = NIL;
         bRetVal = false;
      }
   }

   return bRetVal;
}


/**
 * \brief    Unexport org.genivi.persistence.pcl interface
 *
 * \return    void
 */
static void         persIpcUnexportPersistencePclIF(void)
{
   if(NIL != g_pPersPclSkeleton)
   {
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(g_pPersPclSkeleton));
   }

   if(NIL != g_pPersPclSkeleton)
   {
      g_object_unref(g_pPersPclSkeleton);
      g_pPersPclSkeleton = NIL;
   }
}


/* PAS DBus loop thread */
static void*   persIpcPASLoopThread(void *lpParam)
{
   uint32_t       u32ConnectionId   = 0;
   bool_t         bContinue         = true;

   prctl(PR_SET_NAME, "pcom_pas_loop", 0, 0, 0);

   /* Initialize glib */
   #if !GLIB_CHECK_VERSION(2,35,0)
   g_type_init();         /* deprecated. Since GLib 2.36, the type system is initialized automatically and this function does nothing.*/
   #endif

   /* Create the PAS main context */
   g_pMainContext = g_main_context_new();

   /* Set the thread-default context for the current thread */
   g_main_context_push_thread_default (g_pMainContext);

   /* Create the main loop */
   g_pMainLoop = g_main_loop_new(g_pMainContext, FALSE);
   if(NIL == g_pMainLoop)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to create DBus main loop."));

      /* Notify that the DBus connection is not ready */
      if(0 != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock mutex."));
      }
      else
      {
         g_MainLoopThreadFlag = NOTIF_FLAG_SET;
         pthread_cond_signal (&g_MainLoopThreadFlagCV);
         pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
      }
      bContinue = false;
   }

   if(true == bContinue)
   {

      /* Connect to the D-Bus. Obtain a bus name to offer PAS objects */
      u32ConnectionId = g_bus_own_name( PERS_IPC_DBUS_HIGH_BUS_TYPE
                              , PERS_IPC_DBUS_PAS_BUS_NAME
                              , G_BUS_NAME_OWNER_FLAGS_NONE
                              , &OnBusAcquired_cb
                              , &OnNameAcquired_cb
                              , &OnNameLost_cb
                              , NIL
                              , NIL);

      /* The main loop is only canceled if the Node is completely shut down or the D-Bus connection fails */
      g_main_loop_run(g_pMainLoop);

      /* If the main loop returned, clean up. Release bus name and main loop */
      g_bus_unown_name(u32ConnectionId);
      g_main_loop_unref(g_pMainLoop);
      g_pMainLoop = NIL;
   }

   /* Unexport NSMConsumer IF */
   persIpcUnexportNSMConsumerIF();

   /* Unexport PersistenceAdmin IF */
   persIpcUnexportPersistenceAdminIF();

   /* Release DBus client info */
   persIpcReleaseDBusClientInfo();

   pthread_mutex_destroy(&g_persIpcDBusClientInfoArrayMtx);

   /* Pop the thread-default context set */
   g_main_context_pop_thread_default(g_pMainContext);

   /* Release the sync objects */
   pthread_cond_destroy(&g_ContextInvokeRespFlagCV);
   pthread_cond_destroy(&g_MainLoopThreadFlagCV);

   return NIL;
}


/* PCL DBus loop thread */
static void*    persIpcPCLLoopThread(void *lpParam)
{
   GError    *pGError           = NIL;
   gchar     *pDBusAddress      = NIL;
   bool_t     bContinue         = true;

   prctl(PR_SET_NAME, "pcom_pcl_loop", 0, 0, 0);

   /* Initialize glib */
   #if !GLIB_CHECK_VERSION(2,35,0)
   g_type_init();         /* deprecated. Since GLib 2.36, the type system is initialized automatically and this function does nothing.*/
   #endif

   /* Create the PCL main context */
   g_pMainContext = g_main_context_new();

   /* Set the thread-default context for the current thread */
   g_main_context_push_thread_default (g_pMainContext);

   /* Connect to DBus */
   pDBusAddress = g_dbus_address_get_for_bus_sync (PERS_IPC_DBUS_HIGH_BUS_TYPE,
                                          NIL,
                                          &pGError);
   if(NIL == pDBusAddress)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to get bus address. Error :");
                                    DLT_STRING(pGError->message));
      g_error_free(pGError);
      bContinue = false;
   }

   if(true == bContinue)
   {
      /* Connect to D-Bus */
      g_pDBusConnection = g_dbus_connection_new_for_address_sync(      pDBusAddress,
                                                      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                                                      NIL,
                                                      NIL,
                                                      &pGError );
      if(NIL == g_pDBusConnection)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to obtain a DBus connection. Error :");
                                       DLT_STRING(pGError->message));
         g_error_free(pGError);
         bContinue = false;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully connected to D-Bus."));
      }
   }

   if(true == bContinue)
   {
      /* Create the main loop */
      g_pMainLoop = g_main_loop_new(g_pMainContext, FALSE);
      if(NIL == g_pMainLoop)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to create PCL DBus main loop."));
         bContinue = false;
      }
   }

   if(true == bContinue)
   {
      /* Export the org.genivi.persistence.adminconsumer interface over DBus */
      if(false ==  persIpcExportPersistenceAdminConsumerIF(g_pDBusConnection))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export object for org.genivi.persistence.adminconsumer"));
         bContinue = false;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully exported object for org.genivi.persistence.adminconsumer"));
      }
   }

   if(true == bContinue)
   {
      /* Export the org.genivi.persistence.pcl interface over DBus */
      if(false == persIpcExportPersistencePclIF(g_pDBusConnection))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export object for org.genivi.persistence.pcl"));
         bContinue = false;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully exported object for org.genivi.persistence.pcl"));
      }
   }

   if(true == bContinue)
   {
      /* Export the org.genivi.NodeStateManager.LifeCycleConsumer interface over DBus */
      if(false == persIpcExportNSMConsumerIF(g_pDBusConnection))
      {

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to export object for org.genivi.NodeStateManager.LifeCycleConsumer"));
         bContinue = false;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR);
                                       DLT_STRING("Successfully exported object for org.genivi.NodeStateManager.LifeCycleConsumer"));
      }
   }

   if(true == bContinue)
   {
      /* DBus connection initialized */
      g_bDBusConnInit = true;
   }

   /* Notify that the DBus connection is ready (or not available) */
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_MainLoopThreadFlagMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock main loop mutex (thread)."));
   }
   else
   {
      g_MainLoopThreadFlag = NOTIF_FLAG_SET;
      pthread_cond_signal (&g_MainLoopThreadFlagCV);
      pthread_mutex_unlock (&g_MainLoopThreadFlagMtx);
   }

   if(true == bContinue)
   {
      g_main_loop_run(g_pMainLoop);

      g_bDBusConnInit = false;

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING("Exited from g_main_loop_run."));
   }

   if(NIL != g_pMainLoop)
   {
      g_main_loop_unref(g_pMainLoop);
      g_pMainLoop = NIL;
   }
   /* Unexport org.genivi.persistence.adminconsumer interface */
   persIpcUnexportPersistenceAdminConsumerIF();

   /* Unexport org.genivi.persistence.pcl interface */
   persIpcUnexportPersistencePclIF();

   /* Unexport org.genivi.NodeStateManager.LifeCycleConsumer interface */
   persIpcUnexportNSMConsumerIF();

   /* Disconnect signal handler for ServiceRestart */
   if(g_ulServiceRestartSignalHandlerID > 0)
   {
      g_signal_handler_disconnect(g_pPersAdminProxy, g_ulServiceRestartSignalHandlerID);
      g_ulServiceRestartSignalHandlerID = 0;
   }

   /* Release any created proxy object */
   if(NIL != g_pPersAdminProxy)
   {
      g_object_unref(g_pPersAdminProxy);
      g_pPersAdminProxy = NIL;
   }

   if(NIL != g_pDBusConnection)
   {
      g_object_unref(g_pDBusConnection);
   }

   if(NIL != pDBusAddress)
   {
      g_free(pDBusAddress);
   }

   /* Wait for any started reconnect thread */
   if(0 != g_hReconnectThread)
   {
      pthread_join(g_hReconnectThread, NIL);
      g_hReconnectThread = 0;
   }

   /* Pop the thread-default context set */
   g_main_context_pop_thread_default(g_pMainContext);

   /* Release the sync objects */
   pthread_cond_destroy(&g_ContextInvokeRespFlagCV);
   pthread_cond_destroy(&g_MainLoopThreadFlagCV);

   return NIL;
}


static sint_t     persIpcGetIdForDBusInfo(const pstr_t      busName,
                                          const pstr_t      objName,
                                          uint32_t       *  clientID)
{
   sint_t            sRetVal                 = PERS_COM_SUCCESS;
   uint32_t          clientIdx;
   bool_t            bClientListMtxLocked    = false;

   if((NIL == busName) || (NIL == clientID))
   {
      sRetVal = PERS_COM_ERR_INVALID_PARAM;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Acquire mutex on array of DBus client info */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock DBus client info list mutex."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bClientListMtxLocked = true;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      bool_t            bClientFound         = false;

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
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   return sRetVal;
}


static sint_t     persIpcGetIdForAppName( const pstr_t         appName,
                                          uint32_t          *  clientID)
{
   sint_t            sRetVal                 = PERS_COM_SUCCESS;
   uint32_t          clientIdx;
   bool_t            bClientListMtxLocked    = false;

   if((NIL == appName) || (NIL == clientID))
   {
      sRetVal = PERS_COM_ERR_INVALID_PARAM;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Acquire mutex on array of DBus client info */
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Failed to lock DBus client info list mutex."));
         sRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bClientListMtxLocked = true;
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Check if client is already registered (by application name) */
      for(clientIdx = 0; clientIdx < g_persIpcDBusClientInfoArraySize; ++clientIdx)
      {
         if(NIL != g_persIpcDBusClientInfoArray[clientIdx])
         {
            if(0 == strcmp(appName, g_persIpcDBusClientInfoArray[clientIdx]->appName))
            {
               break;
            }
         }
      }

      if(clientIdx < g_persIpcDBusClientInfoArraySize)
      {
         /* Application already registered - return client id */
         (*clientID) = clientIdx;

         DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,   DLT_STRING(LT_HDR);
                                                   DLT_STRING("Application");
                                                   DLT_STRING(appName);
                                                   DLT_STRING("already registered. Updating DBus info..."));


      }
      else
      {
         sRetVal = PERS_COM_ERR_NOT_FOUND;
      }
   }

   if(true == bClientListMtxLocked)
   {
      /* Release array mutex */
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   return sRetVal;
}

static sint_t     persIpcUpdateDBusInfo(  const uint32_t             clientID,
                                          const pstr_t               busName,
                                          const pstr_t               objName)
{
   sint_t            sRetVal                 = PERS_COM_SUCCESS;
   bool_t            bClientListMtxLocked    = false;
   uint32_t          u32StrSizeInBytes;

   /* Acquire mutex on array of DBus client info */
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Failed to lock DBus client info list mutex."));
      sRetVal = PERS_COM_FAILURE;
   }
   else
   {
      bClientListMtxLocked = true;
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      if(NIL == g_persIpcDBusClientInfoArray[clientID])
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Invalid client info for clientID ="); DLT_UINT(clientID));
         sRetVal = PERS_COM_ERR_NOT_FOUND;
      }
      else
      {
         if((NIL != g_persIpcDBusClientInfoArray[clientID]->busName) && (NIL != g_persIpcDBusClientInfoArray[clientID]->objName))
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                                      DLT_STRING("Updating bus name :");
                                                      DLT_STRING(g_persIpcDBusClientInfoArray[clientID]->busName);
                                                      DLT_STRING("->");
                                                      DLT_STRING(busName);
                                                      DLT_STRING(" object path :");
                                                      DLT_STRING(g_persIpcDBusClientInfoArray[clientID]->objName);
                                                      DLT_STRING("->");
                                                      DLT_STRING(objName));
         }
      }
   }

   if(PERS_COM_SUCCESS == sRetVal)
   {
      /* Update bus name */
      if(NIL != g_persIpcDBusClientInfoArray[clientID]->busName)
      {
         free(g_persIpcDBusClientInfoArray[clientID]->busName);
      }

      u32StrSizeInBytes = (strlen(busName) + 1) * sizeof(*busName);

      g_persIpcDBusClientInfoArray[clientID]->busName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == g_persIpcDBusClientInfoArray[clientID]->busName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info data (busName)."));
         sRetVal  = PERS_COM_ERR_MALLOC;
      }
      else
      {
         snprintf(g_persIpcDBusClientInfoArray[clientID]->busName, u32StrSizeInBytes, "%s", busName);
      }

      /* Update object path */
      if(NIL != g_persIpcDBusClientInfoArray[clientID]->objName)
      {
         free(g_persIpcDBusClientInfoArray[clientID]->objName);
      }

      u32StrSizeInBytes = (strlen(objName) + 1) * sizeof(*objName);

      g_persIpcDBusClientInfoArray[clientID]->objName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == g_persIpcDBusClientInfoArray[clientID]->objName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info data (objPath)."));
         sRetVal  = PERS_COM_ERR_MALLOC;
      }
      else
      {
         snprintf(g_persIpcDBusClientInfoArray[clientID]->objName, u32StrSizeInBytes, "%s", objName);
      }

      /* Destroy old proxy */
      if(NIL != g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy)
      {
         g_object_unref(g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy);
         g_persIpcDBusClientInfoArray[clientID]->pIpcDBusPCLProxy = NIL;
      }
   }

   if(true == bClientListMtxLocked)
   {
      /* Release array mutex */
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   return sRetVal;
}

static sint_t     persIpcAddDBusClient(const pstr_t      busName,
                                       const pstr_t      objName,
                                       const pstr_t      appName,
                                       puint32_t         pClientId)
{
   sint_t               sRetVal              = PERS_COM_SUCCESS;
   bool_t               bClientListMtxLocked = false;
   bool_t               bContinue            = true;
   bool_t               bFoundFreeSpot       = false;
   uint32_t             u32ClientIdx;
   uint32_t             u32StrSizeInBytes;

   persIpcDBusClientInfo_s    *pNewClientInfo               = NIL;

   /* Acquire mutex on array of DBus client info */
   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Failed to lock DBus client info list mutex."));
      sRetVal        = PERS_COM_FAILURE;
      bContinue    = false;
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
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Error reallocating DBus client list."));
            bContinue = false;
         }
      }
   }

   if(true == bContinue)
   {
      /* Add info for the new client */
      pNewClientInfo = (persIpcDBusClientInfo_s*)malloc(sizeof(*pNewClientInfo));
      if(NIL == pNewClientInfo)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info."));
         sRetVal     = PERS_COM_ERR_MALLOC;
         bContinue   = false;
      }
      else
      {
         memset(pNewClientInfo, 0 , sizeof(*pNewClientInfo));
      }
   }

   if(true == bContinue)
   {
      /* received busName should be a null terminated string */
      u32StrSizeInBytes = (strlen(busName) + 1) * sizeof(*(pNewClientInfo->busName));

      pNewClientInfo->busName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == pNewClientInfo->busName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info data (busName)."));
         sRetVal     = PERS_COM_ERR_MALLOC;
         bContinue   = false;
      }
      else
      {
         snprintf(pNewClientInfo->busName, u32StrSizeInBytes, "%s", busName);
      }
   }

   if(true == bContinue)
   {
      /* received objName should be a null terminated string */
      u32StrSizeInBytes = (strlen(objName) + 1) * sizeof(*(pNewClientInfo->objName));

      pNewClientInfo->objName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == pNewClientInfo->objName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info data (objName)."));
         sRetVal     = PERS_COM_ERR_MALLOC;
         bContinue   = false;
      }
      else
      {
         snprintf(pNewClientInfo->objName, u32StrSizeInBytes, "%s", objName);
      }
   }

   if(true == bContinue)
   {
      /* received appName should be a null terminated string */
      u32StrSizeInBytes = (strlen(appName) + 1) * sizeof(*(pNewClientInfo->appName));

      pNewClientInfo->appName = (pstr_t)malloc(u32StrSizeInBytes);
      if(NIL == pNewClientInfo->appName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Error allocating memory for client info data (appName)."));
         sRetVal     = PERS_COM_ERR_MALLOC;
         bContinue   = false;
      }
      else
      {
         snprintf(pNewClientInfo->appName, u32StrSizeInBytes, "%s", appName);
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

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                                DLT_STRING("ClientId :");
                                                DLT_UINT32(*pClientId);
                                                DLT_STRING("for BusName :");
                                                DLT_STRING(busName);
                                                DLT_STRING("ObjName :");
                                                DLT_STRING(objName);
                                                DLT_STRING("AppName :");
                                                DLT_STRING(appName));
   }

   if(true == bClientListMtxLocked)
   {
      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   if(NIL != pNewClientInfo)
   {
      if(NIL != pNewClientInfo->busName)
      {
         free(pNewClientInfo->busName);
      }

      if(NIL != pNewClientInfo->objName)
      {
         free(pNewClientInfo->objName);
      }

      if(NIL != pNewClientInfo->appName)
      {
         free(pNewClientInfo->appName);
      }

      free(pNewClientInfo);
   }

   return sRetVal;
}


static sint_t persIpcRemoveDBusClient(   uint32_t   clientId )
{
   sint_t               sRetVal               = PERS_COM_SUCCESS;

   if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_persIpcDBusClientInfoArrayMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Failed to lock DBus client info list mutex."));
      sRetVal = PERS_COM_FAILURE;
   }
   else
   {
      if(NIL != g_persIpcDBusClientInfoArray[clientId])
      {
         if(NIL != g_persIpcDBusClientInfoArray[clientId]->busName)
         {
            free(g_persIpcDBusClientInfoArray[clientId]->busName);
         }

         if(NIL != g_persIpcDBusClientInfoArray[clientId]->objName)
         {
            free(g_persIpcDBusClientInfoArray[clientId]->objName);
         }

         if(NIL != g_persIpcDBusClientInfoArray[clientId]->appName)
         {
            free(g_persIpcDBusClientInfoArray[clientId]->appName);
         }

         if(NIL != g_persIpcDBusClientInfoArray[clientId]->pPASRequestCancel)
         {
            g_object_unref(g_persIpcDBusClientInfoArray[clientId]->pPASRequestCancel);
         }

         if(NIL != g_persIpcDBusClientInfoArray[clientId]->pIpcDBusPCLProxy)
         {
            g_object_unref(g_persIpcDBusClientInfoArray[clientId]->pIpcDBusPCLProxy);
         }

         free(g_persIpcDBusClientInfoArray[clientId]);
         g_persIpcDBusClientInfoArray[clientId] = NIL;
      }

      pthread_mutex_unlock (&g_persIpcDBusClientInfoArrayMtx);
   }

   return sRetVal;
}


static sint_t    persIpcReallocDBusClientList(void)
{
   sint_t      sRetVal                                = PERS_COM_SUCCESS;
   uint32_t    tmpPersIpcDBusClientInfoMaxArraySize   = g_persIpcDBusClientInfoMaxArraySize;

   if(g_persIpcDBusClientInfoArraySize > 0)
   {
      g_persIpcDBusClientInfoMaxArraySize *= 2;
   }
   else
   {
      g_persIpcDBusClientInfoMaxArraySize = PERS_IPC_INIT_DBUS_INFO_ARRAY_SIZE;
   }

   g_persIpcDBusClientInfoArray = (persIpcDBusClientInfo_s **)realloc(g_persIpcDBusClientInfoArray, g_persIpcDBusClientInfoMaxArraySize * sizeof(*g_persIpcDBusClientInfoArray));
   if(NIL == g_persIpcDBusClientInfoArray)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("Error re-allocating memory for client info mapping list."));
      g_persIpcDBusClientInfoMaxArraySize = tmpPersIpcDBusClientInfoMaxArraySize;
      sRetVal    = PERS_COM_ERR_MALLOC;
   }
   else
   {
      memset(g_persIpcDBusClientInfoArray + tmpPersIpcDBusClientInfoMaxArraySize, 0, (g_persIpcDBusClientInfoMaxArraySize - tmpPersIpcDBusClientInfoMaxArraySize) * sizeof(*g_persIpcDBusClientInfoArray));
   }

   return sRetVal;
}


static void      persIpcReleaseDBusClientInfo(void)
{
   uint32_t         clientIdx;

   if(OS_SUCCESS_CODE != pthread_mutex_lock(&g_persIpcDBusClientInfoArrayMtx))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR); DLT_STRING("Failed to lock DBus client info list mutex."));
   }
   else
   {
      for(clientIdx = 0; clientIdx < g_persIpcDBusClientInfoArraySize; clientIdx++)
      {
         if(NIL != g_persIpcDBusClientInfoArray[clientIdx])
         {
            if(NIL != g_persIpcDBusClientInfoArray[clientIdx]->busName)
            {
               free(g_persIpcDBusClientInfoArray[clientIdx]->busName);
            }

            if(NIL != g_persIpcDBusClientInfoArray[clientIdx]->objName)
            {
               free(g_persIpcDBusClientInfoArray[clientIdx]->objName);
            }

            if(NIL != g_persIpcDBusClientInfoArray[clientIdx]->appName)
            {
               free(g_persIpcDBusClientInfoArray[clientIdx]->appName);
            }

            if(NIL != g_persIpcDBusClientInfoArray[clientIdx]->pPASRequestCancel)
            {
               g_object_unref(g_persIpcDBusClientInfoArray[clientIdx]->pPASRequestCancel);
            }

            if(NIL != g_persIpcDBusClientInfoArray[clientIdx]->pIpcDBusPCLProxy)
            {
               g_object_unref(g_persIpcDBusClientInfoArray[clientIdx]->pIpcDBusPCLProxy);
            }
         }
      }

      free(g_persIpcDBusClientInfoArray);
      g_persIpcDBusClientInfoArray = NIL;

      g_persIpcDBusClientInfoArraySize    = 0;
      g_persIpcDBusClientInfoMaxArraySize = 0;

      pthread_mutex_unlock(&g_persIpcDBusClientInfoArrayMtx);
   }
}


static sint32_t         initCondMonotonic(pthread_cond_t *cond)
{
   sint32_t             s32RetVal    = PERS_COM_SUCCESS;
   sint_t               sFctRetVal;
   pthread_condattr_t   condAttr;
   bool_t               bCondInit    = false;

   /* Create the default cond attributes object */
   sFctRetVal = pthread_condattr_init(&condAttr);
   if(OS_SUCCESS_CODE != sFctRetVal)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to create default cond attributes object. Error :");
                                       DLT_INT(sFctRetVal));
      s32RetVal    = PERS_COM_FAILURE;
   }
   else
   {
      bCondInit = true;
   }

   if(PERS_COM_SUCCESS == s32RetVal)
   {
      /* Set the cond clock id to CLOCK_MONOTONIC */
      sFctRetVal = pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
      if(OS_SUCCESS_CODE != sFctRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to set cond clock attribute. Error :");
                                          DLT_INT(sFctRetVal));
         s32RetVal    = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == s32RetVal)
   {
      /* Init cond */
      sFctRetVal = pthread_cond_init(cond, &condAttr);
      if(OS_SUCCESS_CODE != sFctRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to create cond object. Error :");
                                          DLT_INT(sFctRetVal));
         s32RetVal    = PERS_COM_FAILURE;
      }
   }

   if(true == bCondInit)
   {
      /* Release cond attributes object */
      pthread_condattr_destroy(&condAttr);
   }

   return s32RetVal;
}

/**
 * \brief Register to NSM as shutdown client over DBus.
 * \note  Registers the calling application to Node State Manager as shutdown client over DBus. Any application that registers must provide specify a \ref persIpcLifecycleRequest_f
 *        callback in order to receive shutdown notifications.
 * \since version 1.1.0.0
 *
 * \param uShutdownMode                 [in] shutdown mode for which the client wants to be informed (NSM_SHUTDOWNTYPE_NORMAL, NSM_SHUTDOWNTYPE_FAST).
 * \param uTimeoutMs                    [in] maximum time needed to process any supported request (in milliseconds)
 * \param pLifecycleRequestCB         [in] callback used to notify the caller in case of a shutdown
 *
 * \return based upon NsmErrorStatus_e
 */
sint_t persIpcRegisterShutdownClient_DBus_high (uint_t                   uShutdownMode,
                                    uint_t                  uTimeoutMs,
                                    persIpcLifecycleRequest_f   pLifecycleRequestCB)
{
   sint_t         iRetVal       = PERS_COM_SUCCESS;
   GError        *pError        = NIL;
   const gchar   *gUniqueName   = NIL;
   bool_t         bCreatedProxy = false;

   if(NIL == pLifecycleRequestCB)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                       DLT_STRING("Invalid parameter in persIpcRegisterShutdownClient_DBus_high call."));
      iRetVal = PERS_COM_ERR_INVALID_PARAM;
   }
   else
   {
      g_pLifecycleRequestCB = pLifecycleRequestCB;
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      gUniqueName         = g_dbus_connection_get_unique_name(g_pDBusConnection);
      if(NIL == gUniqueName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Failed to obtain the unique DBus name."));
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,      DLT_STRING(LT_HDR);
                                          DLT_STRING("DBus unique name :");
                                          DLT_STRING(gUniqueName));
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(NIL == g_pNSCProxy)
      {
         /* Register to NSM as shutdown client */
         g_pNSCProxy = (NodeStateConsumerProxy *) node_state_consumer_proxy_new_sync(g_pDBusConnection,
                                                                  G_DBUS_PROXY_FLAGS_DO_NOT_LOAD_PROPERTIES | G_DBUS_PROXY_FLAGS_DO_NOT_CONNECT_SIGNALS,
                                                                  NSM_BUS_NAME,
                                                                  NSM_CONSUMER_OBJECT,
                                                                  NIL,
                                                                  &pError);
         if(NIL == g_pNSCProxy)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("Failed to register to NSM as shutdown client.");
                                             DLT_STRING("Failed to create proxy for NSC. Error :"),
                                             DLT_STRING(pError->message));
            g_error_free (pError);
            iRetVal = PERS_COM_FAILURE;
         }
         else
         {
            g_dbus_proxy_set_default_timeout((GDBusProxy *)g_pNSCProxy, DBUS_SYNC_RESP_TIMEOUT_MS);
            bCreatedProxy = true;
         }
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      gboolean    gbRetVal      = NIL;
      gint32      outErrorCode;

      /* Synchronous call to "RegisterShutdownClient" */
      gbRetVal = node_state_consumer_call_register_shutdown_client_sync(   (NodeStateConsumer *)g_pNSCProxy,
                                             gUniqueName,
                                             PERS_IPC_LIFECYCLE_CONSUMER_OBJECT,
                                             uShutdownMode,
                                             uTimeoutMs,
                                             &outErrorCode,
                                             NIL,
                                             &pError);
      if(false == gbRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,   DLT_STRING(LT_HDR);
                                                   DLT_STRING("DBus RegisterShutdownClient sync call failed with error :");
                                                   DLT_STRING(pError->message));
         g_error_free(pError);
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         if(NsmErrorStatus_Ok != outErrorCode)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("Failed to register to NSM as shutdown client. Error code :"),
                                             DLT_INT(outErrorCode));
            iRetVal = PERS_COM_FAILURE;
         }
         else
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                          DLT_STRING("Registered to NSM as shutdown client."));
         }
      }
   }

   if(PERS_COM_SUCCESS != iRetVal)
   {
      if(true == bCreatedProxy)
      {
         g_object_unref(g_pNSCProxy);
         g_pNSCProxy = NIL;
      }
   }



   return iRetVal;
}


sint_t       persIpcUnRegisterShutdownClient_DBus_high(    uint_t                uShutdownMode )
{
   sint_t         iRetVal       = PERS_COM_SUCCESS;
   const gchar    *gUniqueName  = NIL;

   if(false == g_bDBusConnInit)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                    DLT_STRING("DBus connection not initialized."));
      iRetVal = PERS_COM_FAILURE;
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(NIL == g_pNSCProxy)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus NSC proxy not available."));
         iRetVal = PERS_COM_FAILURE;
      }
   }

   /* Get unique DBus name */
   if(PERS_COM_SUCCESS == iRetVal)
   {
      gUniqueName = g_dbus_connection_get_unique_name(g_pDBusConnection);
      if(NIL == gUniqueName)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to obtain the unique DBus name."));
         iRetVal = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      gboolean    gbRetVal       = NIL;
      GError     *pError         = NIL;
      gint32      outErrorCode;

      /* Synchronous call to "UnRegisterShutdownClient" */
      gbRetVal = node_state_consumer_call_un_register_shutdown_client_sync(   (NodeStateConsumer *)g_pNSCProxy,
                                                gUniqueName,
                                                PERS_IPC_LIFECYCLE_CONSUMER_OBJECT,
                                                uShutdownMode,
                                                &outErrorCode,
                                                NIL,
                                                &pError);

      if(false == gbRetVal)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING(LT_HDR);
                                                   DLT_STRING("DBus UnRegisterShutdownClient sync call failed with error :");
                                                   DLT_STRING(pError->message));

         g_error_free(pError);
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         if(NsmErrorStatus_Ok != outErrorCode)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING("Failed to unregister from NSM as shutdown client. Error code :"),
                                                      DLT_INT32(outErrorCode));
            iRetVal = PERS_COM_FAILURE;
         }
         else
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                                      DLT_STRING("Unregistered from NSM as shutdown client."));
         }
      }
   }

   return iRetVal;
}


sint_t       persIpcLifecycleRequestComplete_DBus_high   ( uint_t                requestID,
                                                      sint_t               status )
{
   sint_t   iRetVal           = PERS_COM_SUCCESS;
   bool_t   bLockedRequestMtx = false;


   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(NIL == g_pNSCProxy)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("DBus NSC proxy not available."));
         iRetVal = PERS_COM_FAILURE;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if(OS_SUCCESS_CODE != pthread_mutex_lock (&g_NSMVariableMtx))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,DLT_STRING(LT_HDR);
                                       DLT_STRING("Failed to lock g_NSMVariableMtx mutex."));
         iRetVal = PERS_COM_FAILURE;
      }
      else
      {
         bLockedRequestMtx = true;
      }
   }

   if(PERS_COM_SUCCESS == iRetVal)
   {
      if (true == g_bResponsePendingStatus) /* Verify if the pending response was sent */
      {
         gboolean    gbRetVal       = NIL;
         GError     *pError         = NIL;
         gint32      outErrorCode;

         /* Synchronous call to "LifecycleRequestComplete" */
         gbRetVal = node_state_consumer_call_lifecycle_request_complete_sync((NodeStateConsumer *)g_pNSCProxy,
                                                requestID,
                                                status,
                                                &outErrorCode,
                                                NIL,
                                                &pError);
         if(false == gbRetVal)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,  DLT_STRING(LT_HDR);
                                                      DLT_STRING("DBus LifecycleRequestComplete sync call failed with error :");
                                                      DLT_STRING(pError->message));
            g_error_free(pError);
            iRetVal = PERS_COM_FAILURE;
         }
         else
         {
            if(NsmErrorStatus_Ok != outErrorCode)
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("DBus LifecycleRequestComplete sync call failed with error code :"),
                                                DLT_INT(outErrorCode));
               iRetVal = PERS_COM_FAILURE;
            }
            else
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,   DLT_STRING(LT_HDR);
                                             DLT_STRING("Confirmed shutdown action finished."));
            }
         }
      }
      else /* If the response pending was not sent, set the g_bLifecycleCompleteBeforePending to true */
      {
         g_bLifecycleCompleteBeforePending = true;
      }
   }

   if(true == bLockedRequestMtx)
   {
      pthread_mutex_unlock(&g_NSMVariableMtx);
   }

   return iRetVal;
}


static gboolean OnHandleLifecycleRequest (  NodeStateLifeCycleConsumer    *object,
                                 GDBusMethodInvocation       *invocation,
                                 guint                   arg_Request,
                                 guint                   arg_RequestId)
{
   NsmErrorStatus_e   eNSMRequestStatus    = NsmErrorStatus_Error;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING("Received DBus NSM LifecycleRequest requestId =");
                                    DLT_UINT(arg_RequestId);
                                    DLT_STRING("request =");
                                    DLT_INT(arg_Request));

   /* Forward the call to the provided 'LifecycleRequest' callback */
   if(NIL != g_pLifecycleRequestCB)
   {
      eNSMRequestStatus = g_pLifecycleRequestCB(arg_RequestId, arg_Request);

      DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,    DLT_STRING("LifecycleRequest callback returned :");
                                       DLT_INT(eNSMRequestStatus));
   }

   /* Verify if persIpcLifecycleRequestComplete_DBus_high function was called before the pending response was send
    * if true send NsmErrorStatus_Ok instead of pending
    * if false send NsmErrorStatus_ResponsePending
    */
   pthread_mutex_lock(&g_NSMVariableMtx);
   if (true == g_bLifecycleCompleteBeforePending)
   {
      eNSMRequestStatus = NsmErrorStatus_Ok;
   }

   /* Send back the response to NSM*/
   node_state_life_cycle_consumer_complete_lifecycle_request(   object,
                                                invocation,
                                                eNSMRequestStatus);

   /* Set g_bResponsePendingStatus to true if it was send*/
   if (false == g_bLifecycleCompleteBeforePending)
   {
      g_bResponsePendingStatus = true;
   }
   pthread_mutex_unlock(&g_NSMVariableMtx);

   return (TRUE);
}


static bool_t      persIpcExportNSMConsumerIF(GDBusConnection                *connection)
{
   bool_t   bRetVal    = true;
   GError  *pError     = NIL;

   /* Create NodeStateLifeCycleConsumerSkeleton object to offer on DBus */
   g_pNSLCSkeleton         = (NodeStateLifeCycleConsumerSkeleton*) node_state_life_cycle_consumer_skeleton_new();
   if(NIL == g_pNSLCSkeleton)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("Failed to create NodeStateLifeCycleConsumerSkeleton object."));
      bRetVal = false;
   }

   if(true == bRetVal)
   {
      g_ulLifecycleRequestSignalHandlerID = g_signal_connect(g_pNSLCSkeleton, "handle-lifecycle-request", G_CALLBACK(&OnHandleLifecycleRequest), NIL);
      if(g_ulLifecycleRequestSignalHandlerID <= 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("Failed to connect signal handler for LifecycleRequest."));
         bRetVal = false;
      }
   }

   if(true == bRetVal)
   {
      /* Attach interface to the object and export it */
      if(FALSE == g_dbus_interface_skeleton_export(   G_DBUS_INTERFACE_SKELETON(g_pNSLCSkeleton),
                                          connection,
                                          PERS_IPC_LIFECYCLE_CONSUMER_OBJECT,
                                          &pError))
      {
         /* Error: NodeStateLifeCycleConsumer object could not be exported. */
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR,    DLT_STRING("Failed to export NodeStateLifeCycleConsumer interface. Error :"),
                                          DLT_STRING(pError->message));
         g_error_free(pError);
         bRetVal = false;
      }
   }

   if(false == bRetVal)
   {
      if(g_ulLifecycleRequestSignalHandlerID > 0)
      {
         g_signal_handler_disconnect(g_pNSLCSkeleton, g_ulLifecycleRequestSignalHandlerID);
         g_ulLifecycleRequestSignalHandlerID = 0;
      }

      if(NIL != g_pNSLCSkeleton)
      {
         g_object_unref(g_pNSLCSkeleton);
         g_pNSLCSkeleton = NIL;
      }
   }

   return bRetVal;
}


static void         persIpcUnexportNSMConsumerIF(void)
{
   if(NIL != g_pNSLCSkeleton)
   {
      g_dbus_interface_skeleton_unexport (G_DBUS_INTERFACE_SKELETON(g_pNSLCSkeleton));
   }

   if(g_ulLifecycleRequestSignalHandlerID > 0)
   {
      g_signal_handler_disconnect(g_pNSLCSkeleton, g_ulLifecycleRequestSignalHandlerID);
      g_ulLifecycleRequestSignalHandlerID = 0;
   }

   if(NIL != g_pNSLCSkeleton)
   {
      g_object_unref(g_pNSLCSkeleton);
      g_pNSLCSkeleton = NIL;
   }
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
sint_t      persIpcRegisterSpecificNotifyOnChange_DBus_high( persIpcChangeNotif_f pNotifyCallback, const pstr_t resourceId )
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   if((NIL == pNotifyCallback) || (NIL == g_pAppName))
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" NULL parameter passed for registration !"));

      iRetVal = PERS_COM_ERR_INVALID_PARAM;
   }
   else
   {
      if(NIL == g_pPCLChangeNotifCB ) /* Not subscribed to signal PersistenceResChange. Try to subscribe */
      {
         /* Invokes a function in such a way that context g_pMainContext is owned during the invocation of persIpcDbusSignalSubscribe().
         An idle source is created to call function persIpcDbusSignalSubscribe() and that source is attached to context g_pMainContext (presumably to be run in another thread).
         The idle source is attached with G_PRIORITY_DEFAULT priority. */
         g_main_context_invoke (g_pMainContext, persIpcDbusSignalSubscribe, NIL);

         /* Wait for response from persIpcDbusSignalSubscribe() call */
         iRetVal = persIpcWaitContextInvokeResp();

         if(PERS_COM_SUCCESS == iRetVal)
         {
            g_pPCLChangeNotifCB = pNotifyCallback;
         }
      }
      else
      {
         if(g_pPCLChangeNotifCB != pNotifyCallback) /* Return an error in case where the second subscription is using an other function pointer then the already subscribed */
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Only one callback function supported in one context !"));

            iRetVal = PERS_COM_ERR_CALLBACK_REGISTERED;
         }
      }
   }

   if((PERS_COM_SUCCESS == iRetVal) && (resourceId != NIL)) /* Add the unique DBus name to notification list only when the resourceId it's not NULL */
   {
      const gchar   *pDbusUniqueName = NIL;

      pDbusUniqueName = g_dbus_connection_get_unique_name(g_pDBusConnection); /* Gets the unique name of g_pDBusConnection as assigned by the message bus */

      if(pDbusUniqueName != NIL)
      {
         if(false == g_notifListSupport.bNotifListShmInit)
         {
            g_notifListSupport.bNotifListShmInit = persIpcInitNotificationListShm((const pstr_t)g_pAppName);
         }

         if(false == g_notifListSupport.bNotifListShmInit)
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Notification SharedMemory-area not initialized !"));

            iRetVal = PERS_COM_FAILURE; /* We cannot continue if the shared memory it's not initialized */
         }
         else
         {
              /* strlen() returns the length of the given byte string not including null terminator */
            if((strlen(resourceId) > RESOURCE_ID_MAX_SIZE - 1 ) || (strlen(pDbusUniqueName) > DBUS_NAME_MAX_SIZE - 1 ) || (strlen ((const char *)g_pAppName) > APP_NAME_MAX_SIZE - 1)) /* -1 is for null terminator */
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Invalid length for parameter!"));

               iRetVal = PERS_COM_ERR_INVALID_PARAM;
            }
            else
            {
               iRetVal = persIpcAddDBusNameForResource(resourceId, (const pstr_t)pDbusUniqueName, (const pstr_t)g_pAppName);

               if(PERS_COM_SUCCESS == iRetVal)
               {
                  g_notifListSupport.uRegisteredResCount++; /* This is used when unregistering from a resource change notification */
               }
            }
         }
      }
      else
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Message bus connection it's not valid !"));

         iRetVal = PERS_COM_FAILURE;
      }
   }

   return iRetVal;
}


static gboolean      persIpcDbusSignalSubscribe(gpointer data)
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   /* Subscribes to signal PersistenceResChange on g_pDBusConnection and invokes OnHandlePersistenceResChange with a whenever the signal is received.
      Note that callback will be invoked in the thread-default main context of the thread you are calling this method from.*/
   g_uPersResChangeSignalHandlerID =    g_dbus_connection_signal_subscribe(   g_pDBusConnection,
                                                                              NIL,
                                                                              PERS_IPC_DBUS_PCL_IFACE,
                                                                              PERS_IPC_DBUS_PERS_RES_CHANGE_SIGNAL,
                                                                              PERS_IPC_DBUS_PCL_OBJ_PATH,
                                                                              NIL,
                                                                              0,
                                                                              &OnHandlePersistenceResChange,
                                                                              NIL,
                                                                              NIL);
   if(g_uPersResChangeSignalHandlerID <= 0)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR);
                                               DLT_STRING("Failed to connect signal handler for PersistenceResChange."));
      iRetVal = PERS_COM_FAILURE;
   }

   /* Notify the thread waiting for the result */
   persIpcSetContextInvokeResp(iRetVal);

   /* Remove the GSource from the main loop in which g_pMainContext is running*/
   return FALSE;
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
sint_t      persIpcUnRegisterSpecificNotifyOnChange_DBus_high( const pstr_t resourceId )
{
   sint_t         iRetVal = PERS_COM_SUCCESS;
   const gchar   *pDbusUniqueName = NIL;

   if(g_pPCLChangeNotifCB != NIL)
   {
      if(resourceId != NIL)
      {
         pDbusUniqueName = g_dbus_connection_get_unique_name(g_pDBusConnection); /* Gets the unique name of g_pDBusConnection as assigned by the message bus */

         if(pDbusUniqueName != NIL)
         {
            if(true == g_notifListSupport.bNotifListShmInit)
            {
               if(NIL == g_pAppName) /* strcmp will crash with SEGV if it gets NULL parameter */
               {
                  DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Application name is NULL !"));
                  iRetVal = PERS_COM_ERR_INVALID_PARAM;
               }
               else
               {
                   iRetVal = persIpcRemoveDBusNameForResource(resourceId, (const pstr_t)pDbusUniqueName, (const pstr_t)g_pAppName);
               }
            }
            else
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Notification SharedMemory-area not initialized!"));

               iRetVal = PERS_COM_FAILURE;
            }

            if(PERS_COM_SUCCESS == iRetVal)
            {
               g_notifListSupport.uRegisteredResCount--;  /* There is at least one resource registration */
            }
         }
         else
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING( " Message bus connection not valid!"));

            iRetVal = PERS_COM_FAILURE;
         }
      }

      if((NIL == resourceId) || (0 == g_notifListSupport.uRegisteredResCount))
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING( " Unsubscribe from DBus signal PersistenceResChange change notification"));

         /* Disconnect the signal handler */
         g_dbus_connection_signal_unsubscribe(g_pDBusConnection, g_uPersResChangeSignalHandlerID);

         g_pPCLChangeNotifCB = NIL;

      }
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Not registered for change notifications!"));

      iRetVal = PERS_COM_ERR_NOT_FOUND;
   }

   return iRetVal;
}


sint_t       persIpcSendChangeNotification_DBus_high(   PersIpcPCLChangeNotif_e      notifyReason,
                                                        const pstr_t                 resourceId,
                                                        uint_t                       ldbid,
                                                        uint_t                       userNo,
                                                        uint_t                       seatNo )
{

   sint_t   iRetVal = PERS_COM_SUCCESS;
   int      iErrno, iShmFd;

   iShmFd = shm_open(DBUS_NOTIFICATION_LIST_SHM, O_RDONLY,0); /* In oreder to decide how to broadcast PersistenceResChange signal, global or specific */
   iErrno = errno;

   if(iShmFd < 0)
   {
      if(ENOENT == iErrno)  /* DBUS_NOTIFICATION_LIST_SHM not created */
      {
         /* Send a PersistenceResChange notification to all clients registered to  PersistenceResChange signal*/
         oip_persistence_pcl_emit_persistence_res_change((OipPersistencePcl*)g_pPersPclSkeleton,
                                                          notifyReason,
                                                          resourceId,
                                                          ldbid,
                                                          userNo,
                                                          seatNo );
     }
     else
     {
         /* Normally should not enter on this branch */
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Not able to get DBUS_NOTIFICATION_LIST_SHM status !"));

         iRetVal = PERS_COM_FAILURE;
     }
   }
   else
   {
      if(NIL == g_pAppName) /* strcmp will crash with SEGV if it gets NULL parameter */
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Application name is NULL !"));
         iRetVal = PERS_COM_ERR_INVALID_PARAM;
      }
      else
      {
         if(false == g_notifListSupport.bNotifListShmInit)
         {
            g_notifListSupport.bNotifListShmInit = persIpcInitNotificationListShm((const pstr_t)g_pAppName); /* We need to have access to the shared memory in order to know which clients needs to be notified */
         }

         if(true == g_notifListSupport.bNotifListShmInit)
         {
            iRetVal = persIpcDBusSendSpecificNotification(notifyReason, resourceId, ldbid, userNo, seatNo);
         }
         else
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Notification SharedMemory-area not initialized !"));

            iRetVal = PERS_COM_FAILURE;
         }
      }

      close(iShmFd);
   }

   return iRetVal;
}


static sint_t persIpcAddDBusNameForResource(const pstr_t  resourceId, const pstr_t  pDbusUniqueName, const pstr_t pAppName)
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(" Try to add DBus unique name: ");
                                                                DLT_STRING(pDbusUniqueName);
                                                                DLT_STRING(" to notification list for resource:");
                                                                DLT_STRING(resourceId));
   if(true == persIpcLockShmSyncFile())
   {
      uint_t   i ,j;
      sint_t   iResId_Slot          = -1;
      sint_t   iDBusUniqueName_Slot = -1;
      bool_t   bResourceIdExists    = false;

      for (i=0; i< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems); i++) /* Browse the notification list */
      {
         /* Try to see if resourceId already exists in the notification list in order register a new DBus unique name */
         if(0 == strcmp( resourceId, g_pDBusNotifList->notifItems[i].resourceId ))
         {
            bResourceIdExists = true; /* resourceId already exists in the notification list */
            iResId_Slot  = i;
            break;
         }
         else
         {
            if((0 == strcmp( NO_KEY, g_pDBusNotifList->notifItems[i].resourceId )) && (iResId_Slot < 0))
            {
               /* The loop is looking for resourceId and at the same time the first open slot is saved in order to be used if resourceId it's not found */
               iResId_Slot = i;
            }
         }
      }

      if(false == bResourceIdExists) /* If the resourceId does not exist in the notification list add it on free slot iResId_Slot */
      {
         if(iResId_Slot >= 0)
         {
            /* (1) The resourceId does not exist in the notificaion list. Add the resourceId on the first available position. Add DBus unique name and app name on first position in registeredAppList */
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG,DLT_STRING(LT_HDR); DLT_STRING(" resourceID: ");
                                                                        DLT_STRING(resourceId);
                                                                        DLT_STRING(" not found in the notification list. Add it on free slot: ");
                                                                        DLT_INT(iResId_Slot));

            STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].resourceId, resourceId, RESOURCE_ID_MAX_SIZE);
            STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[0].dbusUniqueName, pDbusUniqueName, DBUS_NAME_MAX_SIZE);
            STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[0].appName, pAppName, APP_NAME_MAX_SIZE);
         }
         else
         {
            /* (2) Not able to add a new resourceID in the list. Notification list is full */
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Not able to add a new resource ID in the list. Notification list is full !"));

            iRetVal = PERS_COM_ERR_OUT_OF_MEMORY;
         }
      }
      else
      {
         bool_t   bUniqueNameExists = false; /* Unique DBus name pDbusUniqueName is registered for resourceId change notification */

         for (j=0; j< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList); j++) /* Search through all DBus unique names registered for resourceId notification */
         {
            if(0 == strcmp( pDbusUniqueName, g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[j].dbusUniqueName ))
            {
               bUniqueNameExists = true;
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN,DLT_STRING(LT_HDR); DLT_STRING(" DBus unique name: ");
                                                                          DLT_STRING(pDbusUniqueName);
                                                                          DLT_STRING(" already registered for resource:");
                                                                          DLT_STRING(resourceId));
               break; /* (3) No action is needed if the DBus unique name it's already registered for resourceId change notification */
            }
            else
            {
               if((0 == strcmp( NO_DBUS_NAME, g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[j].dbusUniqueName)) && (iDBusUniqueName_Slot < 0))
               {
                  iDBusUniqueName_Slot = j; /* First open slot which can be used to store a new DBus unique name */
               }
            }
         }
         /* (4) If the DBus unique name it's not already registered for resourceId change notification add it on the first open position iDBusUniqueName_Slot */
         if(false == bUniqueNameExists)
         {
            if(iDBusUniqueName_Slot >= 0)
            {
               STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[iDBusUniqueName_Slot].dbusUniqueName, pDbusUniqueName, DBUS_NAME_MAX_SIZE);
               STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].registeredAppList[iDBusUniqueName_Slot].appName, pAppName, APP_NAME_MAX_SIZE);

               DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO,DLT_STRING(LT_HDR); DLT_STRING(" Added DBus unique name: ");
                                                                          DLT_STRING(pDbusUniqueName);
                                                                          DLT_STRING(" corresponding to application:");
                                                                          DLT_STRING(pAppName);
                                                                          DLT_STRING(" to notification list for resource:");
                                                                          DLT_STRING(resourceId));
            }
            else
            {
               /* (5) Not able to add a new DBus unique name in the list. DBus unique names list for resourceId is full */
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" DBus unique name list is full for resourceID: "); /* Not able to add a new DBus unique name */
                                                                            DLT_STRING(resourceId));
               iRetVal = PERS_COM_ERR_OUT_OF_MEMORY;
            }
         }
      }

      if(false == persIpcUnlockShmSyncFile()) /* The sync file was locked with success. Now we need to unlock it */
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to unlock the sync file!"));

         iRetVal = PERS_COM_FAILURE;
      }
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to lock the sync file!"));

      iRetVal = PERS_COM_FAILURE;
   }

   return iRetVal;
}


static sint_t persIpcRemoveDBusNameForResource(const pstr_t  resourceId, const pstr_t  pDbusUniqueName, const pstr_t pAppName)
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(" Try to remove DBus unique name: ");
                                                                DLT_STRING(pDbusUniqueName);
                                                                DLT_STRING(" from notification list for resource:");
                                                                DLT_STRING(resourceId));
   if(true == persIpcLockShmSyncFile())
   {
      uint_t   i ,j;
      sint_t   iResId_Slot = -1;
      bool_t   bUniqueNameListEmpty = true;


      for (i=0; i< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems); i++) /* Search for resourceId in the notification list */
      {
         if(0 == strcmp( resourceId, g_pDBusNotifList->notifItems[i].resourceId ))
         {
            iResId_Slot = i;

            for (j=0; j< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems[i].registeredAppList); j++)
            {
               if(0 == strcmp( pDbusUniqueName, g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName ))
               {
                  /* The corresponding DBus unique name was found in the notification list */

                  STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName, NO_DBUS_NAME, DBUS_NAME_MAX_SIZE);
                  STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].appName, NO_APP_NAME, APP_NAME_MAX_SIZE);

                  DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(" Removed DBus unique name: ");
                                                                               DLT_STRING(pDbusUniqueName);
                                                                               DLT_STRING(" corresponding to application: ");
                                                                               DLT_STRING(pAppName);
                                                                               DLT_STRING(" from notification list for resource: ");
                                                                               DLT_STRING(resourceId));
               }

               /* Check if we need to keep the resourceId in the list. At least one unique name registered */
               if((0 != strcmp( NO_DBUS_NAME, g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName )) && (true == bUniqueNameListEmpty))
               {
                  bUniqueNameListEmpty = false; /* At least one D-Bus unique name registered for resourceId change notification */
               }
            }
            break; /* resourceId has been found. No reason to go further with search in the notification list */
         }
      }

      if(iResId_Slot < 0)
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(" Not found in the notification list resourceID: ");
                                                                     DLT_STRING(resourceId));
         iRetVal = PERS_COM_ERR_NOT_FOUND;
      }
      else
      {
         if(true == bUniqueNameListEmpty) /* No DBus unique names registered for resourceId change notification */
         {
            STRNCPY_SAFE(g_pDBusNotifList->notifItems[iResId_Slot].resourceId, NO_KEY, RESOURCE_ID_MAX_SIZE);

            DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(" Removed resourceId: ");
                                                                         DLT_STRING(resourceId);
                                                                         DLT_STRING(" from notification list because there is no DBus unique name registered"));
         }
      }

      if(false == persIpcUnlockShmSyncFile()) /* The sync file was locked with success. Now we need to unlock it */
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to unlock the sync file!"));

         iRetVal = PERS_COM_FAILURE;
      }
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to lock the sync file!"));

      iRetVal = PERS_COM_FAILURE;
   }

   return iRetVal;
}


static sint_t persIpcDBusSendSpecificNotification(PersIpcPCLChangeNotif_e      notifyReason,
                                                  const pstr_t                 resourceId,
                                                  uint_t                       ldbid,
                                                  uint_t                       userNo,
                                                  uint_t                       seatNo)
{
   sint_t   iRetVal = PERS_COM_SUCCESS;

   DLT_LOG(persComIpcDLTCtx, DLT_LOG_DEBUG, DLT_STRING(LT_HDR); DLT_STRING(" Get DBus unique names interested in change notifications for: ");
                                                               DLT_STRING(resourceId));
   if(true == persIpcLockShmSyncFile())
   {
      uint_t   i, j;

      for (i=0; i< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems); i++)
      {
         if(0 == strcmp( resourceId, g_pDBusNotifList->notifItems[i].resourceId ))
         {
            /* There is at least one DBus unique name which needs to be notified about resourceId changing */

            for (j=0; j< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems[i].registeredAppList); j++)
            {
               if( 0 != strcmp( NO_DBUS_NAME, g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName ))
               {
                  GVariant   *pData   = NIL;
                  GError     *error   = NIL;
                  gboolean    bMyBool;

                  pData = g_variant_new ("(usuuu)", notifyReason, resourceId, ldbid, userNo, seatNo); /* A new floating GVariant instance */

                  /* This can only fail if parameters is not compatible with the DBus protocol. */
                  bMyBool = g_dbus_connection_emit_signal (  g_pDBusConnection,
                                                             g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName,
                                                             PERS_IPC_DBUS_PCL_OBJ_PATH,
                                                             PERS_IPC_DBUS_PCL_IFACE,
                                                             PERS_IPC_DBUS_PERS_RES_CHANGE_SIGNAL,
                                                             pData, &error);

                  /* Due to the fact that pData GVariant is floating it will be consumed, hence no g_variant_unref call is needed */

                  if(FALSE == bMyBool)
                  {
                     DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to emit DBus signal PersistenceResChange. Error: ");
                                                                                  DLT_STRING(error->message));
                     iRetVal = PERS_COM_FAILURE;
                     g_error_free(error);
                  }
               }
            }

            break; /* DBus unique names registered for resourceId change notification were notified */
         }
      }

      if(false == persIpcUnlockShmSyncFile()) /* The sync file was locked with success. Now we need to unlock it */
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to unlock the sync file!"));

         iRetVal = PERS_COM_FAILURE;
      }
   }
   else
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to lock the sync file!"));

      iRetVal = PERS_COM_FAILURE;
   }

   return iRetVal;
}


static bool_t persIpcLockShmSyncFile(void)
{
   bool_t   bRetValue = true;
   int      iErrno;

   if( 0 > flock(g_notifListSupport.iFdNotifListSync, (sint_t)LOCK_EX))
   {
     iErrno = errno;
     bRetValue = false ;
     DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to lock SharedMemory synchronization file, errno:");
                                                                  DLT_STRING(strerror(iErrno)));
   }

   return bRetValue ;
}

static bool_t persIpcUnlockShmSyncFile(void)
{

   sint_t   bRetValue = true;
   int      iErrno;

   if( 0 > flock(g_notifListSupport.iFdNotifListSync, (sint_t)LOCK_UN))
   {
     iErrno = errno;
     bRetValue = false ;
     DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Failed to unlock SharedMemory synchronization file, errno:");
                                                                  DLT_STRING(strerror(iErrno)));
   }

   return bRetValue ;
}


static bool_t persIpcInitNotificationListShm(const pstr_t pAppName)
{
   bool_t   bContinue           = true;
   bool_t   bSHM_alreadyCreated = false;
   mode_t   oldMask;
   int      iErrno, iSysRet;

   int iFdShmNotifList = -1;    /* SHM-area file descriptor */

   oldMask = umask((mode_t) 0);  /* Get original umask, set umask to 0. Need to do this only when having flag O_CREAT set */

   /* Open the file or create it if it does not exist */
   errno = 0;
   g_notifListSupport.iFdNotifListSync = open(DBUS_NOTIFICATION_LIST_SYNC, (O_RDWR | O_CREAT), (S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH));
   iErrno = errno;

   if(-1 == g_notifListSupport.iFdNotifListSync)
   {
      DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Open of the shared memory synchronization file failed, errno:");
                                                                   DLT_STRING(strerror(iErrno)));

      bContinue = false;
      umask(oldMask); /* Restore the original mask */
   }
   else
   {
      bContinue = persIpcLockShmSyncFile();
   }

   if(true == bContinue) /* Exclusive lock taken on DBUS_NOTIFICATION_LIST_SYNC */
   {
      errno = 0;

      /* Create SharedMemory-area for notification list */
      iFdShmNotifList = shm_open(DBUS_NOTIFICATION_LIST_SHM,
                                                O_CREAT|O_EXCL|O_RDWR|O_TRUNC,
                                                S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH);
      iErrno = errno;

      umask(oldMask); /* Restore the original mask */

      /* Check if another process has already created the shared memory */
      if(-1 == iFdShmNotifList)
      {
         if(EEXIST == iErrno) /* Both O_CREAT and O_EXCL were specified to shm_open() and the shared memory object specified by name already exists */
         {
            bSHM_alreadyCreated = true; /* Shared memory exists already, open only with read/write access */

            DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(" SharedMemory-area for resources notification list already created. Try to open it O_RDWR"));

            iFdShmNotifList = shm_open(DBUS_NOTIFICATION_LIST_SHM,
                                                      O_RDWR,
                                                      S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH);

            if(-1 == iFdShmNotifList) /* On error, -1 is returned, and errno is set appropriately */
            {
               DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Open SHM-area for flash table failed, errno:");
                                                                            DLT_INT(iErrno));
               bContinue = false;
            }
         }
         else
         {
            DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Create SharedMemory-area for flash table failed, errno:");
                                                                         DLT_INT(iErrno));
            bContinue = false;
         }
      }
      else /* Shared memory not created */
      {
         DLT_LOG(persComIpcDLTCtx, DLT_LOG_INFO, DLT_STRING(LT_HDR); DLT_STRING(" Create SharedMemory-area new."));

         /* Resources notification list did not exist, set the size for the SharedMemory-area */
         errno = 0;
         iSysRet = ftruncate(iFdShmNotifList, (__off_t)(sizeof(persIpcDBusNotificationList_s)));

         if(-1 == iSysRet) /* On error, -1 is returned, and errno is set appropriately */
         {
           iErrno = errno;
           DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Set size");
                                                                        DLT_UINT(sizeof(persIpcDBusNotificationList_s));
                                                                        DLT_STRING("of the SharedMemory-area for resources notification list failed, errno:");
                                                                        DLT_INT(iErrno));
           bContinue = false;
         }
      }

      if(true == bContinue )
      {
         /* Map the SharedMemory-area in this process */
         g_pDBusNotifList = (persIpcDBusNotificationList_s* )(mmap(NULL, sizeof(persIpcDBusNotificationList_s),
                                              PROT_READ|PROT_WRITE, MAP_SHARED, iFdShmNotifList, 0));

         /* After a call to mmap the file descriptor may be closed without affecting the memory mapping */
         (void)close(iFdShmNotifList);

         /* On success, mmap() returns a pointer to the mapped area.  On error, the value MAP_FAILED (that is, (void *) -1)
            is returned, and errno is set to indicate the cause of the error. */
         if (MAP_FAILED == g_pDBusNotifList)
         {
             iErrno = errno;
             DLT_LOG(persComIpcDLTCtx, DLT_LOG_ERROR, DLT_STRING(LT_HDR); DLT_STRING(" Map SharedMemory-area for resources notification list failed, errno:");
                                                                          DLT_INT(iErrno));
             bContinue = false;
         }
         else
         {
            uint32_t   i ,j;

            /* Initialize the shared memory with the default values NO_KEY, NO_DBUS_NAME and NO_APP_NAME */
            if((false == bSHM_alreadyCreated) || (0 == strcmp( NOTIFICATION_LIST_DIRTY, g_pDBusNotifList->notifListStatus)))
            {
               /* We may have the situation in which a complete initialization was not done possible to application crash */
               STRNCPY_SAFE(g_pDBusNotifList->notifListStatus, NOTIFICATION_LIST_DIRTY, NOTIFICATION_LIST_STATUS_SIZE);

               /* Initialization of SharedMemory-area content with NO_KEY, NO_DBUS_NAME and NO_APP_NAME */
               for(i=0; i< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems); i++)
               {
                  STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].resourceId, NO_KEY, RESOURCE_ID_MAX_SIZE);

                  for(j=0; j< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems[i].registeredAppList); j++)
                  {
                     STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName, NO_DBUS_NAME, DBUS_NAME_MAX_SIZE);
                     STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].appName, NO_APP_NAME, APP_NAME_MAX_SIZE);
                  }
               }
               /* Successfully initialized  notification list shared memory */
               STRNCPY_SAFE(g_pDBusNotifList->notifListStatus, NOTIFICATION_LIST_CLEAN, NOTIFICATION_LIST_STATUS_SIZE);
            }
            else /* Remove the obsolete registered DBus unique names, if any */
            {
               for(i=0; i< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems); i++)
               {
                  if( 0 != strcmp( NO_KEY, g_pDBusNotifList->notifItems[i].resourceId ))
                  {
                     for(j=0; j< ITEMS_IN_ARRAY(g_pDBusNotifList->notifItems[i].registeredAppList); j++)
                     {
                        if( 0 == strcmp( pAppName, g_pDBusNotifList->notifItems[i].registeredAppList[j].appName ))
                        {
                           DLT_LOG(persComIpcDLTCtx, DLT_LOG_WARN, DLT_STRING(LT_HDR); DLT_STRING(" DBus unique name:");
                                                                                       DLT_STRING(g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName);
                                                                                       DLT_STRING(" corresponding to application:");
                                                                                       DLT_STRING(pAppName);
                                                                                       DLT_STRING(" registered for resource:");
                                                                                       DLT_STRING(g_pDBusNotifList->notifItems[i].resourceId);
                                                                                       DLT_STRING(" it's obsolete!"));

                           STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].dbusUniqueName, NO_DBUS_NAME, DBUS_NAME_MAX_SIZE);
                           STRNCPY_SAFE(g_pDBusNotifList->notifItems[i].registeredAppList[j].appName, NO_APP_NAME, APP_NAME_MAX_SIZE);
                        }
                     }
                  }
               } /* resourcesID's loop */
            }
         } /* mmap succesfull */
      }

      bContinue = persIpcUnlockShmSyncFile(); /* The sync file was locked with success. Now we need to unlock it */
   }

   if(false == bContinue)
   {
      persIpcDeInitNotificationList();
   }

   return bContinue;
}


static void persIpcDeInitNotificationList(void)
{
   if(-1 != g_notifListSupport.iFdNotifListSync)
   {
      /* Close sync file DBUS_NOTIFICATION_LIST_SYNC */
      close(g_notifListSupport.iFdNotifListSync);
   }

   if (MAP_FAILED != g_pDBusNotifList)
   {
      /* The munmap() system call deletes the mappings for the specified address range, and causes further references
         to addresses within the range to generate invalid memory references. The region is also automatically unmapped when the process is terminated */
      munmap(g_pDBusNotifList, sizeof(persIpcDBusNotificationList_s));
   }
}
