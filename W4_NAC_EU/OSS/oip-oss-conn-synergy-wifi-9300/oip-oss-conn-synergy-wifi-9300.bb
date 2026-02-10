DESCRIPTION = "OIP kernel-module for Synergy 7.x Production release drivers"
HOMEPAGE = "http://csr.com"
SECTION  = "devel"
PRIORITY = "optional"
LICENSE  = "GPLv2"
PR       = "r2"
PV       = "1.0"

DEPENDS += "virtual/kernel oip-oss-conn-csr-hydra cmake-native"

SRC_URI = "${CONTI_GIT_SERVER}/p1/package/opensource/synergy-wifi-oss;${CONTI_GIT_PARAMS}branch=master;subdir=synergy-wifi-oss"
SRC_URI += "file://src/Conti_sme_wext.patch \
	    file://src/unififw.patch \
	    file://src/wifi_build.patch \
	    file://src/unifi_interface.patch \
	    file://src/Conti_psid_debug.patch \
	    file://src/Sme_Assoc_Conti.patch \
	    file://src/GWM_Sha11375_null_pointer.patch \
	    file://src/CONN-1910-synergy-wifi-7181-test.patch \
	    file://src/CONN-1953-synergy-wifi-7181-GPL.patch \
	    file://src/CONN-CCP_FLT_v7_dev_branch.patch  \
	    file://src/CONN-2054_REV_2_BETA_patch_synergy-wi-fi-7_1_12_build1_GPL.patch  \
	    file://src/load_hydra.sh \
	    file://src/load_hydra_extra.sh \
	    file://src/unload_hydra.sh"
SRCREV = "162775a169869a05f7564168cea4c69d7ea5f0d6"
SUBDIR = "git"
S = "${WORKDIR}/synergy-wifi-oss/${SUBDIR}"

inherit module
inherit cmake

PSTAGING_DISABLED = "1"

#OECMAKE_SOURCEPATH = "${S}"
EXTRA_OECMAKE += 'CSR_KERNEL_DIR="${KERNEL_SOURCE}" CROSS_COMPILE="${CROSS_COMPILE}"'

EXTRA_OEMAKE = 'CROSS_COMPILE="${CROSS_COMPILE}" \
                KERNELDIR="${KERNEL_SOURCE}" \
                CC="${KERNEL_CC}" \
                LD="${KERNEL_LD}" \
				'

MAKE_TARGETS       = modules

MAKE_ARGS_2 = "csr_wifi_driver CROSS_COMPILE="arm-montavista-linux-gnueabi-" M=${S}/csr/synergy KERNEL_SOURCE="${STAGING_KERNEL_DIR}" CSR_KERNEL_DIR="${KERNEL_SOURCE}" KDIR=${KERNEL_SOURCE}"

do_configure () {


mkdir -p ${S}/csr/synergy/output
cd ${S}/csr/synergy/output

cmake -G 'Unix Makefiles' ../frw/3.2.7  \
-DCSR_WIFI_ROOT=../wifi \
-DCMAKE_VERBOSE_MAKEFILE=1 \
-DKERNEL_DIR=${STAGING_KERNEL_DIR} \
-DCSR_KERNEL_DIR=${STAGING_KERNEL_DIR} \
-DCROSS_COMPILE=arm-montavista-linux-gnueabi- \
-DCSR_PLATFORM_ARM=ON \
-DCSR_WIFI_DRIVER_HYDRA=ON \
-DCSR_HYDRA_SSD=ON \
-DCSR_USE_BCSP_HTRANS=ON \
-DCSR_LOG_ENABLE=ON \
-DCSR_ALLOW_WARNINGS=1 \
-DCSR_WIFI_CONFIG=Nme-Ap \
-DCSR_WIFI_DRIVER_SDIO_DRIVER=mmc \
-DCSR_WIFI_DRIVER_HYDRA_PATH=${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra \
-DCSR_WIFI_DRIVER_OSKA_PATH=${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska \
-DCSR_WIFI_DRIVER_SDIO_EMB_PATH=${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/sdioemb \
-DCSR_WIFI_DRIVER_EXTRA_SYMVERS="${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/hydra/Module.symvers ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/oska/Module.symvers ${STAGING_DIR_HOST}/usr/lib/oip/private/CONN/sdioemb/Module.symvers" \
-DCSR_PLATFORM=LINUX \
-DCSR_WIFI_HYDRA_MIB_FETCH=ON \
-DEXTRA_DRV_CFLAGS="-I${S}/csr/synergy/wifi/platforms/pclin/common/hydra/main/common/interface/gen/host"

}


do_compile() {

#Build the NME AP variant using the Linux MMC driver

unset CFLAGS CPPFLAGS CXXFLAGS LDFLAGS CC LD CPP
cd ${S}/csr/synergy/output
oe_runmake ${MAKE_ARGS_2}

}

do_install () {
	install -d ${D}{${sbindir},${libdir}}
        install -m 0755 ${S}/csr/synergy/wifi/platforms/pclin/tools/unififw ${D}${sbindir}

	install -d ${D}${base_libdir}/modules/${KERNEL_VERSION}/extra

        install -m 0644 ${S}/csr/synergy/output/wifi/platforms/pclin/driver/unifi_sdio.ko ${D}${base_libdir}/modules/${KERNEL_VERSION}/extra

        install -m 0755 ${WORKDIR}/src/load_hydra.sh ${D}${sbindir}
	#These script is a workaround for SGM kernel patch
        install -m 0755 ${WORKDIR}/src/load_hydra_extra.sh ${D}${sbindir}
	#These scripts are experimental and are for testing purposes alone
        install -m 0755 ${WORKDIR}/src/unload_hydra.sh ${D}${sbindir}

        sed -i 's/KERNEL_VERSION/${KERNEL_VERSION}/' ${D}${sbindir}/load_hydra.sh
	#Workaround for SGM kernel patch
        sed -i 's/KERNEL_VERSION/${KERNEL_VERSION}/' ${D}${sbindir}/load_hydra_extra.sh
}

do_stage () {
install -m 755 -d ${STAGING_INCDIR}/oip/private/CONN/oss-synergy-wifi-9300

install -m 0644 ${S}/csr/synergy/wifi/src/inc/csr_wifi_hip_defs.h ${STAGING_INCDIR}/oip/private/CONN/oss-synergy-wifi-9300

install -m 0644 ${S}/csr/synergy/wifi/platforms/pclin/common/hydra/main/common/interface/gen/host/tool_prim_8.h ${STAGING_INCDIR}/oip/private/CONN/oss-synergy-wifi-9300

install -m 0644 ${S}/csr/synergy/wifi/platforms/pclin/common/hydra/main/common/interface/gen/host/ccp_prim_8.h ${STAGING_INCDIR}/oip/private/CONN/oss-synergy-wifi-9300
}

FILES_${PN} = " \
    /lib \
    /usr \
    /usr/lib \
    "
