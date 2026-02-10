/**
  \par CM-Info:
  \verbatim
        - %name: mxc_src.h %
        - %full_filespec: mxc_src.h-1.0.0:incl:CSP_WZ#1 %
        - %date_created: Thu Aug 25 19:18:23 2011 %
        - %derived_by: uid65013 %
  \endverbatim

  \file    mxc_src.h
  \brief   headerfile which contains the interface description for the 
           mx6's system reset controller (SRC) driver.

  \par Responsibility
  - SW-Subsystem:         System Software - SSW
  - SW-Domain:            Operating System
  - Interface Visibility: Protected
  - Package ID:           not required

  \par change history
  \verbatim
  Date     Author                 Version  
  04/03/13 Alexander Streit       Version 1.0.0 
  - Initial version

  \endverbatim

  \par Copyright Notice:
  \verbatim
  Copyright (C) 2008-2013
  Continental Automotive GmbH
  Alle Rechte vorbehalten. All Rights Reserved.
  The reproduction, transmission or use of this document or its contents is
  not permitted without express written authority.
  Offenders will be liable for damages. All rights, including rights created
  by patent grant or registration of a utility model or design, are reserved.

 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2 of the License

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License along
 with this program; if not, write to the Free Software Foundation, Inc.,
 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
  \endverbatim
 */

/** \ingroup SSW_OS */  /* high level group defined in doxygen.h */

/** \defgroup SSW_OS_SRC System reset controller driver
 *  \{
 */
 
/**
  \page SSW_OS_SRC Content
  \section SSW_OS_SRC
  The System reset controller driver provides an interface of reading its registers via IOCTL or sysfs
  Altering of these registers is not implemented
 
  \remarks
  The information provided by the driver can be obtained via
  IOCTL, ProcFs or Sysfs
  
  \#include <sys/ioctl.h>

  int ioctl(int d, int request, ...);

  see "man 2 ioctl" for details
 
  \section sec_use Usage
  Since this is a kernel interface the kernel coding guidelines are applied: 
  see Documentation/CodingStyle.txt

  In the following section the three methods to retreive information from the SRC driver are shown
  

  1) ProcFS

  The driver exports the bootmode information in readable form via ProcFS. The purpose of this interface is to provide a quick overview
  of the boot settings for the developer.

  It creates a file called /proc/oip/bootconfig

  This file contains in readable form:
  - The bootmode (see bootmode enum)
  - The Security state (see security settings) 
  - The Boot device ( see boot_device)
  - The SBMR1+SBMR2 register values which contain detailed information about the boot configuration. See iMX6Q Datasheet rev C, Section 63.6 "SRC Memory Map/Register Definition" for details

  Example Output:
  \code   
  cat /proc/oip/bootconfig
    Bootmode: INTERNAL
    Security: OPEN
    Boot Device: SD
    SBMR1: 0x00001040
    SBMR2: 0x02000001
  \endcode

  2) SysFS

  This is (since Kernel 2.6) the "standard" way of providing Kernel information to User-space applications and especially shell-scripts
  The driver creates an subdirectory for the device-class mxc-src.

  Inside this directory the driver creates the following entries:
  - bootdevice
  - bootmode
  - sbmr1
  - sbmr2
  - secureboot

  
  The user can "cat" each of these entries and get the textual information like it is accumulated in the /proc entry (see 1)).

  Example:
  \code
   cat /sys/class/mxc_src/mxc_src/bootmode
   INTERNAL

   cat /sys/class/mxc_src/mxc_src/bootdevice
   SD


   cat /sys/class/mxc_src/mxc_src/secureboot
   OPEN
   
   cat /sys/class/mxc_src/mxc_src/sbmr1
   0x1040

   cat /sys/class/mxc_src/mxc_src/sbmr2

   0x2000001
   \endcodecat 

   3) The user can also obtain the above mentioned information via IOCTL. Therefore the driver offers an IOCTL_SRC_BOOTCONFIG ioctl
   which returns the src_bootconfig_data structure. Additionally, it is possible to read the complete register range
   of the SRC controller via IOCTL_SRC_STATUS:

   Example:
  \code 
    int main(int argc, char* argv[]) 
    {  
      int fd = open("/dev/mxc_src", O_RDWR);
      int retval=0;
      
      if(fd==-1) {
        perror("open(/dev/mxc_src) failed");       
        retval = -1;
      }
      else
      {
       struct src_bootconfig_data bootcfg_data;
       retval = ioctl(fd, IOCTL_SRC_BOOTCONFIG, &bootcfg_data);
       if(retval==-1) {
          perror("ioctl IOCTL_SRC_BOOTCONFIG failed");
       }
       else
       {
          dump_bootcfg_data(&bootcfg_data);
       }
      }
      if (fd>=0)
      {
       close(fd);
      }
      return 0;
    }
  \endcode   

  \section sec_integ Integration
    - nothing specific 
 
  \section sec_limit Limitation
    - none
 
  \par Version Information
   see mxc_src.h
 
 
 */

