#ifndef NRM_SESSION_MANAGER_H
#define NRM_SESSION_MANAGER_H
/*******************************************************************************
*
* Author: corneliu.manea@continental-corporation.com
*
* Header file of the NodeResourceManager
*
* This header file defines functions needed for Register/Unregister to/from SessionManager
*
* Copyright (C) 2013 Continental Automotive Systems, Inc.
*
* This Source Code Form is subject to the terms of the Mozilla Public License,
* v. 2.0. If a copy of the MPL was not distributed with this file, You can
* obtain one at http://mozilla.org/MPL/2.0/.
*
*******************************************************************************/

/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* Component header files                                   */
#include "../inc/public/NodeResourceMgr.h" /* Session state */

/* System header files                                      */
#include <gio/gio.h>                       /* gdbus         */
#include <glib.h>                          /* gtypes        */


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

gboolean nrm_session_manager_register  (GDBusConnection       *pConnection,
                                        const NrmMemSession_e  eInitialStatus);
gboolean nrm_session_manager_set       (const NrmMemSession_e  eStatus);
gboolean nrm_session_manager_unregister(void);

#endif /* NRM_SESSION_MANAGER_H */
