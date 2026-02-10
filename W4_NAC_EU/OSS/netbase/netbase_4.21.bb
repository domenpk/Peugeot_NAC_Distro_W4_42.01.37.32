# Copyright (c) 2013 for systemd modifications Mentor Graphics, Inc.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

DESCRIPTION = "This package provides the necessary \
infrastructure for basic TCP/IP based networking."
SECTION = "base"
LICENSE = "GPLv2"
PR = "r48"

SRC_URI_OVERRIDES_PACKAGE_ARCH = "1"

SRC_URI = "\
  http://developer.irexnet.com/pub/iOn/Sources/1.0/Third%20party/all/netbase-${PV}.tar.gz \
  file://001-netbase-option-file.patch \
  file://002-netbase-hosts-file.patch \
  file://003-netbase-interface-file.patch \
  file://004-netbase-networking-service-file.patch \
  file://005-netbase-systemd-networking-script-file.patch \
"

inherit systemd

do_install () {
	install -d ${D}${sysconfdir}/network
	install -m 0644 ${S}/options ${D}${sysconfdir}/network/options
	install -m 0644 ${S}/hosts ${D}${sysconfdir}/hosts
	install -m 0644 etc-rpc ${D}${sysconfdir}/rpc
	install -m 0644 etc-protocols ${D}${sysconfdir}/protocols
	install -m 0644 etc-services ${D}${sysconfdir}/services
	install -m 0644 ${S}/interfaces ${D}${sysconfdir}/network/interfaces

	# created and added the networking service for systemd which will add start the service at bootup
	install -d ${D}${base_libdir}/systemd/
	install -m 0755 ${S}/systemd-networking-script ${D}${base_libdir}/systemd/
	install -d ${D}${base_libdir}/systemd/system/
	install -m 0644 ${S}/networking.service ${D}${base_libdir}/systemd/system/

}

CONFFILES_${PN} = "${sysconfdir}/network/options ${sysconfdir}/hosts \
                   ${sysconfdir}/network/interfaces ${sysconfdir}/rpc \
                   ${sysconfdir}/protocols ${sysconfdir}/services"

PACKAGES += "${PN}-systemd"

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE_${PN}-systemd = "networking.service"

# Include systemd networking script to netbase-systemd
FILES_${PN}-systemd += " ${base_libdir}/systemd/system/networking.service \
			 ${base_libdir}/systemd/systemd-networking-script"