#ifndef __MXC_SRC_H__
#define __MXC_SRC_H__

/** \defgroup SSW_OS_SRC_API API documentation
 *  \{
 */

/* registers */
#define SRC_SCR				0x00
#define SRC_SBMR1			0x04
#define SRC_SRSR			0x08
#define SRC_SAIAR_RSVD1			0x0c
#define SRC_SAIRAR_RSVD2		0x10
#define SRC_SISR			0x14
#define SRC_SIMR			0x18
#define SRC_SBMR2			0x1C
#define SRC_GPR1			0x20
#define SRC_GPR2			0x24
#define SRC_GPR3			0x28
#define SRC_GPR4			0x2C
#define SRC_GPR5			0x30
#define SRC_GPR6			0x34
#define SRC_GPR7			0x38
#define SRC_GPR8			0x3C
#define SRC_GPR9			0x40
#define SRC_GPR10			0x44

/* bits in SRC_SCR */
#define	BP_SRC_SCR_WARM_RESET_ENABLE	0
#define BP_SRC_SCR_SW_GPU_RST		1
#define BP_SRC_SCR_SW_VPU_RST		2
#define BP_SRC_SCR_SW_IPU1_RST		3
#define BP_SRC_SCR_SW_OPEN_VG_RST	4
#define BP_SRC_SCR_SW_IPU2_RST		12
#define BP_SRC_SCR_CORE0_RST		13
#define BP_SRC_SCR_CORE1_RST		14
#define BP_SRC_SCR_CORES_DBG_RST	21
#define BP_SRC_SCR_CORE1_ENABLE		22

/** MXC_SRC_INTERFACE_VERSION - Driver version
 * if most significant byte changes only in case of incompatible interface 
 * The lower significant byte is equal 0 for released version only
 */
#define MXC_SRC_INTERFACE_VERSION            (0x01000000u)

/** \defgroup src_boot_mode Boot Mode
 * This enumeration lists all possible bootmodes of the iMX6 application processor
 * \{ */

enum src_boot_mode {
    BOOTMODE_FUSES, /*!< The bootmode is defined by the fuses */
    BOOTMODE_SERIAL, /*!< The system will boot via UART1 */
    BOOTMODE_INTERNAL, /*!< The bootmode is defined by GPIO pins which are sampled on startup */
    BOOTMODE_RESERVED, /*!< FSL internal use only */
    BOOTMODE_INVALID, /*!< An unknown bootmode occured; this is an error */
    BOOTMODE_NUM = BOOTMODE_INVALID, /*!< Number of entries in enum */
};
/** \} */

/** \defgroup src_boot_device Boot Device
 * This enumeration lists all possible bootmodes of the iMX6 application processor
 * \{ */
enum src_boot_device {
        WEIM_NOR_BOOT, /*!< The system is booted from parallel NOR */
        ONE_NAND_BOOT, /*!< The system is booted from Samsung OneNAND(TM) */
        PATA_BOOT, /*!< The system is booted from Parallel ATA */
        SATA_BOOT, /*!< The system is booted via Serial ATA  */
        I2C_BOOT, /*!< The system is booted via I2C EEPROM */
        SPI_NOR_BOOT, /*!< The system is booted via SPI NOR */
        SD_BOOT, /*!< The system is booted via SD Card */
        MMC_BOOT, /*!< The system is booted via eMMC */
        NAND_BOOT, /*!< The system is booted via NAND */
        UNKNOWN_BOOT, /*!< The system is booted from an unknown source, this is an error */
        BOOT_DEV_NUM = UNKNOWN_BOOT, /*!< Number of entries in enum */
};
/** \} */

/** \defgroup src_security_settings Security Settings
 * This enumeration lists the current eFUSE security state of the iMX6 application processor
 * \{ */
enum src_security_settings {
    SECURITY_RSVD, /*!< This is an internal Mode used by FSL in production */
    SECURITY_OPEN, /*!< The system is in non-secure mode */
    SECURITY_CLOSED, /*!< The system is in secure mode */
    SECURITY_INVALID, /*!< The system is in an unknown state, this is an error */
    SECURITY_SETTINGS_NUM = SECURITY_INVALID, /*!< Number of entries in enum */
};
/** \} */

