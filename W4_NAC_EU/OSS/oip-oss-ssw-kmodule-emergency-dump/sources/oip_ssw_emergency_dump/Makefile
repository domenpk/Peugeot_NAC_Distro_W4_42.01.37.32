# emergency-dump kernel-module makefile
#
# Author : A.Block
# Date :   07.03.2015


##############################################################
#####    specify the kernel-modules you want to build    #####
##############################################################
obj-m = oip_ssw_emergency_dump.o


##############################################################
#####    specify what these kernel-modules consist of    #####
##############################################################
oip_ssw_board_info-objs := oip_ssw_emergency_dump.o



##############################################################
##### NO modifications (should be) necessary below here! #####
##############################################################

ifeq (${CALLED_BY_BITBAKE},)

PWD        := $(shell pwd)
ifeq (${CONFIG},Debug)
 LDFLAGS   := -g
else
 CONFIG    := Release
 LDFLAGS   :=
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
  KDIR     := $(shell readlink -f ${STAGING}/freescale-*-linux/kernel)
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
	@${MAKE} CROSS_COMPILE="${PREFIX}" ARCH="${ARCH}" -C "${KDIR}" M="${PWD}/.build-${ARCH}-${CONFIG}" modules

install: install-${ARCH}-${CONFIG}

uninstall: uninstall-${ARCH}-${CONFIG}

clean:
	rm -rf .build-${ARCH}-${CONFIG}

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
