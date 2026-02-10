/**
  \par CM-Info:
  \verbatim
        - %name: vlow_handler.h %
        - %full_filespec: ssw_vlow_handler.h-1.0.0:incl:CSP_WZ#1 %
        - %date_created: Thu Aug 25 19:18:23 2011 %
        - %derived_by: uid65013 %
  \endverbatim

  \file    ssw_vlow_handler.h
  \brief   headerfile which contains the interface description between vlow
           device and userspace-vlow daemon

  \par Responsibility
  - SW-Subsystem:         System Software - SSW
  - SW-Domain:            Operating System
  - Interface Visibility: Protected
  - Package ID:           0x0XX (http://rbg124rc)

  \par change history
  \verbatim
  Date     Author                 Version
  06/20/13 Alexander Streit       Version 2.0.0 - add MTD part selection
                                                - add enhanced status and error information to return value
                                                - Query interface changed to NON-Blocking since all blocking shall be done via read() or select()
                                                - IOCTL for exiting driver added
                                                - IOCTL structure cleanup
                                                - unification of ayschronous and synchronous error handling
                                                - added vlow structure definition
                                                - split of ioctl and flash status values
  05/29/13 M. Buedenbender        Version 1.1.0 - add request replace reason for
                                                  error-handling
  04/03/13 Alexander Streit       Version 1.0.0
  - Initial version

  \endverbatim

  \par Copyright Notice:

  \verbatim
  Copyright (c) Continental AG and subsidiaries 2015

  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.

  \endverbatim
 */

 /** \ingroup SSW_OS */  /* high level group defined in doxygen.h */

/** \defgroup SSW_OS_VLOW VLOW, Internal Interface
 *  \{
 */