/** \defgroup src_bootconfig_data BootConfig Data
 * This structure is returned from the IOCTL_SRC_BOOTCONFIG ioctl
 * \{ */
struct src_bootconfig_data {
        unsigned int boot_mode; /*!< The bootmode, see \ref src_boot_mode */
        unsigned int boot_dev; /*!< The bootdevice, see \ref src_boot_device */
        unsigned int security; /*!< The security settings, see \ref src_security_settings */
        unsigned int sbmr1; /*!< The value of the SRC.SBMR1 register, see iMX6 Datasheet rev C, Section 63.6 "SRC Memory Map/Register Definition" for details */
        unsigned int sbmr2; /*!< The value of the SRC.SBMR1 register, see iMX6 Datasheet rev C, Section 63.6 "SRC Memory Map/Register Definition" for details */
};
/** \} */

/** \defgroup src_reg_data Register Array
 * This structure is returned from the IOCTL_SRC_STATUS ioctl
 * The values represent the register area from the System Reset controller
 *  See iMX6Q Datasheet rev C, Section 63.6 "SRC Memory Map/Register Definition" for details
 * \{ */
struct src_reg_data {
    unsigned int scr; /*!< The SRC Control register */
    unsigned int sbmr1; /*!< The SRC Boot Mode 1 register */
    unsigned int srsr; /*!< The SRC Status register */
    unsigned int rsvd1; /*!< reserved */
    unsigned int rsvd2; /*!< reserved */
    unsigned int sisr; /*!< The SRC Interrupt Status register */
    unsigned int simr; /*!< The SRC Interrupt Mask register */
    unsigned int sbmr2; /*!< The SRC Boot mode 2 register */
    unsigned int gpr1; /*!< The SRC General Purpose 1 register */
    unsigned int gpr2; /*!< The SRC General Purpose 2 register */
    unsigned int gpr3; /*!< The SRC General Purpose 3 register */
    unsigned int gpr4; /*!< The SRC General Purpose 4 register */
    unsigned int gpr5; /*!< The SRC General Purpose 5 register */
    unsigned int gpr6; /*!< The SRC General Purpose 6 register */
    unsigned int gpr7; /*!< The SRC General Purpose 7 register */
    unsigned int gpr8; /*!< The SRC General Purpose 8 register */
    unsigned int gpr9; /*!< The SRC General Purpose 9 register */
    unsigned int gpr10;/*!< The SRC General Purpose 10 register */
};
/** \} */

/** \defgroup ioctls IOCTLs
 *  these IOCTLs should be used by User applications to interact with the MXC_SRC driver
 *  \{
 */

#define SRC_IOC_MAGIC  'C'
 
 /** IOCTL_SRC_STATUS - Retreive the complete content of the System reset controller registers
 *
 * ioctl(fd, IOCTL_SRC_STATUS, struct &src_reg_data);
 *
 * @param [in] fd Filedescriptor returned from open()
 * @param [in] IOCTL_SRC_STATUS the IOCTL which is issued to the driver
 * @param [out] reg_data \ref src_reg_data Register dump from SRC controller
 *
 * @return <0 on error, errno is set accordingly
 *
 * @note
 * function is synchronous and blocking
 */
#define IOCTL_SRC_STATUS       _IOWR(SRC_IOC_MAGIC, 0, struct src_reg_data)

 /** IOCTL_SRC_BOOTCONFIG - Retreive the boot configuration of the iMX6
 *
 * ioctl(fd, IOCTL_SRC_BOOTCONFIG, struct &src_bootconfig_data);
 *
 * @param [in] fd Filedescriptor returned from open()
 * @param [in] IOCTL_SRC_BOOTCONFIG the IOCTL which is issued to the driver
 * @param [out] bootconfig_data \ref src_bootconfig_data Boot configuration of the system
 *
 * @return <0 on error, errno is set accordingly
 *
 * @note
 * function is synchronous and blocking
 */
#define IOCTL_SRC_BOOTCONFIG   _IOWR(SRC_IOC_MAGIC, 1, struct src_bootconfig_data)

 /** Struct for src data storage and driver access 
 *
 */
struct src_data {
        struct proc_dir_entry *proc_src;
        void __iomem *vaddr;
        unsigned long paddr;
        struct class *src_class;
        int src_major;
        struct imx_src_platform_data *mxc_src_data;
        struct device *dev;
        struct src_bootconfig_data bootconfig;
};

/** \} */
/** \} */
/** \} */

#endif              /* __MXC_SRC_H__ */
