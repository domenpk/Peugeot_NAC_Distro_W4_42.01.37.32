DESCRIPTION = "Dnsmasq is a lightweight, easy to configure DNS forwarder and DHCP server."
HOMEPAGE = "http://www.thekelleys.org.uk/dnsmasq/doc.html"
SECTION = "console/network"
LICENSE = "GPLv2"

PR = "r9"

#at least versions 2.15 and prior are moved to the archive folder on the server
SRC_URI = "http://www.thekelleys.org.uk/dnsmasq/${@['archive/', ''][float(bb.data.getVar('PV',d,1).split('.')[1]) > 15]}dnsmasq-${PV}.tar.gz;name=dnsmasq-${PV} \
	   file://001-dnsmasq-configuration-file.patch;apply=yes \
	   file://002-dnsmasq-init-script-file.patch;apply=yes \
	   file://0001-CSP_WZ-27468-dnsmasq-add-patch-source-information.patch \
	   file://0001-CSP_WZ-27986-dnsmasq-add-patch-source-information.patch"


do_install () {
        oe_runmake "PREFIX=${D}${prefix}" \
                   "BINDIR=${D}${bindir}" \
                   "MANDIR=${D}${mandir}" \
                   install
        install -d ${D}${sysconfdir}/ ${D}${sysconfdir}/init.d ${D}${sysconfdir}/dnsmasq.d
	install -m 644 ${S}/dnsmasq.conf ${D}${sysconfdir}/
}

CONFFILES_${PN} = "${sysconfdir}/dnsmasq.conf"
