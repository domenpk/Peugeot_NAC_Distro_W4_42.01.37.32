#ifndef OIP_SSW_OS_SHM_ACCESS_H
#define OIP_SSW_OS_SHM_ACCESS_H

/** header
 * Copyright (c) Continental AG and subsidiaries 2015
 * Author: klaus.toscher@continental-corporation.com
 *
 * Header file used by clients of shared memory driver to get access to
 * dedicated files.\n
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Date		Author		Version Reason
 * 07-dec-2015	K. Toscher	1.0.0	Creation
 * 16-dec-2015	S. Moldoveanu	1.0.0	Rework ioctl handling
 * 13-jan-2016	K.Toscher	1.0.0	remove several functionality
 * - remove functions for access from kernel space
 * - remove IOCTLs
 * .
 * 29-jan-2016	K.Toscher	1.0.1	rework docu,
 * - add doxy tags
 * - adapt interface version desc.
 * .
 */
 
/** \ingroup SSW_OS */

/** \defgroup SSW_OS_SHM_ACCESS Shared Memory Access
 * The driver offers std. linux kernel functionality which is available for
 * proc filesystem entries. These are flock, mmap but not unlink and
 * seek.\n
 * The following defines offer additional functionality via Ioctl() to the
 * files offered in virtual file system.\n
 * Additional IOCTLs offer functionality to:
 * - mark the file as to be deleted (freeing of memory)
 * - get the maximum reserved file size in byte
 * .
 *  \{
 */
#include <linux/ioctl.h>

/** \defgroup SSW_OS_SHM_ACCESS_DEFINES Defines
 *  \{
 */

/** Interface version
 * byte wise meaning for major, minor,	patch, release e.g. v1.0.0.0, last byte
 * is always equal 0 for release versions.
 */
#define IF_VERSION_OS_SHM_ACCESS	0x01000000u

/** Shared Memory Access Path Prefix
 * The shared memory driver will create the file with a dedicated name. This
 * filename is equal to the struct member toc_img_content.name
 * \b oip-ssw-boot-img-toc.h. If e.g. a client wants to use the container 
 * \b \<name_of_file\>, it should open the path:
 * SHM_ACCESS_PATH"<name_of_file>".
 */
#define SHM_ACCESS_PATH			"/proc/oip/ssw/shm_access/"

/** Shared Memory Ioctl Magic
 * This Magic Number assures that Ioctls are unique.
 */
#define SHM_ACCESS_MAGIC		('S' | 'M')

/** Ioctl to trigger 'Delete' activity for dedicated shared memory files
 * Some entries from ::SHM_ACCESS_PATH path offer this Ioctl to delete
 * itself after usage.\n
 * In this case the Shared Memory driver removes the dedicated entry in /proc
 * file system.\n
 * The ioctl takes no input parameters.\n
 * \return 0 in case of success and a negative value in case of error.
 * \retval -EACCES this ioctl isn't supported for this file
 *
 * example:\n
 * \code
 * ioctl(fd, SHM_ACCESS_IOCTL_DELETE);
 * \endcode
 */
#define SHM_ACCESS_IOCTL_DELETE _IO(SHM_ACCESS_MAGIC, 1)

/** Ioctl to get the maximum reserved size of an entry from ::SHM_ACCESS_PATH.
 * All entries from ::SHM_ACCESS_PATH path support this Ioctl.\n
 * \param[out] uint32_t* call returns maximum reserved file size in byte
 * \return 0 in all cases, because all files have a valid size.
 *
 * example:\n
 * \code
 * ioctl(fd, SHM_ACCESS_IOCTL_GET_SIZE, pSize);
 * \endcode
 */
#define SHM_ACCESS_IOCTL_GET_SIZE _IOR(SHM_ACCESS_MAGIC, 2, uint32_t)

/** \} */	/* defgroup SSW_OS_SHM_ACCESS_DEFINES */
/** \} */	/* defgroup SSW_OS_SHM_ACCESS */

#endif	/* OIP-SSW-OS-SHM-ACCESS_H */
