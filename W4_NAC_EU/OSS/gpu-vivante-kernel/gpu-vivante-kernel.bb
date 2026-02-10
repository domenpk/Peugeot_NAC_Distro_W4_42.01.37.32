DESCRIPTION = "Kernel module for Vivante GPU (galcore)."
SECTION = "base"
LICENSE = "GPLv2+"
LIC_FILES_CHKSUM = "file://README;md5=c407d73071d14e10e1cd03a0572e4d54" # FIXME, add license to git.

# From hal/kernel/inc/gc_hal_version.h
HAL_VERSION = "5.0.11.p8.41671"

# Important information: This recipe exists twice: a) in Synergy sub project OIP_SSW
# and b) in collection ps-oip-graphics. Both versions are maintained by Continental.
# Development within Continental requires only the recipe in Synergy whereas the
# recipe in collection ps-oip-graphics is needed by XSe to be able to build without
# having all proprietary sources by Continental. By default, all Continental builds
# are using the recipe located in OIP_SSW. If the recipe of ps-oip-graphics shall be
# used instead, the entry for collection ps-oip-graphics within
# <DevKit>/conf/content-collections.conf needs to be located above the entry for
# collection cpiSsw. (If a bitbake recipe is part of multiple collections, only the
# recipe in the first collection is taken into consideration by bitbake. Neither 
# selction mechanism "PREFERRED_VERSION" nor putting version information inside the
# recipe name (e.g. foo_1.bb and foo_2.bb) works here.

PV = "${HAL_VERSION}-${@SRCREV[:8]}"
PR = "r2"

# This package needs always to be built from source!
PSTAGING_DISABLED = "1"

SRCREV = "b1717f7df478599ee9ca5d891c53c8ec8539bdb4"
SRC_URI = "git://wetp712x.we.de.conti.de:8443/technology_assets/graphics/gpu-vivante-kernel;protocol=https"

S = "${WORKDIR}/git"

inherit module

# The same path as when built inside the kernel.
EXTRA_OEMAKE += "\
	     INSTALL_MOD_DIR?=kernel/drivers/mxc/gpu-viv/ \
	     "
