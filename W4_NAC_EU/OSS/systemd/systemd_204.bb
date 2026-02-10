DESCRIPTION = "Systemd a init replacement"
HOMEPAGE = "http://www.freedesktop.org/wiki/Software/systemd"
LICENSE = "GPLv2.0 & LGPLv2.1 & MIT"
DEPENDS = "kmod gperf-native readline libcap2 glib-2.0 intltool-native dbus util-linux acl "
DEPENDS += "busybox-native usbutils libblkid"
DEPENDS += "${@base_contains('DISTRO_FEATURES', 'pam', 'libpam', '', d)}"
# regardless of PACKAGECONFIG, libgcrypt is always required to expand
# the AM_PATH_LIBGCRYPT autoconf macro

SERIAL_CONSOLE ?= "115200 /dev/ttyS0"

SECTION = "base/shell"
PROVIDES = "udev"
RPROVIDES += "udev udev-systemd udev-utils libudev1 libgudev"

PR = "r40"

# Note this recipe is based on the existing systemd-187-r25 recipe

inherit useradd pkgconfig autotools perlnative

PATCHIFY_PATH = "package-integration"

SRC_URI = "http://www.freedesktop.org/software/systemd/systemd-${PV}.tar.xz \
           file://0001-Do-not-use-Wno-unused-result-compiler-option.patch \
           file://0002-Avoid-duplicate-typedef-for-Unit-type.patch \
           file://0003-service-kill-processes-with-SIGKILL-on-watchdog-fail.patch \
           file://0004-manager-Do-not-handle-SIGKILL-since-we-can-not.patch \
           file://0005-service-execute-ExecStopPost-commands-when-the-watch.patch \
           file://0006-service-don-t-enter-a-second-SIGTERM-SIGKILL-cycle-i.patch \
           file://0007-systemd-v204-add-extra-unit-search-dir-option.patch \
           file://0008-configure.ac-set-blkid-min-version-to-2.18.patch \
           file://0009-bootchart-config-update.patch \
           file://0010-patchify-Integrate-po-Makefile.patch \
           file://0011-patchify-Integrate-volatile.conf.patch \
           file://0012-patchify-Integrate-var-run.conf.patch \
           file://0013-patchify-Integrate-50-mount-usb.rules-1.patch \
           file://0014-patchify-Integrate-50-mount-usb.rules-2.patch \
           file://0015-patchify-Integrate-50-mount-usb.rules-3.patch \
           file://0016-patchify-Integrate-50-mount-mmc.rules-1.patch \
           file://0017-patchify-Integrate-50-mount-mmc.rules-2.patch \
           file://0018-patchify-Integrate-50-mount-mmc.rules-3.patch \
           file://0019-patchify-Integrate-modutils.service.patch \
           file://0020-usb-automount-rw-path-media.patch \
           file://0021-Fix-CPUShares-configuration-option.patch \
           file://systemd-kmod-cgroup-threads.patch \
           file://systemd-add-kernel-log-on-first-unit-start.patch \
           file://systemd-Add-missing-file-system-mounts.patch \
           file://systemd-remove-systemdfile-conf-entry.patch \
           file://systemd-remove-tmpfile-conf-entry.patch \
           file://systemd-remove-var-run-conf-entry.patch \
           file://systemd-add-volatile-conf-entry.patch \      
           file://0022-Add-cgroup-enumeration-file.patch \
           file://0023-Systemd-streamline-parsing-with-unit-pack-file.patch \
           file://0024-fix-streamline-parsing-and-x86.patch \
           file://0025-Fix-for-SIGSEGV-in-systemd-bootchart-on-short-living.patch \
           file://0026-systemd-CSP_WZ-11557-Send-debug-msg-to-LogTarget.patch \
           file://0027-Change-location-of-cgroups-file.patch \
	   file://0028-Fix-for-when-generators-are-installed.patch \
	   file://0029-systemd-journald.service-entered-failed-state-fix.patch \	
	   file://0030-systemd-tmpfiles-setup-dev-remain-after-exit.patch \
	   file://0031-CSP_WZ-14840-skip-auto-mounting-type-MMC.patch \
	   file://0032-Stop-automount-of-debugfs.patch \
           file://0040-Merge-fix-issue139-v5-into-systemd-v204.patch \
           file://0041-Define-PID_FMT-as-d-if-undefined-as-in-v204.patch \
           file://0042-Workaround-for-safe_close-undefined-in-v204.patch \
           file://0043-Modify-serial-getty-to-match-separate-package.patch \
           file://0044-Fix-for-CSP_WZ-14846.patch \
           file://Remove-compilation-error-disablelibcgrypt.patch \
           "

