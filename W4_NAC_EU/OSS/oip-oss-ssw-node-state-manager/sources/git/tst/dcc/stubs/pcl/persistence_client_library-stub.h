/* NSM - NodeStateManager
 *
 * Definition of stubs for the persistence client library
 *
 * Author: Jean-Pierre Bogler <Jean-Pierre.Bogler@continental-corporation.com>
 *
 * Copyright (C) 2013 Continental Automotive Systems, Inc.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */

#ifndef PERSISTENCE_CLIENT_LIBRARY_STUB_H
#define PERSISTENCE_CLIENT_LIBRARY_STUB_H


/*******************************************************************************
*
* Header includes
*
*******************************************************************************/

/* System header files                            */
#include <glib.h> /* GLIB for lists, arrays, etc. */


/*******************************************************************************
*
* Exported variables, constants and defines
*
*******************************************************************************/


/**
 * The structure is used to set up multiple returns of pclKeyReadData_stub() in
 * a call stack.
 * @retval: Return value of pclKeyReadData_stub().
 * @data:   Data copied by pclKeyReadData_stub().
 */
typedef struct
{
  int            retval;
  unsigned char *data;
} pclKeyReadDataReturn;

/**
 * The structure is used to set up multiple returns of pclKeyReadData_stub() in
 * a call stack.
 * @counter:  Counter to determine which returns[] value to use. Increased after
 *            every call to pclKeyReadData_stub(). Reset by the tester if a
 *            new call sequence begins.
 * @data:     Array of pointers to the data, which is returned by a call to
 *            pclKeyReadData_stub().
 */
typedef struct
{
  guint                 counter;
  pclKeyReadDataReturn *returns;
} pclKeyReadDataControl;

/**
 * The structure is used to set up multiple returns of pclFileReadData_stub() in
 * a call stack.
 * @counter:  Counter to determine which data[] value to use. Increased after
 *            every call to pclFileReadData_stub(). Reset by the tester if a
 *            new call sequence begins.
 * @data:     Array of pointers to the data, which is returned by a call to
 *            pclFileReadData_stub().
 */
typedef struct
{
  int            retval;
  unsigned char *data;
} pclFileReadDataReturn;


/**
 * The structure is used to set up multiple returns of pclFileReadData_stub() in
 * a call stack.
 * @counter:  Counter to determine which returns[] value to use. Increased after
 *            every call to pclFileReadData_stub(). Reset by the tester if a
 *            new call sequence begins.
 * @data:     Array of pointers to the data, which is returned by a call to
 *            pclFileReadData_stub().
 */
typedef struct
{
  guint                  counter;
  pclFileReadDataReturn *returns;
} pclFileReadDataControl;


/**
 * The structure is used to set up multiple returns of pclFileOpenControl() in
 * a call stack.
 * @counter:  Counter to determine which data[] value to use. Increased after
 *            every call to pclFileOpenControl(). Reset by the tester if a
 *            new call sequence begins.
 * @returns:  Array of pointers to the values returned by a call to
 *            pclFileOpenControl().
 */
typedef struct
{
  guint  counter;
  int   *returns;
} pclFileOpenControl;


/**
 * The structure is used to set up multiple returns of pclFileWriteData() in
 * a call stack.
 * @counter:  Counter to determine which returns[] value to use. Increased after
 *            every call to pclFileWriteData(). Reset by the tester if a
 *            new call sequence begins.
 * @returns:  Array of pointers to the values returned by a call to
 *            pclFileWriteData().
 */
typedef struct
{
  guint  counter;
  int   *returns;
} pclFileWriteDataControl;

/**
 * The structure is used to set up multiple returns of pclFileRemove() in
 * a call stack.
 * @counter:  Counter to determine which returns[] value to use. Increased after
 *            every call to pclFileRemove(). Reset by the tester if a new call
 *            sequence begins.
 * @returns:  Array of pointers to the values returned by a call to
 *            pclFileClose().
 */
typedef struct
{
  guint  counter;
  int   *returns;
} pclFileRemoveControl;

/**
 * The structure is used to set up multiple returns of pclFileOpenControl() in
 * a call stack.
 * @counter:  Counter to determine which returns[] value to use. Increased after
 *            every call to pclFileClose(). Reset by the tester if a new call
 *            sequence begins.
 * @returns:  Array of pointers to the values returned by a call to
 *            pclFileClose(). If returns is NULL, pclFileClose() will always
 *            return -1. Otherwise returns[x] will be returned.
 */
typedef struct
{
  guint  counter;
  int   *returns;
} pclFileCloseControl;


extern int                     pclInitLibrary_stub_return;
extern gboolean                pclInitLibrary_called;

extern int                     pclKeyWriteData_stub_return;
extern int                     pclKeyWriteData_stub_WriteVal;
extern pclKeyReadDataControl   pclKeyReadDataStubControl;

extern pclFileOpenControl      pclFileOpenStubControl;
extern pclFileReadDataControl  pclFileReadDataStubControl;
extern pclFileWriteDataControl pclFileWriteDataStubControl;
extern pclFileCloseControl     pclFileCloseStubControl;
extern pclFileRemoveControl    pclFileRemoveStubControl;

extern int                     pclDeinitLibrary_stub_return;
extern gboolean                pclDeinitLibrary_called;
extern int                     pclLifecycleSet_stub_return;

/*******************************************************************************
*
* Exported functions
*
*******************************************************************************/

int pclInitLibrary_stub  (const char    *appname,
                          int            shutdownMode);
int pclKeyWriteData_stub (unsigned int   ldbid,
                          const char    *resource_id,
                          unsigned int   user_no,
                          unsigned int   seat_no,
                          unsigned char *buffer,
                          int            buffer_size);
int pclKeyReadData_stub  (unsigned int   ldbid,
                          const char    *resource_id,
                          unsigned int   user_no,
                          unsigned int   seat_no,
                          unsigned char *buffer,
                          int            buffer_size);

int pclFileOpen_stub     (unsigned int  ldbid,
                          const char   *resource_id,
                          unsigned int  user_no,
                          unsigned int  seat_no);
int pclFileWriteData_stub(int           fd,
                          const void   *buffer,
                          int           buffer_size);
int pclFileReadData_stub (int           fd,
                          void         *buffer,
                          int           buffer_size);
int pclFileRemove_stub   (unsigned int  ldbid,
                          const char   *resource_id,
                          unsigned int  user_no,
                          unsigned int  seat_no);
int pclFileClose_stub    (int           fd);

int pclDeinitLibrary_stub(void);

int pclLifecycleSet_stub(int shutdown);

#endif /* PERSISTENCE_CLIENT_LIBRARY_STUB_H */
