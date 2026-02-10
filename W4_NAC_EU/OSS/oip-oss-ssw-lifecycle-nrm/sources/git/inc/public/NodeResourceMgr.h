#ifndef NODE_RESOURCE_MANAGER_H
#define NODE_RESOURCE_MANAGER_H

/*******************************************************************************
*
* Author: Corneliu.Manea@continental-corporation.com
*
* Header file of the NodeResourceManager
*
* This header file defines the data types and settings that should be used to
* communicate to the NRM over D-Bus.
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* This Source Code Form is subject to the terms of the Mozilla Public License,
* v. 2.0. If a copy of the MPL was not distributed with this file, You can
* obtain one at http://mozilla.org/MPL/2.0/.
*
*******************************************************************************/


/*****************************************************************************
  HEADER FILE INCLUDES
******************************************************************************/



#ifdef __cplusplus
extern "C"
{
#endif
/**
 *  Module version, use interface Version to interpret the value.
 *  The lower significant byte is equal 0 for released version only
 */
#define NRM_INTERFACE_VERSION     0x02000000U
#define NRM_BUS_TYPE              1                                                    /**< Use system dbus according to GBusType  */
#define NRM_BUS_NAME              "org.genivi.NodeResourceMgr"                      /**< The bus name of the Node Resource Manager                 */
#define NRM_MGR_OBJ_PATH          "/org/genivi/NodeResourceMgr"                         /**< Address of the consumer  object       */

#define NRM_NSM_SESSION           "NodeSystemMemorySession" /** Name of NSM session controlled by NRM */

/*****************************************************************************
  TYPE
******************************************************************************/
/** This enum will be used to report the memory status of a cgroup */
typedef enum NrmMemStatus_e_
{
    NrmMemStatus_Normal, /**< Used when the memory of a cgroup is under the soft limit */
    NrmMemStatus_Soft, /**< Used when the memory of a cgroup has exceeded the soft limit */
    NrmMemStatus_Hard, /**< Used when the memory of a cgroup has exceeded the hard limit */
} NrmMemStatus_e;

/** This enum will be used to report the memory status to the NSM */
typedef enum NrmMemSession_e_
{
    NrmMemSession_Normal = 3, /**< Start with the offset of NsmSessionStateActive */
    NrmMemSession_Soft, /**< See ::NrmMemStatus_e */
    NrmMemSession_Hard, /**< See ::NrmMemStatus_e */
} NrmMemSession_e;

/*****************************************************************************
  TYPE
******************************************************************************/
/** This enum will be used for indicating the status of method calls */
typedef enum NrmErrorStatus_e_
{
    NrmErrorStatus_Ok, /**< This value will be used to state that the method worked as expected */
    NrmErrorStatus_Error, /**< This value can be used to state that an error occurred handling the request */
    NrmErrorStatus_UnknownCgroup, /**< This value will be set when the passed string does not correspond to a known cgroup in the system */
}NrmErrorStatus_e;

#ifdef __cplusplus
}
#endif
#endif /* NODE_RESOURCE_MANAGER_H */
