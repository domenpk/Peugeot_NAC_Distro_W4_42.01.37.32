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


/** \defgroup SSW_OS_VLOW_INTERFACE API document
 *  \{
 */

#ifndef __SSW_VLOW_HANDLER_H__
#define __SSW_VLOW_HANDLER_H__

#define SSW_VLOW_HANDLER_INTERFACE_VERSION            (0x02000000u) /*!< \remarks Version of the interface has to be define inside code to allow return over IOCTL */

/** \defgroup VLOW_STATUS vlow_status
 * structure containing the return value from the driver.  
 * In future revisions it might be possible that extended error information is
 * added to the structure
 * currently, there are two values: 0 on success, -1 on error. the errno
 * variable contains extended error information. 
 * possible error values in errno are 
 * EACCESS, ENODEV, ENOMEM, EMFILE, EIO, EFAULT
 * all parameters in the structure are OUT parameters
 *  \{
 */
 
struct vlow_status {
	uint32_t status;                 /*!< IOCTL status code, see VLOW_IOCTL_STATUS_* */
	uint32_t request_replace;        /*!< one block is full and needs to be replaced; see VLOW_REPLACE_REASON_*, always exchange the standby PEB*/
	uint32_t vlow_condition;         /*!< VLOW_CONDITION_VOLTAGE_OK and VLOW_CONDITION_VOLTAGE_LOW */
	uint32_t peb_standby;            /*!< current standby peb id; this is te peb to be replaced in case of request_replace > VLOW_REPLACE_REASON_NONE */
	uint32_t peb_active;             /*!< currently unused: current active peb id - used for debugging purpose, only */
	uint32_t peb_active_page_count;  /*!< currently unused: number of entries in active peb - used for debugging purpose, only */
	uint32_t peb_standby_page_count; /*!< currently unused: number of entries in standby peb - used for debugging purpose, only */
};

/** \defgroup VLOW_IOCTL_STATUS vlow_status
 *  these defines are the values returned in vlow_status.status; detailed description at the values
 *  \{
 */
#define VLOW_IOCTL_STATUS_BOTH_BLOCKS_PARTIALLY_INITIALIZED (-5) /*!< in VLOW_IOCTL_INIT: the driver has detected that both blocks are partially full; it takes the block with the least amount of entries as the active block and requests a replacement of the other block. If both blocks have the same amount of entries the block is chosen randomly */
#define VLOW_IOCTL_STATUS_UNINITIALIZED                     (-4) /*!< the driver has not been initialized and the IOCTL failed; please do an VLOW_IOCTL_INIT before using the driver */
#define VLOW_IOCTL_STATUS_PAYLOAD_ECC_ERROR                 (-3) /*!< in VLOW_IOCTL_INIT: vlow handler encountered an uncorrectable ECC error in payload data and used the next older version */
#define VLOW_IOCTL_STATUS_PAYLOADINVALID                    (-2) /*!< in VLOW_IOCTL_UPDATE: the header of the vlow shm (VLOW_MAGIC) is corrupt the data has not been replaced; the vlow daemon has to restore the proper data and issue the update again */
#define VLOW_IOCTL_STATUS_NOINIT                            (-1) /*!< in VLOW_IOCTL_INIT: vlow handler was already initialized - no init required */
#define VLOW_IOCTL_STATUS_OK                                  0  /*!< operation completed successfully */
#define VLOW_IOCTL_STATUS_NOUPDATE                            1  /*!< in VLOW_IOCTL_UPDATE: new data is same as old data - no update required */
#define VLOW_IOCTL_STATUS_NOEVENT                             2  /*!< in VLOW_IOCTL_QUERY: no event happend - task was woken up by external signal */
#define VLOW_IOCTL_STATUS_NOCOMMIT                            3  /*!< in VLOW_IOCTL_COMMIT: no update occured since the last commit - no commit required */
#define VLOW_IOCTL_STATUS_NOREPLACE                           4  /*!< in VLOW_IOCTL_REUQEST_REPLACE: current standby is empty - no replacement required */
/** \} */

/** \defgroup VLOW_CONDITION this is the vlow condition stored in vlow_status.vlow_condition.
 *   Please note that the VLOW_CONDITION_VOLGATE_HIGH is there but not supported by the implementation yet
 *  \{
 */
#define VLOW_CONDITION_VOLTAGE_OK             0 /*!< The voltage is back to normal again after a Vlow event occured */
#define VLOW_CONDITION_VOLTAGE_LOW            1 /*!< Vlow situation is happening; when voltage returns to normal again the status will change to \ref VLOW_CONDITION_VOLTAGE_OK */
#define VLOW_CONDITION_VOLTAGE_HIGH           2 /*!< Voltage too high condition; this is not yet implemented */ 
 /** \} */

/** \defgroup VLOW_REPLACE_REASON vlow_replace_reason
 *   these defines describe the the reason why a block needs to be replaced in vlow_status.request_replace
 *  \{
 */
