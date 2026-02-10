##
# ************************************************************************
# Copyright (c) Continental AG and subsidiaries 2012
# All rights reserved
#
# The reproduction, transmission or use of this document or its contents is
# not permitted without express written authority.
# Offenders will be liable for damages. All rights, including rights created
# by patent grant or registration of a utility model or design, are reserved.
# ************************************************************************

DESCRIPTION = "OVIP kernel-module for SSW pps timestamp"
SECTION  = "devel"
AUTHOR      = ""
LICENSE  = "GPLv2"
MAINTAINER = "SSW Continental Team"

PR       = "r0"
PV = "1.0"

inherit module
inherit ovip-pkg-version
inherit ovip-pkg-version-ext-mrne

DEPENDS = "\
           ovip-int-core-hw-info \
           linux \
           "

# Directories
BUILDROOT = ${BUILDROOT_COR_SSW}
SRC_URI  = "file:////${BUILDROOT}/VOLTA_EXT/OSS_VOLTA_EXT/src/Kernelmodules/pps_timestamp"
S = "${WORKDIR}/pps_timestamp"

EXTRA_OEMAKE = "\
	-C ${STAGING_KERNEL_DIR}\
	M=${S}\
	"

KCFLAGS           += -I${STAGING_INCDIR}
MODULE_MAKE_FLAGS += '"KCFLAGS=${KCFLAGS}" "CALLED_BY_BITBAKE=1"'
MAKE_TARGETS       = modules

do_compile_prepend () {
	make distclean
}

do_stage () {
	# Exporting header for ADK
	:
}

do_install () {
	install -d ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	install -m 0644 ${S}/pps_gpio_irq.ko		        ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
}

FILES_${PN} += "/lib/modules/${KERNEL_VERSION}/kernel/oip/"


