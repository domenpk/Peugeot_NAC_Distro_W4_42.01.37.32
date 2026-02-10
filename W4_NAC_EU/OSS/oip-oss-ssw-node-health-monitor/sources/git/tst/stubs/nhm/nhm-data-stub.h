#ifndef NHM_DATA_STUB_H
#define NHM_DATA_STUB_H

/* NHM - NodeHealthMonitor
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Internal header files                                   */
#include "../../../src/nhm-data.h" /* Original header      */

/* System header files                                     */
#include <glib-2.0/glib.h> /* GLIB for lists, arrays, etc. */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/

extern gboolean     nhm_data_read_node_stub_return;
extern gboolean     nhm_data_write_node_stub_return;
extern gboolean     nhm_data_write_shutdown_flag_stub_return;
extern NhmNodeState nhm_data_read_shutdown_flag_stub_return;
extern gboolean     nhm_data_init_stub_return;
extern gboolean     nhm_data_deinit_stub_return;
extern gboolean     nhm_data_lock_persistence_stub_return;

/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

/* Init/DeInit data access */
gboolean     nhm_data_init_stub               (void);
gboolean     nhm_data_deinit_stub             (void);

/* Write and read node data */
gboolean     nhm_data_read_node_stub          (GPtrArray   *nodeinfo,
                                               const guint  max_lc_cnt);
gboolean     nhm_data_write_node_stub         (GPtrArray   *nodeinfo,
                                               const guint  max_lc_cnt);

/* Shutdown flag handling */
NhmNodeState nhm_data_read_shutdown_flag_stub (void);
gboolean     nhm_data_write_shutdown_flag_stub(NhmNodeState node_state);

/* Free data functions */
void         nhm_data_free_app_stub           (gpointer failed_app);
void         nhm_data_free_lc_stub            (gpointer lc_data);

/* Persistence access locking */
gboolean     nhm_data_lock_persistence_stub   (gboolean nhm_data_lock);

#endif /* NHM_DATA_STUB_H */