#define VLOW_REPLACE_REASON_NONE              0 /*!< No Block needs to be replaced */
#define VLOW_REPLACE_REASON_FULL              1 /*!< The standby-PEB has to be replaced because it is full */
#define VLOW_REPLACE_REASON_BAD               2 /*!< The standby-PEB has to be replaced because it is bad */
#define VLOW_REPLACE_REASON_DRIVERERROR       3 /*!< driver encountered an error; vlow daemon has to replace standby PEB and retry but NOT mark the returned PEB as BAD */
#define VLOW_REPLACE_REASON_ALLFULL           4 /*!< standby peb was full - pebs full; no further vlow data can be written unless a replace happened */
#define VLOW_REPLACE_REASON_GARBAGE_CONTENT   5 /*!< the standby PEB contains garbage data and needs to be replaced */

/** \} */

/** \} */ 

/** \defgroup VLOW shared memory structure
 * This structure contains the definition of the payload of the vlow shared memory
 * The total payload size is returned in the Init-IOCTL within the payload_size variable
 * \{ */

/**  
 * MAGIC for VLOW shared memory structure
 */
#define VLOW_MAGIC (('V')|('L'<<8)|('O'<<16)|('W'<<24))

/**  
 * structure defining the vlow page layout; the size of *priv is returned in the payload_size variable in the init struct
 * usable size in priv = payload_size - sizeof(magic)
 */
struct vlow_page {
	int magic;
	void* priv;
};


/** \} */

/** \defgroup VLOW_IOCTL_INIT VLOW_IOCTL_INIT IOCTL
 *  structure containing parameters for VLOW_IOCTL_INIT call
 * the return of the IOCTL is stored in the status entry \ref VLOW_STATUS
 * the PEB ID's in the structure are the currently active physical
 * eraseblocks in use by the vlow daemon. It is the responsibility of
 * the vlow daemon to store the active peb id's.
 *  \{
 */
struct vlow_ioctl_init {
	struct vlow_status status; /*!< \param [out] the status of the IOCTL call; can be either OK or NOINIT*/
	uint32_t interface_version; /*!< \param [out] interface version */
	uint32_t partition; /*!< \param [in] partition to be used for vlow */
	uint32_t peb_id1; /*!< \param [in] first physical eraseblock used for vlow */
	uint32_t peb_id2; /*!< \param [in] second physical eraseblock number used for vlow */
	uint32_t payloadsize; /*!< \param [out] internal memory size of an Vlow object to be exchanged */
  uint32_t resvd_pages; /*!< \param [out] Number of pages in each block which are not used from page 0 by the vlow driver */
	uint32_t pages_per_block; /*!< \param [out] pages per eraseblock - for debugging, only */
};
/** \} */ 

/** \defgroup VLOW_IOCTL_UPDATE VLOW_IOCTL_UPDATE IOCTL
 * structure containing parameters for VLOW_IOCTL_UPDATE call
 * the return of the IOCTL is stored in the status entry \ref VLOW_STATUS
 *  \{
 */
struct vlow_ioctl_update {
	struct vlow_status status; /*! < the status of the IOCTL call; either ok or noupdate */
};


/** \} */ 

/** \defgroup VLOW_IOCTL_COMMIT VLOW_IOCTL_COMMIT IOCTL
 * structure containing parameters for VLOW_IOCTL_COMMIT call
 * the return of the IOCTL is stored in the status entry \ref VLOW_STATUS
 *  \{
 */
struct vlow_ioctl_commit {
	struct vlow_status status; /*! < the status of the IOCTL call */
};
/** \} */ 

/** \defgroup VLOW_IOCTL_QUERY VLOW_IOCTL_QUERY IOCTL
  * structure containing parameters for VLOW_IOCTL_QUERY call
  * this is a non-blocking call which returns status information from the kernel
  * to the userspace demon
  * the return of the IOCTL is stored in the status entry \ref VLOW_STATUS
 *  \{
 */

struct vlow_ioctl_query {
  struct vlow_status status; /*!< the status of the IOCTL call */
  /* union struct detailing the event may follow, here */
};
/** \} */

/** \defgroup VLOW_IOCTL_REPLACE VLOW_IOCTL_REPLACE IOCTL
 * structure containing parameters for VLOW_IOCTL_QUERY call
 * this is a non-blocking call which returns event information from the
 * kernel to the userspace demon
 * the return of the IOCTL is stored in the 
 * status entry \ref VLOW_STATUS
 *  \{
 */
struct vlow_ioctl_replace {
  struct vlow_status status;
  uint32_t peb_new; /*!< This is the new PEB which replaces the old PEB given
                         in the variable dwPEBold */
  uint32_t peb_old; /*!< This is the old PEB which is to be replaced by the
                         new PEB given in dwPEBnew */
};
/** \} */

