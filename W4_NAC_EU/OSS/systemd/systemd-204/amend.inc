# Copyright (c) 2013 Mentor Graphics, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".19"

PROVIDES += "udev-utils"
RPROVIDES = ""

#Udev packages

PACKAGES += " systemd-udev-hwdb systemd-udev systemd-udev-dev systemd-udev-staticdev systemd-libudev systemd-libgudev systemd-udev-utils systemd-analyze systemd-mediamount "

SYSTEMD_SERVICE += "media.automount"

RPROVIDES_systemd-udev = "udev"
RPROVIDES_systemd-udev-dev = "udev-dev"
RPROVIDES_systemd-udev-staticdev = "udev-staticdev"
RPROVIDES_systemd-libudev = "libudev"
RPROVIDES_systemd-libgudev = "libgudev"
RPROVIDES_systemd-udev-utils = "udev-utils"
FILES_systemd-libudev = "${libdir}/libudev.so.*"
FILES_systemd-libgudev = "${libdir}/libgudev*.so.*"
FILES_systemd-udev-utils = "${bindir}/udevadm"
FILES_systemd-udev-hwdb = "${libdir}/udev/hwdb.d/*"
FILES_systemd-udev = " \
                     ${sysconfdir}/udev/* \
                     ${libdir}/udev/* \
                     ${libexecdir}/udev/* \
                     "
FILES_systemd-mediamount = " \
                      /lib/systemd/system/media.automount \
                      /lib/systemd/system/media.mount"

FILES_systemd-udev-staticdev = " \
                               ${libdir}/libgudev-1.0.a \
                               ${libdir}/libudev.a \
                               "
FILES_systemd-udev-dev = " \
                         ${includedir}/gudev* \
                         ${includedir}/libudev.h \
                         ${libdir}/pkgconfig/gudev* \
                         ${libdir}/pkgconfig/libudev* \
                         ${libdir}/libgudev-1.0.la \
                         ${libdir}/libgudev-1.0.so \
                         ${libdir}/libudev.la \
                         ${libdir}/libudev.so \
                         ${datadir}/pkgconfig/udev.pc \
                         "

RDEPENDS_systemd += " systemd-udev-utils libblkid"

FILES_systemd-analyze = "${bindir}/systemd-analyze"
FILES_systemd = "${base_bindir}/systemd \
                 ${bindir}/systemctl \
                 ${bindir}/systemd-ask-password \
                 ${bindir}/systemd-cat \
                 ${bindir}/systemd-cgls \
                 ${bindir}/systemd-cgtop \
                 ${bindir}/systemd-delta \
                 ${bindir}/systemd-detect-virt \
                 ${bindir}/systemd-inhibit \
                 ${bindir}/systemd-machine-id-setup \
                 ${bindir}/systemd-notify \
                 ${bindir}/systemd-nspawn \
                 ${bindir}/systemd-stdio-bridge \
                 ${bindir}/systemd-tmpfiles \
                 ${bindir}/systemd-tty-ask-password-agent \
                 ${bindir}/journalctl \
                 ${bindir}/loginctl \
                 ${datadir}/dbus-1/services \
                 ${datadir}/dbus-1/system-services \
                 ${datadir}/polkit-1 \
                 ${datadir}/${PN} \
		 ${sysconfdir}/binfmt.d \
                 ${sysconfdir}/sysctl.d \
                 ${sysconfdir}/modules-load.d \
                 ${sysconfdir}/dbus-1 \
                 ${sysconfdir}/xdg \
                 ${sysconfdir}/${PN} \
                 ${libdir}/systemd \
                 ${libexecdir}/udev/rules.d/70-uaccess.rules \
                 ${libexecdir}/udev/rules.d/71-seat.rules \
                 ${libexecdir}/udev/rules.d/73-seat-late.rules \
                 ${libexecdir}/udev/rules.d/99-systemd.rules  \
                 ${libdir}/security/*.so \
                 ${libdir}/tmpfiles.d/x11.conf \
                 ${libdir}/modules-load.d \
                 ${libdir}/ntp-units.d \
                 ${libdir}/binfmt.d \
                 ${libdir}/sysctl.d \
                 ${libdir}/sysctl.d/coredump.conf \
                 ${libdir}/security \
                 ${libdir}/libsystemd*${SOLIBS} \
                 ${libexecdir}/systemd \
                 ${localstatedir} \
		 /etc/cgroups \
                 "

FILES_systemd-dbg = "${libdir}/systemd/.debug \
                   ${libdir}/systemd/*/.debug \
                   ${libdir}/security/.debug/ \
                   ${libdir}/udev/.debug \
                   ${bindir}/.debug \
                   ${libdir}/.debug \
                   ${prefix}/src/debug/ \
                   ${base_bindir}/.debug \
                   "
FILES_systemd-dev = "${libdir}/security/*.la \
                   ${datadir}/dbus-1/interfaces/ \
                   ${includedir}/systemd/ \
                   ${libdir}/pkgconfig/libsystemd-*.pc \
                   ${libdir}/libsystemd-*.la \
                   ${datadir}/pkgconfig/systemd.pc \
                   ${libdir}/libsystemd*${SOLIBSDEV} \
                   ${sysconfdir}/rpm/macros.systemd \
                   "
FILES_systemd-staticdev = ""


pkg_postinst_systemd () {
  if ! getent group systemd-journal >/dev/null; then
	addgroup --system systemd-journal
  fi
  update-alternatives --install ${base_sbindir}/init init ${base_bindir}/systemd 300
  update-alternatives --install ${base_sbindir}/halt halt ${bindir}/systemctl 300
  update-alternatives --install ${base_sbindir}/reboot reboot ${bindir}/systemctl 300
  update-alternatives --install ${base_sbindir}/shutdown shutdown ${bindir}/systemctl 300
  update-alternatives --install ${base_sbindir}/poweroff poweroff ${bindir}/systemctl 300
}

pkg_postrm_systemd () {
  if getent group systemd-journal >/dev/null; then
	delgroup systemd-journal || true
  fi
}

pkg_prerm_systemd () {
  update-alternatives --remove init ${base_bindir}/systemd
  update-alternatives --remove halt ${bindir}/systemctl
  update-alternatives --remove reboot ${bindir}/systemctl
  update-alternatives --remove shutdown ${bindir}/systemctl
  update-alternatives --remove poweroff ${bindir}/systemctl
}

do_install_append() {
   rm -f ${D}${sysconfdir}/systemd/system/getty.target.wants/getty@tty1.service
   sed -i -e "s:\#LogLevel=info:LogLevel=emerg:" ${D}${sysconfdir}/systemd/system.conf
   
   #automount usb for RO FS
   install -d ${D}/lib
   install -d ${D}/lib/systemd
   install -d ${D}/lib/systemd/system
   install 0555 -d ${D}/media
   install ${S}/${PATCHIFY_PATH}/media.mount ${D}/lib/systemd/system/media.mount
   install ${S}/${PATCHIFY_PATH}/media.automount ${D}/lib/systemd/system/media.automount
   install -m 0644 ${S}/cgroups ${D}/etc/cgroups
}
