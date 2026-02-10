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

DESCRIPTION = "OVIP kernel-module for SSW drivers"
SECTION  = "devel"
AUTHOR      = ""
LICENSE  = "GPLv2"
MAINTAINER = "SSW Continental Team"

PR       = "r0"
PV = "1.0"

inherit module
inherit ovip-pkg-version
inherit ovip-pkg-version-ext-mrne

# Dependencies
RDEPENDS_${PN} += "tslib-calibrate"

# Directories
BUILDROOT = ${BUILDROOT_COR_SSW}/OSS_COR_SSW
SRC_URI = "file:////${BUILDROOT}/src/Kernelmodules/Drivers/LVDS_Display_Driver"
S = "${WORKDIR}/LVDS_Display_Driver"

EXTRA_OEMAKE = "\
	-C ${STAGING_KERNEL_DIR}\
	M=${S}\
	"

KCFLAGS           += -I${STAGING_INCDIR}
MODULE_MAKE_FLAGS += '"KCFLAGS=${KCFLAGS}" "CALLED_BY_BITBAKE=1"'
MAKE_TARGETS       = modules

do_compile_prepend () {
	make clean
}

do_stage () {
	#Exporting header for ADK
	
	# Install Application framework includes in ADK
	install -d ${STAGING_INCDIR}
	install -m 0644 ${S}/pub/*.h ${STAGING_INCDIR}
}

do_install () {
	install -d ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip
	
	install -m 0644 ${S}/lvds_ts.ko ${D}${base_libdir}/modules/${KERNEL_VERSION}/kernel/oip

	#install the script to launch the calibration; Calibration is not needed anymore, it is done from OIP. Nevertheless the script is now moved from OSS in /tools/Drivers/Ts_cal
	#install -d ${D}/usr/bin
	#install -m 0555 ${S}/LVDS/script/ts_cal ${D}/usr/bin/ts_cal

}

FILES_${PN} += "${base_libdir}"
#FILES_${PN} += "/usr/bin"


