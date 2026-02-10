require linux-version_3.10.53.inc

PV = "3.10.53"
PR = "${MENTOR_KERNEL_SRCREV}"
LICENSE = "GPLv2"

do_fetch[depends] += "linux-libc-headers:do_fetch"

COMPATIBLE_MACHINE = "imx6x-std|imx6x-sd|imx6x-dbg_std"
DESCRIPTION = "Linux kernel for the i.MX6 Quad SabreLite, i.MX6 Quad OVIP NAC, i.MX6 Quad SabreAuto and i.MX6 Quad Smart Device Boards"

FILESDIR = "${FILE_DIRNAME}"

DEPENDS += "vim-tiny-native lzop-static-native"

DEF_KERNEL_URI = "${MENTOR_KERNEL_SRC_URI}"
SRCREV = "${MENTOR_KERNEL_SRCREV}"

#DEF_KERNEL_CONFIG = "arch/${ARCH}/configs/${@'${MACHINE}'.replace('-','_')}_defconfig"

OVERRIDES="${MACHINE}"
CONFIG="imx6x_std"
CONFIG_imx6x-min="imx6x_min"

DEF_KERNEL_CONFIG = "arch/${ARCH}/configs/${CONFIG}_defconfig"

DEF_KERNEL_PATCH_SERIES = ""
KERNEL_VERSION_H = "include/generated/uapi/linux/version.h"

KERNEL_EXTRA_ARGS += "LOADADDR=${UBOOT_ENTRYPOINT}"

# the following variables are used when
# KERNEL_SOURCE_DIRECTORY or KERNEL_SOURCE_URI is set
DEF_EXTERNAL_CONFIG = ".config"
DEF_EXTERNAL_PATCH_SERIES = ""

inherit mvl_kernel

do_configure_prepend() {
	echo -n ".${PR}" > ${S}/localversion
}

do_compile_append() {
	oe_runmake dtbs CC="${KERNEL_CC}" LD="${KERNEL_LD}" ${KERNEL_EXTRA_ARGS}
}

PACKAGES += "kernel-dtbs"
FILES_kernel-dtbs = "/boot/*.dtb"

DTB_IMAGE_BASE_NAME ?= dtbs-${PV}-${PR}-${MACHINE}
do_deploy_append() {
	if [ -d "${D}/boot" ]; then
		fakeroot sh -c "cd ${D}; tar -cvzf ${DEPLOY_DIR_IMAGE}/${DTB_IMAGE_BASE_NAME}.tgz boot/*.dtb"
		package_stagefile_shell ${DEPLOY_DIR_IMAGE}/${DTB_IMAGE_BASE_NAME}.tgz
	fi
}

do_install_append() {
	install -d 0755 ${D}/boot
	install -m 0644 ${S}/arch/arm/boot/dts/*.dtb ${D}/boot/
}
