#ifndef NODERESOURCEMANAGERCONFIG_H_
#define NODERESOURCEMANAGERCONFIG_H_

/* NRM - NodeResourceManager
 *
 * Definitions to load and process the configuration of the NRM.
 *
 * Author: Liviu Ciocanta <liviu.ciocanta@continental-corporation.com>
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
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

/* System header files      */
#include <glib.h> /* gtypes */


/*******************************************************************************
*
* Exported types, constants and defines
*
*******************************************************************************/

/**
 * NrmConfigCommon:
 * @mem_soft_limit: percent
 * @mem_hard_limit: percent
 *
 * The structure combines the configuration for the NRM.
 */
typedef struct
{
  guint               mem_soft_limit;
  guint               mem_hard_limit;
} NrmConfig;


/*******************************************************************************
*
* Exported functions (see implementation for description)
*
*******************************************************************************/

NrmConfig*    nrm_config_load(void);
void          nrm_config_free(NrmConfig *cfg);

#endif