S = "${WORKDIR}/${PN}-${PV}"


DEPENDS += " virtual/kernel"
PACKAGE_ARCH = "${MACHINE_ARCH}"
LDFLAGS += '-lpthread'
do_configure_prepend() {
        cp ${S}/${PATCHIFY_PATH}/po-Makefile ${S}/po/Makefile
        cp -a ${STAGING_INCDIR}/  ${S}/usrincludes
        mkdir -p ${S}/include

        # NOTE: No longer copy kernel includes, the 3.10 kernel includes do not
        #       work right doing this and it's not needed. Leaving this here as
        #       a trail for changes made in the source tarball
        #rm -rf ${S}/usrincludes/linux
        #cp -rf ${STAGING_KERNEL_DIR}/include/linux ${S}/include
        #cp -a ${STAGING_KERNEL_DIR}/include/linux/ ${S}/usrincludes

        # we only have /home/root, not /root
        sed -i -e 's:=/root:=/home/root:g' units/*.service*
}

do_configure_append() {
        sed 's#${STAGING_INCDIR}#${S}/usrincludes/#g' ${S}/Makefile > ${S}/Makefile-sed
        mv ${S}/Makefile-sed ${S}/Makefile
}

# very useful for debugging failing do_compile:
EXTRA_OEMAKE = "V=1"

SYSTEMDDISTRO ?= "debian"
SYSTEMDDISTRO_angstrom = "angstrom"

# The gtk+ tools should get built as a separate recipe e.g. systemd-tools
EXTRA_OECONF = " --disable-static \
                 --disable-tests \
                 --disable-manpages \
                 --without-python \
                 --disable-nls \
                 --disable-efi \
                 --enable-split-usr \
                 --with-sysvinit-path= \
                 --with-sysvrcnd-path= \
                 --disable-timedated \
                 --disable-xz \
                 --disable-qrencode \
                 --disable-microhttpd \
                 --disable-coredump \
                 --disable-gcrypt \
                 --disable-audit \
                 --disable-selinux \
                 --enable-acl \
                 --disable-xattr \
                 --disable-ima \
                 --disable-pam \
                 --disable-polkit \
                 --disable-libcryptsetup \
                 --disable-randomseed \
                 --disable-myhostname \
                 --enable-bootchart \
                 --disable-tcpwrap \
                 --disable-gtk-doc \
                 --disable-gtk-doc-html \
                 --disable-gtk-doc-pdf \
                 --with-extra-unit-search-dir=/opt/lib/systemd/system \
                 --enable-blkid \
		 --with-firmware-path=/lib/firmware \
               "

TTYLINK ?= ""
SERIAL_CONSOLE ?= "115200 ttyS0"

def get_serial_console_value(d, index):
    c = d.getVar('SERIAL_CONSOLE', True)

    if len(c):
        return c.split()[index]

    return ""

def get_baudrate(d):
    return get_serial_console_value(d, 0)

do_install() {
        install -d ${D}${base_bindir}
        autotools_do_install

        # provide support for initramfs
        ln -s ${systemd_unitdir}/systemd ${D}/init

        #mask the non native services
        install -d ${D}${libdir}/systemd/system/
        ln -s /dev/null ${D}${libdir}/systemd/system/bind.service
        ln -s /dev/null ${D}${libdir}/systemd/system/ofono.service
        ln -s /dev/null ${D}${libdir}/systemd/system/racoon.service
        ln -s /dev/null ${D}${libdir}/systemd/system/ppp.service
        ln -s /dev/null ${D}${libdir}/systemd/system/snmpd.service

        # create dir for journal
        install -d ${D}${localstatedir}/log/journal

        install -d ${D}${base_bindir}
        install -m 0755 ${D}${libdir}/systemd/systemd ${D}${base_bindir}

        #remove the systemd binary from one location
        rm ${D}${libdir}/systemd/systemd -f

        install ${S}/${PATCHIFY_PATH}/volatile.conf ${D}${libdir}/tmpfiles.d/
        install -m 0644 ${S}/${PATCHIFY_PATH}/var-run.conf ${D}${sysconfdir}/tmpfiles.d/
        install -d ${D}/etc/udev/rules.d/
        install -m 0644 ${S}/${PATCHIFY_PATH}/50-mount-usb.rules ${D}/etc/udev/rules.d/
        install -m 0644 ${S}/${PATCHIFY_PATH}/50-mount-mmc.rules ${D}/etc/udev/rules.d/

        #allow support for modutils
        install ${S}/${PATCHIFY_PATH}/modutils.service ${D}${libdir}/systemd/system/

        cd ${D}/usr/lib/
        ln -s libudev.so.1.3.5 libudev.so.0

         
        #remove SystemD Generators
        rm -f ${D}/usr/lib/systemd/system-generators/systemd-fstab-generator
        rm -f ${D}/usr/lib/systemd/system-generators/systemd-system-update-generator
        #rm -f ${D}/usr/lib/systemd/system-generators/systemd-getty-generator

	#serialgetty finessing
	if [ ! ${@get_baudrate(d)} = "" ]; then
		sed -i -e "s:-s %I 115200,38400,9600:115200 %I:" ${D}${libdir}/systemd/system/serial-getty@.service
		install -d ${D}${sysconfdir}/systemd/system/getty.target.wants/

		# rely on the run-time systemd-getty-generator to
		# create the service symlink for the console device
		# XXX: generator disabled for performance reasons
		if [ "${TTYLINK}" != "" ]; then
			ln -nfs ${libdir}/systemd/system/serial-getty@.service ${D}${sysconfdir}/systemd/system/getty.target.wants/serial-getty@${TTYLINK}.service
		fi
	fi
}

PACKAGES =+ "${PN}-gui ${PN}-vconsole-setup ${PN}-initramfs"

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM_${PN} = "-r lock"

FILES_${PN}-initramfs =+ "/init"
RDEPENDS_${PN}-initramfs = "${PN}"

FILES_${PN}-gui = "${bindir}/systemadm"

FILES_${PN}-vconsole-setup = "${base_libdir}/systemd/systemd-vconsole-setup \
                              ${base_libdir}/systemd/system/systemd-vconsole-setup.service \
                              ${base_libdir}/systemd/system/sysinit.target.wants/systemd-vconsole-setup.service"

FILES_${PN} = " ${base_bindir}/* \
                ${bindir}/* \ 
                ${datadir}/dbus-1/services \
                ${datadir}/dbus-1/system-services \
                ${datadir}/polkit-1 \
                ${datadir}/${PN} \
                ${sysconfdir} \
                ${systemd_unitdir}/* \
                ${systemd_unitdir}/system/* \
                ${base_libdir}/udev/rules.d \
                ${base_libdir}/security/*.so \
                /cgroup \
                ${bindir}/systemd* \
                ${libdir}/tmpfiles.d/*.conf \
                ${libdir}/systemd \
                ${libdir}/udev/* \
                ${libdir}/lib* \
                ${libdir}/binfmt.d \
                ${libdir}/modules-load.d \
                ${libdir}/sysctl.d \
                ${localstatedir} \
                ${libexecdir} \
               "

FILES_${PN}-dbg += "${systemd_unitdir}/.debug ${systemd_unitdir}/*/.debug ${base_libdir}/security/.debug/ \
                    ${libdir}/systemd/system-generators/.debug/ ${libdir}/udev/.debug/*"
FILES_${PN}-dev += "${base_libdir}/security/*.la ${datadir}/dbus-1/interfaces/"

#RDEPENDS_${PN} += "dbus-systemd udev-systemd"
RDEPENDS_${PN} += "dbus-systemd"

# kbd -> loadkeys,setfont
# systemd calls 'modprobe -sab --', which busybox doesn't support due to lack
# of blacklist support, so use proper modprobe from module-init-tools
# And pull in the kernel modules mentioned in INSTALL
# swapon -p is also not supported by busybox
# busybox mount is broken
RRECOMMENDS_${PN} += "systemd-serialgetty \
#                     util-linux-agetty \
#                     util-linux-fsck \
                      e2fsprogs-e2fsck \
                      module-init-tools \
                      util-linux-mount util-linux-umount \
                      kernel-module-autofs4 kernel-module-unix kernel-module-ipv6 \
"

PACKAGES =+ "udev-dbg udev udev-consolekit udev-utils udev-systemd systemd-serialgetty systemd-getty-generator"
RDEPENDS_systemd-getty-generator += "systemd-serialgetty"

FILES_udev-dbg += "${base_libdir}/udev/.debug"

RDEPENDS_udev += "udev-utils"
RPROVIDES_udev = "hotplug"

FILES_udev += "${base_libdir}/udev/udevd \
               ${base_libdir}/systemd/systemd-udevd \
               ${base_libdir}/udev/accelerometer \
               ${base_libdir}/udev/ata_id \
               ${base_libdir}/udev/cdrom_id \
               ${base_libdir}/udev/collect \
               ${base_libdir}/udev/findkeyboards \
               ${base_libdir}/udev/keyboard-force-release.sh \
               ${base_libdir}/udev/keymap \
               ${base_libdir}/udev/mtd_probe \
               ${base_libdir}/udev/scsi_id \
               ${base_libdir}/udev/v4l_id \
               ${base_libdir}/udev/keymaps \
               ${base_libdir}/udev/rules.d/4*.rules \
               ${base_libdir}/udev/rules.d/5*.rules \
               ${base_libdir}/udev/rules.d/6*.rules \
               ${base_libdir}/udev/rules.d/70-power-switch.rules \
               ${base_libdir}/udev/rules.d/75*.rules \
               ${base_libdir}/udev/rules.d/78*.rules \
               ${base_libdir}/udev/rules.d/8*.rules \
               ${base_libdir}/udev/rules.d/95*.rules \
               ${base_libdir}/udev/rules.d/99*.rules \
               ${base_libdir}/udev/rules.d/50*.rules \
               /etc/udev/rules.d/99*.rules \
               /etc/udev/rules.d/50*.rules \
               ${sysconfdir}/udev \
              "

FILES_udev-consolekit += "${libdir}/ConsoleKit"
RDEPENDS_udev-consolekit += "${@base_contains('DISTRO_FEATURES', 'x11', 'consolekit', '', d)}"

FILES_udev-utils += "${base_bindir}/udevadm"

FILES_udev-systemd = "${base_libdir}/systemd/system/*udev* ${base_libdir}/systemd/system/*.wants/*udev*"
RDEPENDS_udev-systemd = "udev"

FILES_systemd-getty-generator = "${libdir}/systemd/system-generators/systemd-getty-generator"
FILES_systemd-serialgetty = "${libdir}/systemd/system/serial-getty@.service \
			     ${sysconfdir}/systemd/system/getty.target.wants \
                            "

# TODO:
# u-a for runlevel and telinit

pkg_postinst_systemd () {
update-alternatives --install ${base_sbindir}/init init ${base_libdir}/systemd/systemd 300
update-alternatives --install ${base_sbindir}/halt halt ${base_bindir}/systemctl 300
update-alternatives --install ${base_sbindir}/reboot reboot ${base_bindir}/systemctl 300
update-alternatives --install ${base_sbindir}/shutdown shutdown ${base_bindir}/systemctl 300
update-alternatives --install ${base_sbindir}/poweroff poweroff ${base_bindir}/systemctl 300
}

pkg_prerm_systemd () {
update-alternatives --remove init ${base_libdir}/systemd/systemd
update-alternatives --remove halt ${base_bindir}/systemctl
update-alternatives --remove reboot ${base_bindir}/systemctl
update-alternatives --remove shutdown ${base_bindir}/systemctl
update-alternatives --remove poweroff ${base_bindir}/systemctl
}
