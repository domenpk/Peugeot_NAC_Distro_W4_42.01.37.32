# Copyright (c) 2010-2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".11"
SRC_URI += "file://md5.patch;apply=yes \
    file://ntp-4.2.2_p3-nano.patch;apply=yes \
    file://CVE-2009-0021.patch;apply=yes \
    file://CVE-2009-0159.patch;apply=yes \
    file://CVE-2009-1252.patch;apply=yes \
    file://CVE-2009-3563.patch;apply=yes \
    file://ntpdate.service.patch;apply=yes \
    file://ntpd.service.patch;apply=yes \
    file://remove_adjtimex.c_ntif.h.patch;apply=yes \
    file://0001-CSP_WZ-20735-ntp-CVE-2014-9295-buffer-overflows-in-n.patch;apply=yes \
"

EXTRA_OECONF = " ${@base_contains('DISTRO_FEATURES', 'ipv6', '--enable-ipv6', '--disable-ipv6', d)}"

TARGET_CFLAGS += " ${@base_contains('DISTRO_FEATURES', 'ipv6', '-D_GNU_SOURCE', ' ', d)}"

inherit systemd

PACKAGES += "${PN}-systemd"

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE_${PN}-systemd = "ntpd.service ntpdate.service"
