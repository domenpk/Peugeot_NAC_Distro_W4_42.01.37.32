################################################################################
# Automatically-generated file. Do not edit!
################################################################################
DEPENDS = "virtual/kernel"
DESCRIPTION = "CSR HydraCore driver"
SECTION = "base"
PRIORITY = "optional"
LICENSE = "GPLv2"
PV = "1.0"
PR = "r1"

SRC_URI = "${CONTI_GIT_SERVER}/p1/package/csr/csr-hydracore;${CONTI_GIT_PARAMS}branch=master;subdir=csr-hydracore"
SRC_URI += "file://hydra.patch \
	    file://CONN-1718_REV_1_BETA_patch_csrc9x00-hydra-drivers-65_0_0_build0.patch \
	    file://conti_hif_cleanup.patch \
	    file://csr-hydra.pc"
SRCREV = "e798ffd8667103d872060122ea3b89e42ee0a1ee"
SUBDIR = "git"
S = "${WORKDIR}/csr-hydracore/${SUBDIR}"

inherit module

PSTAGING_DISABLED = "1"

# CDT build settings
CDT_CONFIGURATION ?= "Release"
BUILD_ARTIFACT = "csr-hydra"

EXTRA_OEMAKE = "'CC=${CC}' 'AR=${AR}' 'LD=${LD}'"

export DRV_BCSP_SPLIT=1
export OSKADIR=${S}/oska
export SDIOEMBDIR=${S}/sdioemb
export HYDRADIR=${S}/hydra-drivers
export KDIR=${STAGING_KERNEL_DIR}
export DESTDIR=${D}

do_compile () {
    cd $OSKADIR/posix
    oe_runmake

    cd $HYDRADIR/linux
    oe_runmake -C userspace libhydra_user.a

    unset CFLAGS CPPFLAGS CXXFLAGS LDFLAGS CC LD CPP
    cd $OSKADIR
    rm -rf linux/_builds
    linux/build synergy driver
    cd $SDIOEMBDIR
    rm -rf linux/_builds
    linux/build synergy driver USE_MMC=y
    cd $HYDRADIR
    rm -rf linux/_builds
    linux/build synergy driver CONFIG_DRV_CFLAGS=-DDRV_BCSP_SPLIT

}

do_stage () {
    install -m 755 -d ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra/{include/hydra,linux/userspace}
    install -m 755 -d ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/{include/{linux,oska},linux,posix/include/oska}
    install -m 755 -d ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/sdioemb/include/sdioemb
    install -m 644 ${S}/hydra-drivers/include/hydra/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra/include/hydra
    install -m 644 ${S}/hydra-drivers/include/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra/include
    install -m 644 ${S}/sdioemb/include/sdioemb/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/sdioemb/include/sdioemb
    install -m 644 ${S}/oska/include/oska/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/include/oska
    install -m 644 ${S}/oska/posix/include/oska/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/posix/include/oska
    install -m 644 ${S}/oska/linux/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/linux
    install -m 644 ${S}/oska/include/linux/*.h ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/include/linux

    install -m 644 ${S}/hydra-drivers/linux/_builds/synergy/linux/Module.symvers ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra
    install -m 644 ${S}/oska/linux/_builds/synergy/linux/Module.symvers ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska
    install -m 644 ${S}/sdioemb/linux/_builds/synergy/linux/Module.symvers ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/sdioemb

    install -m 644 ${S}/hydra-drivers/linux/userspace/*.a ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra/linux/userspace
    install -m 644 ${S}/oska/posix/*.a ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/posix

    install --mode=644 ${WORKDIR}/csr-hydra.pc ${STAGING_LIBDIR}/pkgconfig
}

do_install () {
    install -m 755 -d ${D}/etc/{udev,udev/rules.d}

    cd $OSKADIR
    linux/build synergy install_driver
    cd $SDIOEMBDIR
    linux/build synergy install_driver
    cd $HYDRADIR
    linux/build synergy install_driver

    if [ ! -e ${D}/etc/udev/rules.d/40-hydra.rules ]; then \
		install -m 0644 linux/tools/40-hydra.rules ${D}/etc/udev/rules.d ; \
    fi
}

FILES_${PN} = " \
	/lib \
	/etc \
	"

FILES_${PN}-dev = " \
	/usr/lib \
	"
