# Copyright (c) 2010,2011-2012 MontaVista Software LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".10"

INITSCRIPT_PACKAGES += "dhcp-relay"
INITSCRIPT_NAME_dhcp-relay = "dhcp-relay"
INITSCRIPT_PARAMS_dhcp-relay = "start 30 2 3 4 5 . stop 20 0 1 6 ."

INITSCRIPT_PARAMS_dhcp-server = "start 30 2 3 4 5 . stop 20 0 1 6 ."

SRC_URI += "file://dhcp-server.service \
            file://dhcp-relay.service \
            file://relay-options.sh \
	    file://bash-depedency-removal-dhclient-script.patch \
	    file://path-change-resolv.conf-dhclient-script.patch \
	    file://path-change-resolv.conf-dhclient-script-2.patch \
            "

inherit systemd

SYSTEMD_PACKAGES = "${PN}-server-systemd ${PN}-relay-systemd"
SYSTEMD_SERVICE_${PN}-server-systemd = "dhcp-server.service"
SYSTEMD_SERVICE_${PN}-relay-systemd = "dhcp-relay.service"
PACKAGES += "${SYSTEMD_PACKAGES}"

FILES_${PN}-relay-systemd += "${sysconfdir}/dhcp/relay-options.sh"

do_install_append () {
    install -d ${D}${sysconfdir}/dhcp
    install -m 0755 ${WORKDIR}/relay-options.sh ${D}${sysconfdir}/dhcp
    ln -sf /var/run/resolv.conf ${D}/etc/resolv.conf
}

# So that dhcp-dev will install
ALLOW_EMPTY_dhcp = "1"