/**
  \page SSW_OS_VLOW Content
  \section SSW_OS_VLOW
  The Vlow driver is responsible to store mission critical data in case of an
  power loss to the persistent storage medium.
  The con-op document is available on sharepoint and called
  OIP_SSW_NAND_VLOW_HANDLING.pptx

  \remarks
  all communication to the vlow kernel driver is done via the ioctl() function
  the blocking mechanism is realized via blocking read() calls to the vlow device,
  this has the advantage, that the standard os select() call can be used to sleep
  until an event occured

  \#include <sys/ioctl.h>

  int ioctl(int d, int request, ...);

  see "man 2 ioctl" for details

  \section sec_use Usage
  the vlow interface is solely to be used by the vlow daemon. Since this is a
  kernel interface the kernel coding guidelines are applied:
  see Documentation/CodingStyle.txt

  The vlow driver in kernel gets its interrupt pin from kernel commandline and
  it subscribes to this interrupt.

  The communication to userspace is done via the character device /dev/vlow.

  The daemon has to initialize the VLOW handler
  via the \ref VLOW_IOCTL_INIT; The initialization IOCTL takes two
  PEB-ID's where the actual Vlow data is stored.

  THe following truth table describes the mechanism on how the driver determines the active and standby page:

  B0 | B1 | Bx to   | return value

     |    | be taken|

  -----------------------------------

  E  |  F |  1      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_NONE

  P  |  F |  0      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_FULL

  F  |  E |  0      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_NONE

  F  |  P |  1      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_FULL

  E  |  E |  0      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_NONE

  P  |  E |  0      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_NONE

  E  |  P |  1      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_NONE

  P  |  P |  X      | VLOW_IOCTL_STATUS_BOTH_BLOCKS_PARTIALLY_INITIALIZED, VLOW_REPLACE_REASON_GARBAGE_CONTENT

  F  |  F |  X      | VLOW_IOCTL_STATUS_OK, VLOW_REPLACE_REASON_ALLFULL

  active = ((B1 != 0) && ((B0==0)||(B1==0))) ? 1:0;

  E = Empty
  F = Full
  P = Partially Full

  The VLOW driver ALWAYS leaves the first resvd_pages (see vlow_ioctl_init)  pages of an block untouched for compatibility to UBI or NBA.

  After the init-call the vlow daemon has to do a mmap() call with the vlow_ioctl_init.payloadsize.
  The payload is defined in the structure named vlow_page. It consists of a 4 byte header followed by the vlow data.
  The vlow driver will reject any update request until the vlow header is restored again by the vlow daemon.

  The vlow daemon can either issue a blocking read() of one byte to /dev/vlow or use the select() call to get notified in case of an event.
  Please note that if the select() call has been used one byte has to be read from the /dev/vlow device to acknowledge the recognition of the event.

   The vlow daemon has to do a VLOW_IOCTL_QUERY afterwards.
  See \ref VLOW_IOCTL_QUERY for the events which can occur. It is then up to
  the vlow daemon to react accordingly. The call can also be issued without an prior event
  to retrieve the status of the vlow device.

  Independently whether the vlow daemon was triggered by the vlow driver or it executed an IOCTL it has to

  1) parse the vlow_status structure:

     - The vlow_ioctl_status.status contains the result of the just issued IOCTL.

       The following states are possible sorted by severity:

       a) ::VLOW_IOCTL_STATUS_NOINIT: The vlow driver has already been initialized with a valid set of PEBs so the driver refuses to take the new ones. If the vlow daemon wants to issue a new set of PEB's it has to issue an \ref VLOW_IOCTL_EXIT first.

       b) ::VLOW_IOCTL_STATUS_NOREPLACE: This value is returned in case a Replace operation was triggered but the standby PEB is still empty and valid so the driver rejects the replace request

       c) ::VLOW_IOCTL_STATUS_NOCOMMIT: This is just informational that no commit has been issued since the data already persisted is identical to the currently used data

       d) ::VLOW_IOCTL_STATUS_NOUPDATE: The driver did not issue the update since no data has changed

       e) ::VLOW_IOCTL_STATUS_NOEVENT: The driver has been queried without a prior event, this is just informational

       f) ::VLOW_IOCTL_STATUS_PAYLOADINVALID: The driver rejects the vlow data since the VLOW_MAGIC is overwritten; the vlow daemon has to restore the shm memory

       g) ::VLOW_IOCTL_STATUS_OK: IOCTL issued OK, check replace_reason

       h) ::VLOW_IOCTL_STATUS_PAYLOAD_ECC_ERROR: This is returned on init in case the vlow daemon detected an uncorrectable ECC error. In this case the next older vlow info is used

       i) ::VLOW_IOCTL_STATUS_UNINITIALIZED: This error is returned when an IOCTL is issued to the vlow daemon without having it initialized beforehand.

       j) ::VLOW_IOCTL_STATUS_BOTH_BLOCKS_PARTIALLY_INITIALIZED: This error is returned when two partially filled PEBS are submitted on the INIT ioctl. The driver will then take the block with the least number of entries as the active block and request a replacement on the other block. If both blocks have the same amount of entries the block is chosen randomly


  2) After parsing the status field the vlow daemon has to check the request_replace field

     If the vlow driver receives an replace_reason (see ioctl_status) >  VLOW_REPLACE_REASON_NONE  that an update is required

     Currently, there are the following return states:

      - VLOW_REPLACE_REASON_ALLFULL: Both standby and active PEB are full. Immediate replace of full PEBS required. Vlow daemon has to issue an \ref VLOW_IOCTL_REPLACE with the standby-PEB-ID and discard the old PEB.

      - VLOW_REPLACE_REASON_FULL: in this case the vlow daemon has to issue an \ref VLOW_IOCTL_REPLACE with the standby-PEB-ID and discard the old PEB-ID

      - VLOW_REPLACE_REASON_BAD: in this case the vlow daemon has to issue an \ref VLOW_IOCTL_REPLACE with the standby-PEB-ID and let the nand driver mark the old PEB as BAD

      - VLOW_REPLACE_REASON_DRIVERERROR: in this case the vlow daemon has to issue an \ref VLOW_IOCTL_REPLACE with the standby-PEB-ID and discard the old PEB-ID

      - VLOW_REPLACE_REASON_GARBAGE_CONTENT: in this case the vlow driver detected that on the VLOW_IOCTL_UPDATE ioctl and non empty block has been submitted as replacement

  If data arrives at the vlow daemon it can update the storage of the Vlow
  driver with the IOCTL \ref VLOW_IOCTL_UPDATE. This IOCTL does NOT write directly
  into the Flash but keeps it in an internal buffer which is written to NAND
  only in case of an Vlow event or on an \ref VLOW_IOCTL_COMMIT call. This
  behaviour makes it possible to have the applications update their vlow data
  as often as possible without shortening the lifetime of the NAND flash
  by continous writes.

  (*) PEB stands for Physical Erase Block

  \section sec_integ Integration
    - nothing specific

  \section sec_limit Limitation
    - none

  \par Version Information
   see ssw_vlow_handler.h


 */

#ifndef __OIP_SSW_POWER_VLOW_HANDLER_H__
#define __OIP_SSW_POWER_VLOW_HANDLER_H__

/* vlow handler callback registration */
#define POWER_VLOW_HANDLER_CB_ADD_FIRST    0x80000000
#define POWER_VLOW_HANDLER_CB_ADD_HEAD     0xA0000000
#define POWER_VLOW_HANDLER_CB_ADD_TAIL     0xC0000000
#define POWER_VLOW_HANDLER_CB_ADD_LAST     0xE0000000
#define POWER_VLOW_HANDLER_CB_PRIO_MASK    0x1FFFFFFF

#if IS_ENABLED(CONFIG_CONTI_WATCHDOG_PROXY)
extern int power_vlow_handler_register_cb_ioctl(int (*callback)(unsigned int, unsigned long), int priority);
extern int power_vlow_handler_register_cb_mmap(int (*callback)(struct file *file, struct vm_area_struct *vma), int priority);
extern int power_vlow_handler_unregister_cb_ioctl(int (*callback)(unsigned int, unsigned long));
extern int power_vlow_handler_unregister_cb_mmap(int (*callback)(struct file *file, struct vm_area_struct *vma));
#else
static inline int power_vlow_handler_register_cb(void (*callback)(int), int priority)
{
	return -ENOSYS;
}
static inline int power_vlow_handler_unregister_cb(void (*callback)(int))
{
	return -ENOSYS;
}
#endif

#endif    /* __OIP_SSW_POWER_VLOW_HANDLER_H__ */

