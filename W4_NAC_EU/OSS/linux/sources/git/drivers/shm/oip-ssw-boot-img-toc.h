#ifndef OIP_SSW_BOOT_IMG_TOC_H
#define OIP_SSW_BOOT_IMG_TOC_H
/**
 * Copyright (c) Continental AG and subsidiaries 2015
 * Author: klaus.toscher@continental-corporation.com
 *
 * Header file used by proprietary bootloader to define Table Of Content (TOC)
 * which describes:\n
 * - the preloaded images in ram
 * - some additional info needed by the shared memory driver
 *
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 * Date		Author		Version Reason
 * 15-dec-2015	Klaus Toscher	1.0.0	Creation
 * 29-jan-2016	Klaus Toscher	1.0.0	Add define for struct version
 *
 */
/** \ingroup SSW_BOOT */
/** \defgroup SSW_BOOT_BL_IMG_TOC Table Of Content (TOC) Of Preloaded Images
 *  \{
 */

/** \page SSW_BOOT_BL_IMG_TOC Concept Of Table Of Context (for shared mem. drv.)
 * The bootloader is responsible to preloads all images needed by the shared
 * into the ram. The images are described in a Table Of Content (TOC), which
 * is created by the boot loader via startup\n
 * The detailed description of the shared memory TOC can be found here:
 *
 \verbatim
      MEMORY DUMP (after bootloader finished)
      [shm prep drv copies the perm. and temp. areas into reserved kernel
      memory areas which are already under control of kernel mem mgmt.
      allocated by kalloc()]
   +------------> +-------------------+  --+
   |              |       img[n]      |    |
   |              |     temporary     |    |
   |              |-------------------|     >   -- temporary images: (n-m)
   |              |-------------------|    |       should be freed by
   |              |      img[m+1]     |    |       client after usage
   |              |     temporary     |    |
   | +----------> +-------------------+  --+
   ~ ~            ~                   ~           ~ can also be contiguous
   | | +--------> +-------------------+  --+
   | | |          |       img[m]      |    |
   | | |          |     permanent     |    |
   | | |          |-------------------|     >   -- permanent images: (m)
   | | |          |-------------------|    |       infinite usage
   | | |          |       img[1]      |    |
   | | |          |     permanent     |    |
   | | |          |-------------------|  - |
   | | |          |        TOC        |    |    <--- sizeof(TOC) <=> sizeof ..
   | | | +------> +-------------------+  --+   [toc_desc + n * toc_image_cont.]
   | | | |
   | | | |
   | | | |
   | | | |
   | | | |       detailed view into TOC
   | | | |      TOC is part of temp. or perm. area
   | | | |
   | | | |       TOC (detailed content):
   | | | |        +-------------------+
   | | | |        |  TOC desc.img[n]  | - TOC desc.image[n]
   | | | |        |-------------------|
   | | | |        |                   |
   | | | |        |        ...        |
   | | | |        |                   |
   | | | |        |-------------------|
   | | | |        |  TOC desc.img[2]  | - TOC desc.image[2]
   | | | |        |-------------------|
   | | | |        |  TOC desc.img[1]  | - TOC desc.image[1]
   | | | |        |-------------------|
   | | | +------< |  perm-area-start  |
   | | +-|------< |  perm-area-end    |
   | +---|------< |  temp-area-start  |
   +-----|------< |  temp-area-end    |
         |        |  TOC desc.common  | - TOC desc.common
         +------< +-------------------+   <----- DTS: chosen/exchg-data-toc


 \endverbatim
 */

/** \defgroup SSW_BOOT_BL_IMG_TOC_DEFINES TOC Defines
 *  \{
 */

/** Interface Version
 * byte wise meaning for major, minor, patch, release e.g. <=> v1.0.0.0
 * last byte is always equal 0 for release version
 */
#define IF_VERSION_BOOT_IMG_TOC		0x01000100u

/** TOC Struct Version
 * byte wise meaning for major, minor, patch, release e.g. <=> v1.0.0.0
 * last byte is always equal 0 for release version.
 */
#define STRUCT_VERSION_BOOT_IMG_TOC	0x01000000u

