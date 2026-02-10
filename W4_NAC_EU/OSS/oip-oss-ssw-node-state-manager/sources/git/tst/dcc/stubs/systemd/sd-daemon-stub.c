/* NSM - NodeStateManager
 *
 * Implementation of stubs for the sd daemon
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

/* Component header files */
#include "sd-daemon-stub.h"    /* Header of stub sd daemon */

/* System header files */
#include <gio/gio.h>
#include <systemd/sd-daemon.h> /* Header of real sd daemon */
#include <systemd/sd-login.h>  /* Header of real sd-login  */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

gboolean  sd_notify_stub_called       = FALSE;
char     *sd_notify_stub_state        = NULL;
char     *sd_pid_get_unit_stub_unit   = NULL;
int       sd_pid_get_unit_stub_return = 0;


/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/

/**
 * sd_notify_stub:
 *
 * Stub for sd_notify()
 */
int
sd_notify_stub(int         unset_environment,
               const char *state)
{
  sd_notify_stub_called = TRUE;
  sd_notify_stub_state = (char*)state;

  return 0;
}


/**
 * sd_pid_get_unit_stub:
 *
 * Stub for sd_pid_get_unit()
 */
int
sd_pid_get_unit_stub(pid_t   pid,
                     char  **unit)
{
  *unit = sd_pid_get_unit_stub_unit;
  return sd_pid_get_unit_stub_return;
}
