/* NSM - NodeStateManager
 *
 * Implementation of stubs for the persistence client library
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

/* Internal headers                                        */
#include "persistence_client_library-stub.h" /* own header */

/* System header files                                     */
#include <stddef.h> /* NULL                                */
#include <string.h> /* memcpy                              */
#include <glib.h>   /* GLIB for lists, arrays, etc.        */


/*******************************************************************************
*
* Exported variables and constants
*
*******************************************************************************/

int         pclInitLibrary_stub_return    = 0;
gboolean    pclInitLibrary_called         = FALSE;

pclFileOpenControl      pclFileOpenStubControl;
pclFileReadDataControl  pclFileReadDataStubControl;
pclFileCloseControl     pclFileCloseStubControl;
pclFileWriteDataControl pclFileWriteDataStubControl;
pclFileRemoveControl    pclFileRemoveStubControl;
pclKeyReadDataControl   pclKeyReadDataStubControl;

int pclKeyWriteData_stub_return        = 0;
int pclKeyWriteData_stub_WriteVal      = 0;

int      pclDeinitLibrary_stub_return  = 0;
gboolean pclDeinitLibrary_called       = FALSE;

int pclLifecycleSet_stub_return        = 0;

/*******************************************************************************
*
* Interfaces. Exported functions.
*
*******************************************************************************/


/**
 * pclInitLibrary_stub:
 *
 * Stub for pclInitLibrary()
 */
int
pclInitLibrary_stub(const char *appname,
                    int         shutdownMode)
{
  pclInitLibrary_called = TRUE;
  return pclInitLibrary_stub_return;
}


/**
 * pclKeyWriteData_stub:
 *
 * Stub for pclKeyWriteData()
 */
int
pclKeyWriteData_stub(unsigned int ldbid,
                     const char* resource_id,
                     unsigned int user_no,
                     unsigned int seat_no,
                     unsigned char* buffer,
                     int buffer_size)
{
  memcpy(&pclKeyWriteData_stub_WriteVal, buffer, buffer_size);

  return pclKeyWriteData_stub_return;
}

/**
 * pclKeyReadData_stub:
 *
 * Stub for pclKeyReadData()
 */
int pclKeyReadData_stub(unsigned int ldbid,
                        const char* resource_id,
                        unsigned int user_no,
                        unsigned int seat_no,
                        unsigned char* buffer,
                        int buffer_size)
{
  guint ret_idx = 0;
  int   retval  = 0;

  ret_idx = pclKeyReadDataStubControl.counter;
  memcpy(buffer, pclKeyReadDataStubControl.returns[ret_idx].data, buffer_size);
  retval = pclKeyReadDataStubControl.returns[ret_idx].retval;

  pclKeyReadDataStubControl.counter++;

  return retval;
}


/**
 * pclDeinitLibrary_stub:
 *
 * Stub for pclDeinitLibrary()
 */
int
pclDeinitLibrary_stub(void)
{
  pclDeinitLibrary_called = TRUE;
  return pclDeinitLibrary_stub_return;
}


/**
 * pclFileOpen_stub:
 *
 * Stub for pclFileOpen()
 */
int
pclFileOpen_stub(unsigned int  ldbid,
                 const char   *resource_id,
                 unsigned int  user_no,
                 unsigned int  seat_no)
{
  int retval = -1;

  retval = pclFileOpenStubControl.returns[pclFileOpenStubControl.counter];
  pclFileOpenStubControl.counter++;

  return retval;
}


/**
 * pclFileWriteData_stub:
 *
 * Stub for pclFileWriteData()
 */
int
pclFileWriteData_stub(int         fd,
                      const void *buffer,
                      int         buffer_size)
{
  int   retval  = -1;
  guint ret_idx = 0;

  ret_idx = pclFileWriteDataStubControl.counter;
  retval  = pclFileWriteDataStubControl.returns[ret_idx];

  pclFileWriteDataStubControl.counter++;

  return retval;
}


/**
 * pclFileReadData_stub:
 *
 * Stub for pclFileReadData()
 */
int
pclFileReadData_stub(int   fd,
                     void *buffer,
                     int   buffer_size)
{
  guint ret_idx = 0;
  int   retval  = -1;

  ret_idx =  pclFileReadDataStubControl.counter;

  retval = pclFileReadDataStubControl.returns[ret_idx].retval;
  memcpy(buffer,
         pclFileReadDataStubControl.returns[ret_idx].data,
         buffer_size);

  pclFileReadDataStubControl.counter++;

  return retval;
}


/**
 * pclFileRemove_stub:
 *
 * Stub for pclFileRemove()
 */
int
pclFileRemove_stub(unsigned int  ldbid,
                   const char   *resource_id,
                   unsigned int  user_no,
                   unsigned int  seat_no)
{
  guint ret_idx = 0;
  int retval    = 0;

  ret_idx = pclFileRemoveStubControl.counter;
  retval  = pclFileRemoveStubControl.returns[ret_idx];

  pclFileRemoveStubControl.counter++;

  return retval;
}


/**
 * pclFileClose_stub:
 *
 * Stub for pclFileClose()
 */
int
pclFileClose_stub(int fd)
{
  int retval = -1;
  retval = pclFileCloseStubControl.returns[pclFileCloseStubControl.counter];
  pclFileOpenStubControl.counter++;

  return retval;
}

/**
 * pclLifecycleSet_stub:
 *
 * Stub for pclLifecycleSet()
 */
int
pclLifecycleSet_stub(int shutdown)
{
  return pclLifecycleSet_stub_return;
}

