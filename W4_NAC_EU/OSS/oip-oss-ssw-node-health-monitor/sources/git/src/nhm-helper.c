/* NHM - NodeHealthMonitor
 *
 * Copyright (C) 2014 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 */

/**
 * SECTION: nhm-helper
 * @title: NodeHealthMonitor (NHM) helper functions
 * @short_description: Functions commonly used by NHM
 *
 * The section implements common tasks of in NHM in separate functions.
 */


/******************************************************************************
*
* Header includes
*
******************************************************************************/

/* Component header files             */
#include "nhm-helper.h" /* own header */

/* System header files                */
#include <dlt.h>        /* DLT trace  */
#include <glib.h>       /* Use GTypes */


/******************************************************************************
*
* Exported global variables and constants
*
******************************************************************************/

/* Context for Log'n'Trace */
DLT_DECLARE_CONTEXT(nhm_helper_trace_ctx)


/******************************************************************************
*
* Interfaces. Exported functions.
*
******************************************************************************/

/**
 * nhm_helper_str_in_strv:
 * @str:    String that is searched
 * @strv:   String array in which to search string
 * @return: %TRUE:  The string array contains the string.
 *          %FALSE: String is not in array.
 *
 * The function checks if a passed string is within the passed string array.
 */
gboolean
nhm_helper_str_in_strv(const gchar *str,
                       gchar       *strv[])
{
  gboolean retval = FALSE;
  guint    idx    = 0;

  if(strv != NULL)
  {
    for(idx = 0; (idx < g_strv_length(strv)) && (retval == FALSE); idx++)
    {
      retval = (g_strcmp0(str, strv[idx]) == 0);
    }
  }
  else
  {
    retval = FALSE;
  }

  return retval;
}


/**
 * nhm_helper_strv_foreach:
 * @strv:      String array. May be NULL.
 * @cb:        Callback, called for each string in @strv. Must not be NULL.
 * @user_data: Userdata passed to each callback.
 *
 * The function calls the callback @cb for each string in the array @strv (in
 * case it is not NULL).
 */
void
nhm_helper_strv_foreach(gchar                  *strv[],
                        NhmHelperStrvForEachCb cb,
                        gpointer               user_data)
{
  guint str_idx = 0;

  if(strv != NULL)
  {
    for(str_idx = 0; strv[str_idx] != NULL; str_idx++)
    {
      cb(strv[str_idx], user_data);
    }
  }
}
