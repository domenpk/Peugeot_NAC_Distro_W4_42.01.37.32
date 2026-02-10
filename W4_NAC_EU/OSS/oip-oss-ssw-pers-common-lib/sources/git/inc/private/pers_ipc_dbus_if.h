#ifndef OSS_PERSISTENCE_COMMON_IPC_DBUS_H
#define OSS_PERSISTENCE_COMMON_IPC_DBUS_H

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
* Date       Author    Version  Reason
* 2014.08.12 uidu0250  1.2.0.0  CSP_WZ#10775:  Add registration to NSM. Add PCL change notifications.
* 2013.08.09 uidu0250  1.1.0.0	CSP_WZ#4689 :  Moved specific DBus information to dedicated headers
* 2013.04.03 uidu0250  1.0.0.0  CSP_WZ#2739 :  Initial version of the interface
*
**********************************************************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

#include "persComTypes.h"

#define PERSIST_IPC_DBUS_INTERFACE_VERSION  (0x01020000U)

#define PERS_IPC_DBUS_PAS_BUS_NAME							"org.genivi.persistence.admin"
#define PERS_IPC_DBUS_PAS_OBJ_PATH							"/org/genivi/persistence/admin"
#define PERS_IPC_DBUS_PAS_OBJ_PATH_ROOT						"/"
#define PERS_IPC_DBUS_PAS_IFACE								"org.genivi.persistence.admin"
#define PERS_IPC_DBUS_CONSUMER_OBJ_PATH						"/org/genivi/persistence/adminconsumer"
#define	PERS_IPC_DBUS_CONSUMER_IFACE						"org.genivi.persistence.adminconsumer"
#define PERS_IPC_DBUS_PCL_OBJ_PATH							"/org/genivi/persistence/pcl"
#define PERS_IPC_DBUS_PCL_IFACE								"org.genivi.persistence.pcl"

#define PERS_IPC_LIFECYCLE_CONSUMER_OBJECT					"/org/genivi/persistence/LifecycleConsumer"

/* org.genivi.persistence.admin DBus interface methods */
#define PERS_IPC_DBUS_REGISTER_CLIENT_METHOD			"RegisterPersAdminNotification"
#define PERS_IPC_DBUS_UNREGISTER_CLIENT_METHOD			"UnRegisterPersAdminNotification"
#define	PERS_IPC_DBUS_REQUEST_COMPLETED_METHOD			"PersistenceAdminRequestCompleted"

/* org.genivi.persistence.adminconsumer DBus interface methods */
#define PERS_IPC_DBUS_PERS_ADMIN_REQ_METHOD 			"PersistenceAdminRequest"

/* org.genivi.persistence.pcl DBus interface members */
#define PERS_IPC_DBUS_PERS_RES_CHANGE_SIGNAL			"PersistenceResChange"

#ifdef __cplusplus
}
#endif /* extern "C" { */

#endif /* OSS_PERSISTENCE_COMMON_IPC_DBUS_H */