/** \defgroup VLOW_IOCTL_EXIT VLOW_IOCTL_EXIT IOCTL
 * structure containing parameters for VLOW_IOCTL_EXIT call
 * this is a call which returns event information from the
 * kernel to the userspace demon. It will block until the vlow_thread exited.
 * the return of the IOCTL is stored in the 
 * status entry \ref VLOW_STATUS
 *  \{
 */
struct vlow_ioctl_exit {
  struct vlow_status status;
};
/** \} */

/** \defgroup _VLOW_IOCTL IOCTL's
 * List of IOCTLs to be used to communicate with vlow device driver
 * the allowed range starts at 0x00 and is limited to 0x7F
 *  \{ 
 */
 
/** \defgroup VLOW_IOCTL_ID's
 * These defines are used to define the IOCTL range used in communication wiht the vlow device
 * \{ */
#define ID_VLOW_IOCTL_FIRST 0x00u /*!< first IOCTL for VLOW device*/
#define ID_VLOW_IOCTL_LAST  0x7Fu /*!< last IOCTL for VLOW device */ 

/** according to Documentation/ioctl-number.txt we have to apply for a unique
  * interface ID on kernel.org. since this is a private driver we just use 0
  * as a default and dont export the header file via the kernel's 
  * include directory. please note that this is subject to change
  * and the GROUP_ID will be updated accordingly 
  */
#define IOCTL_GROUP_ID 0x00 /*!< custom IOCTL Group ID */

/** \} */

/**  
 * List of IOCTL supported by the interface
 * the allowed range starts at ID_VLOW_IOCTL_FIRST
 */
enum 
{
	ID_VLOW_IOCTL_INIT = ID_VLOW_IOCTL_FIRST, /*!< IOCTL to initialize
	                                               the VLOW device     */
	ID_VLOW_IOCTL_UPDATE, /*!< non-blocking IOCTL to update
	                           the Vlow data  */
	ID_VLOW_IOCTL_COMMIT, /*!< non-blocking IOCTL to write the VLOW
	                           data to the flash */
	ID_VLOW_IOCTL_QUERY, /*!< non-blocking IOCTL to query the vlow handler status      */
	ID_VLOW_IOCTL_REPLACE, /*!< non-blocking IOCTL to replace a PEB */
	ID_VLOW_IOCTL_EXIT, /*!< non-blocking IOCTL to de-initialize the vlow handler */
};


 /** VLOW_IOCTL_INIT
 * IOCTL to initialize the vlow device driver. The driver must be initialized by
 * this IOCTL before calling any other IOCTL.
 * all calls prior to VLOW_IOCTL_INIT will fail!
 *
 * \param [in,out] struct vlow_ioctl_init \ref VLOW_IOCTL_COMMIT
 */
#define VLOW_IOCTL_INIT    _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_INIT, struct vlow_ioctl_init)

 /** VLOW_IOCTL_UPDATE
 * IOCTL to update the vlow data in the driver. Please note that this will NOT
 * write to the device but only update the internal buffer
 * this IOCTL will return immediately after execution
 *
 * \param[in,out] struct vlow_ioctl_update \ref VLOW_IOCTL_UPDATE
 */
#define VLOW_IOCTL_UPDATE  _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_UPDATE, struct vlow_ioctl_update)

 /** VLOW_IOCTL_COMMIT
 * IOCTL to write the data from the internal buffer to the flash device.
 * This is to be used to persist the vlow data on regular powerdown
 * this IOCTL will return immediately after execution
 * \param[in,out] struct vlow_ioctl_commit \ref VLOW_IOCTL_COMMIT
 */
#define VLOW_IOCTL_COMMIT  _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_COMMIT, struct vlow_ioctl_commit)

 /** VLOW_IOCTL_REPLACE
 * IOCTL to replace a used PEB with a fresh one.
 * this IOCTL will return immediately after execution
 * \param[in,out] struct vlow_ioctl_replace \ref VLOW_IOCTL_REPLACE
 */
#define VLOW_IOCTL_REPLACE _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_REPLACE, struct vlow_ioctl_replace)

 /** VLOW_IOCTL_QUERY
 * IOCTL to query the vlow handler status (non-blocking - use select/read to wait for events).
 * When the IOCTL returns the event is returned inside the
 * VLOW_IOCTL_QUERY structure
 * \param[in,out] struct vlow_ioctl_query \ref VLOW_IOCTL_QUERY
 */
#define VLOW_IOCTL_QUERY   _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_QUERY, struct vlow_ioctl_query)

 /** VLOW_IOCTL_EXIT
 * IOCTL to de-initialize to vlow handler. The final status of the driver is passed back to the user.
 * \param[in,out] struct vlow_ioctl_query \ref VLOW_IOCTL_QUERY
 */
#define VLOW_IOCTL_EXIT   _IOWR(IOCTL_GROUP_ID, ID_VLOW_IOCTL_EXIT, struct vlow_ioctl_exit)

/** \} */

#endif    /* SSW_VLOW_HANDLER_H */

/** \} */ /*End of SSW VLOW Internal API*/
/** \} */ /*End of SSW VLOW Internal definition*/
