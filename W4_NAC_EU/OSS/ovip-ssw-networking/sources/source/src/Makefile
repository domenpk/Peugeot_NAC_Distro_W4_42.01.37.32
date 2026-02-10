# Conti driver kernel-module makefile
#
# Author : G. Dassonville
# Date :   22-May-2012
#
# Copyright (C) 2015 Continental Automotive Romania SRL.
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# as published by the Free Software Foundation; version 2 of the License.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.


##############################################################
#####    specify the kernel-module(s) you want to build  #####
#####    e.g.:                                           #####
#####     obj-m = my_module.o                            #####
##############################################################
ccflags-y += -I/${CWD}/source 

##############################################################
#####                Debug messages options              #####
##### these definitions will activate cdbg_ messages     #####
##############################################################
#Must be activated for any debug message
#ccflags-y += -DCONFIG_CONTI_DEBUG

#Displays debug trace only when synchronized
#ccflags-y += -DCONFIG_CONTI_DEBUG_SYNCED

#Generic debug 
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG

#Debug : per module granularity
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_PQMGR
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_PQMGR_RB
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_RTP
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_RTP_ENC
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_RTP_PARS
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_SPI
#ccflags-y += -DCONFIG_CONTI_DEBUG_DBG_VUC

#Generic alert
#ccflags-y += -DCONFIG_CONTI_DEBUG_ALERT

#ccflags-y += -DCONFIG_CONTI_DEBUG_CRIT
#ccflags-y += -DCONFIG_CONTI_DEBUG_CRIT_PQMGR
#ccflags-y += -DCONFIG_CONTI_DEBUG_CRIT_RTP
#ccflags-y += -DCONFIG_CONTI_DEBUG_CRIT_SPI

#ccflags-y += -DCONFIG_CONTI_DEBUG_EMERG
#ccflags-y += -DCONFIG_CONTI_DEBUG_ERR
#ccflags-y += -DCONFIG_CONTI_DEBUG_ERR_PQMGR
#ccflags-y += -DCONFIG_CONTI_DEBUG_ERR_RTP
#ccflags-y += -DCONFIG_CONTI_DEBUG_ERR_SPI

#Generic info, notice, warning
#ccflags-y += -DCONFIG_CONTI_DEBUG_INFO
#ccflags-y += -DCONFIG_CONTI_DEBUG_NOTICE
#ccflags-y += -DCONFIG_CONTI_DEBUG_WARN

ccflags-y += -DKMOD_TRACING_ON
ccflags-y += -DLATENCY_RB

##############################################################
#####             end Debug messages options             #####
##############################################################

##############################################################
#####    specify what these kernel-module(s) consist of  #####
#####    e.g.:                                           #####
#####     my_module-objs := file1.o file2.o file3.o      #####
#####   (this whole line can be omitted, if it only was  #####
#####     my_module-objs := my_module.o)                 #####
##############################################################

obj-m = ntw.o
ntw-objs = pqmgr/pqmgr.o pqmgr/sharedpool.o
ntw-objs += perf_rb/perf_rb.o perf_rb/latency_rb.o
ntw-objs += rtp/rtp_core.o rtp/rtp_parser.o rtp/rtp_dispatcher.o rtp/rtp_admin.o rtp/rtp_registration.o rtp/rtp_encoder.o rtp/canspy/circular_buffer.o rtp/canspy/rtp_can_spy.o
ntw-objs += spi_slave/mx6q_spi_slave.o spi_slave/spi_dispatcher.o spi_slave/rtp_prot_parser.o
ntw-objs += vucbus/vuc_core.o vucbus/vuc_bus.o vucbus/vuc_rtp.o vucbus/vuc_class.o vucbus/vuc_region.o

ntw-objs += vucbus/vucdev_sys.o vucbus/vucdev_swl.o vucbus/vucdev_can.o vucbus/vucdev_test.o vucbus/vucdev_pers.o
ntw-objs += vucbus/vucdev_dia.o vucbus/vucdev_key.o vucbus/vucdev_aud.o vucbus/vucdev_rad.o vucbus/vucdev_blu.o 
ntw-objs += vucbus/vucdev_tra.o vucbus/vucdev_err.o vucbus/vucdev_spy.o vucbus/vucdev_dab.o 
ntw-objs += vucbus/vucdev_canspy.o vucbus/vucdev_sel.o vucbus/vucdev_pro.o 
ntw-objs += vucbus/vucdev_dabserv.o vucbus/vucdev_ecnr.o vucbus/vucdev_lvds.o vucbus/vucdev_key2.o vucbus/vucdev_key3.o vucbus/vucdev_usbvbus.o vucbus/vucdev_amp.o vucbus/vucdev_lcev.o vucbus/vucdev_engsnd.o

ntw-objs += vuc_sim/vuc_sim_device.o vuc_sim/vuc_sim_fileop.o

ntw-objs += rtp_mon/rtp_mon.o

ntw-objs += distrib/distrib.o