/** Magic to identify TOC header in ram */
#define TOC_DESC_MAGIC			0x92340ac2u


/** Path prefix to 'chosen' tag in DTB */
#define DTB_PATH_PREFIX			"/proc/device-tree"

/** Start address to toc (\ref size_t) */
#define SHM_DATA_BL_TOC_NAME		"chosen"

/** Start address to toc (\ref size_t) */
#define SHM_DATA_BL_TOC_PROP		"exchg-data-toc"

/** \} */  /* defgroup SSW_BOOT_BL_IMG_TOC_DEFINES */

#ifdef __GENERIC__
/** map STRING_TYPE to ssw_types str_t typedef */
#define STRING_TYPE	str_t

#else

/** map STRING_TYPE to ANSI C standard type 'char' */
#define STRING_TYPE	char

/** To be used by kernel only; will be set in ftd.c and read in main.c */
extern size_t __initdata toc_addr_dtb;
#endif


/** \defgroup SSW_BOOT_BL_MULTI_IMG_STRUCTS TOC Structs
  * \note Prerequisite for using the following structs:\n
  * - kernel space: \#include <linux/types.h>
  * - bootloader  : \#include "ssw_types.h"
  *  \{
  */

/** common part of Table Of Context (TOC) descriptor
  * This descriptor contains the common part of the TOC.
  */
struct toc_desc {
	/** magic to identify this toc desc., refer to ::TOC_DESC_MAGIC */
	uint32_t	magic;

	/** version number of this struct
	 * the struct version offered by bootloader has to be equal to the one
	 * of this header ::STRUCT_VERSION_BOOT_IMG_TOC */
	uint32_t	version;

	 /** number of embedded images
	  * needed by shared memory driver */
	uint32_t	num_of_imgs;

	/** start address of permanent image area in ram */
	size_t		perm_area_addr_start;

	/** first address outside permanent image area in ram */
	size_t		perm_area_addr_end;

	/** start address of temporary image area in ram */
	size_t		temp_area_addr_start;

	/** first address outside temporary image area in ram */
	size_t		temp_area_addr_end;

	/** reserved padding area for further extensions, don't touch */
	uint32_t	pad32[4];
};

/** typedef for struct toc_desc
 * formal definition caused by SCC requirements in proprietary src code
 */
typedef struct toc_desc toc_desc_s;


/** struct inside toc which describes the image content
 * The struct describes the content of images already preloaded in boot loader
 * context. The values are filled during copying activity. Shared Memory Driver
 * gets all necessary image related info from this struct.
 */
struct toc_img_content {
	/** start address of image in ram */
	size_t		addr_start;

	/** first addr outside max. reserved image area in ram */
	size_t		addr_end;

	/** fixed size NUL ('\0') terminated string
	 * avoids proprietrary coding rules, but this is accepted here.
	 * (kernel knows no typedef usable for ASCII stings)
	 */
	STRING_TYPE	name[24];

	/** access rights mode x1, x2, owner:rwx group:rwx other:rwx */
	uint32_t	acc_rght_mode;

	/** access rights: user id, system wide setting, pls. align */
	uint32_t	acc_rght_uid;

	/** access rights: group id, system wide setting, pls. align */
	uint32_t	acc_rght_gid;

	/** reserved padding 32bit area for further extensions, don't touch */
	uint32_t	pad32[3];
};

/** typedef for struct toc_img_content
 * formal definition caused by SCC requirements in proprietary src code
 */
typedef struct toc_img_content	toc_img_content_s;

/** common toc definition
 * The common TOC consists of a common toc descriptor and \b num_of_images
 * ::toc_img_content structs (array), which contain all image related
 * properties.
 */

struct toc {
	struct toc_desc		desc;
	struct toc_img_content	content[0];
};

/** typedef for struct toc
 * Formal definition caused by SCC requirements in proprietary src code.
 * Don't usage in kernel context to avoid kernel coding conventions violations.
 */
typedef struct toc		toc_s;

/** \} */	/* defgroup SSW_BOOT_BL_IMG_TOC_STRUCTS */
/** \} */	/* defgroup SSW_BOOT_BL_IMG_TOC */

#endif /* OIP_SSW_BOOT_IMG_TOC_H */
