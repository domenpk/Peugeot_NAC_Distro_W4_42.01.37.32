require iptables.inc
inherit autotools

DEPENDS += "libnfnetlink linux"

EXTRA_OECONF = "--with-kernel=${STAGING_INCDIR} \
                ${@base_contains('DISTRO_FEATURES', 'ipv6', '', '--disable-ipv6', d)}"

PR = "${INC_PR}.2"

SRC_URI[md5sum] = "536d048c8e8eeebcd9757d0863ebb0c0"
SRC_URI[sha256sum] = "52004c68021da9a599feed27f65defcfb22128f7da2c0531c0f75de0f479d3e0"

PACKAGES =+ "${PN}-osf"

FILES_${PN}-osf = "${sbindir}/nfnl_osf ${datadir}/xtables"