ntw-objs += stl/stl_core.o stl/stl_interface.o stl/stl_parser.o

ntw-objs += acm/cdc-acm-conti.o acm/cdc-acm-conti-devnode.o

ntw-objs += ntw_main.o

##############################################################
##### NO modifications (should be) necessary below here! #####
##############################################################

ifeq (${CALLED_BY_BITBAKE},)

PWD        := $(shell pwd)
CFLAGS     :=
CPPFLAGS   :=
CXXFLAGS   :=
LDFLAGS    :=
ifeq (${CONFIG},Debug)
 LDFLAGS   := -g
 KCFLAGS   += -g -O1
else
 CONFIG    := Release
endif

ifeq (${ROOTFS},)
# where to install the kernel-module
  ROOTFS   := /nfs_export/rootfs
endif

ifeq (${ADK_PREFIX},)

ifneq (${STAGING_DIR_HOST},)
# project uses MVIP-project
  STAGING  := ${STAGING_DIR_HOST}/..
endif

else
# project uses ADK-image
  STAGING  := ${ADK_PREFIX}
endif

ifeq (${STAGING},)
# native compilation - for the host-system
  PREFIX   := 
  KRELEASE := $(shell uname -r)
  KDIR     := $(shell readlink -f /lib/modules/${KRELEASE}/build)
  ARCH     := $(shell uname -i)
  INSTDIR  := /dev/NULL
else
# MontaVista cross-compilation - using either ADK-image or MVIP-project
  PREFIX   := ${TARGET_PREFIX}
  KDIR     := $(shell readlink -f ${STAGING}/imx6x-*-linux/kernel)
  KRELEASE := $(shell readlink -f ${KDIR}/System.map-* | sed 's/^.*System.map-//')
  ARCH     := ${TARGET_ARCH}
  INSTDIR  := $(shell readlink -f ${ROOTFS})/lib/modules/${KRELEASE}/kernel/oip
endif

obj-k = ${obj-m:.o=.ko}

INSTALLOBJS = ${obj-k:%=${INSTDIR}/%}
RELEASEOBJS = ${obj-k:%=${PWD}/binary-${ARCH}/%}
COMPILEOBJS = ${obj-k:%=${PWD}/.build-${ARCH}-${CONFIG}/%}

.PHONY: all install install-${ARCH}-${CONFIG} clean distclean mkdirs-${ARCH}-${CONFIG}

all: mkdirs-${ARCH}-${CONFIG}
	@${MAKE} KCFLAGS="${KCFLAGS}" CROSS_COMPILE="${PREFIX}" ARCH="${ARCH}" -C "${KDIR}" M="${PWD}/.build-${ARCH}-${CONFIG}" modules

install: install-${ARCH}-${CONFIG}

uninstall: uninstall-${ARCH}-${CONFIG}

clean:
	rm -rf .build-${ARCH}-${CONFIG} \
	rm -r */*.o */*/*.o */*.mod.c */.*cmd */*/.*cmd .tmp_versions Module.symvers

distclean:
	rm -rf .build-*-* binary-*/*


mkdirs-${ARCH}-${CONFIG}: ${PWD}/.build-${ARCH}-${CONFIG}

install-i386-${CONFIG} \
install-x86_64-${CONFIG} \
uninstall-i386-${CONFIG} \
uninstall-x86_64-${CONFIG}:
	@echo nothing to (un)install

install-arm-${CONFIG}:: ${INSTDIR} ${INSTALLOBJS}

install-arm-Release:: ${RELEASEOBJS}

uninstall-arm-${CONFIG}:
	@OBJS="${INSTALLOBJS} `[ \"${CONFIG}\" = \"Release\" ] && echo ${RELEASEOBJS}`"; \
	for F in $${OBJS} ; do \
	 case $$F in \
	  ( /nfs_export/*|/tftp_export/*|/media/* ) \
	    sudo rm -f $$F \
	    ;; \
	  ( * ) \
	    rm -f $$F \
	    ;; \
	 esac; \
	 echo " deleted [$$F]"; \
	done; \
	echo uninstallation complete

${PWD}/.build-${ARCH}-${CONFIG}:
	@mkdir -p $@; \
	cd $@; \
	ln -fs ../* .
	@echo build directory "$@" created

${INSTDIR}:
	@case $@ in \
	  ( /nfs_export/*|/tftp_export/*|/media/* ) \
	    sudo mkdir -p $@; \
	    sudo chown root:root $@ \
	    ;; \
	  ( * ) \
	    mkdir -p $@ \
	    ;; \
	esac
	@echo installation directory "$@" created

${INSTALLOBJS} ${RELEASEOBJS}: ${COMPILEOBJS}
	@case $(@D) in \
	  ( /nfs_export/*|/tftp_export/*|/media/* ) \
	    sudo cp $? $(@D); \
	    sudo chown root:root $@ \
	    ;; \
	  ( * ) \
	    cp $? $(@D) \
	    ;; \
	esac; \
	echo [$(?F)] installed to "$(@D)"

endif







