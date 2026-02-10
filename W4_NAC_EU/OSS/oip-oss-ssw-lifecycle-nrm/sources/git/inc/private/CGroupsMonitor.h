#ifndef CGROUPS_MONITOR_H
#define CGROUPS_MONITOR_H
/*******************************************************************************
*
* Author: corneliu.manea@continental-corporation.com
*
* Header file of the NodeResourceManager
*
* This header file defines functions and datatypes needed for CGroups access
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* This Source Code Form is subject to the terms of the Mozilla Public License,
* v. 2.0. If a copy of the MPL was not distributed with this file, You can
* obtain one at http://mozilla.org/MPL/2.0/.
*
*******************************************************************************/

#include "../inc/public/NodeResourceMgr.h"
#include <glib.h>            /* gtypes        */
#include <dlt.h>

#define MEM_SOFT_LIMIT_PERCENT 65
#define MEM_HARD_LIMIT_PERCENT 90

DLT_IMPORT_CONTEXT(NrmiCtx)

/* dus functions */
gboolean nrm_send_cgroup_memory_usage_signal( const gchar * strGrpName, NrmMemStatus_e eMemStatus );
gboolean nrm_send_node_usage_signal( NrmMemStatus_e eMemStatus );
gboolean nrm_is_monitoring_done( void );
void     nrm_log_str( char* strLog, char* strHeader, DltLogLevelType logType  );
/* cgroup functions */
gboolean cgm_start_cgroups_monitor( void );
NrmErrorStatus_e cgm_get_group_memory_status( const gchar * strCGroupName, guint32 * pCurrentUsage, NrmMemStatus_e* pMemoryStatus );
NrmErrorStatus_e cgm_get_group_processor_usage( const gchar * strCGroupName, uint64_t *pUserTime, uint64_t *pSystemTime);
gboolean cgm_mem_set_hard_limit(const guint32 hardlim);
gboolean cgm_mem_set_soft_limit(const guint32 softlim);

#define MAX_LOG_SIZE  128u

#endif /*CGROUPS_MONITOR_H */
