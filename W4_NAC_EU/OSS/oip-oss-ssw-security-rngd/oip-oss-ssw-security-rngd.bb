############################################################################  
# %name:              oip-oss-ssw-security-rngd.bb %
# %version:           9.1.2 %
# %created_by:        uid65835 %
# %date_created:      Fri Apr 28 12:06:57 2017 %
#
# Author initial:     Victor Marian Popa
# Date initial:       2013-06-07
#
#
# Description:        Random Number Generator daemon       
# History
# 27.11.2013          Victor Marian Popa  Update MVPREMIRRORS in order to avoid sources to be retrieved from the remote server
############################################################################

DESCRIPTION = "Random Number Generator daemon"
HOMEPAGE = "http://sourceforge.net/projects/gkernel"
SECTION = "devel"
LICENSE = "GPLv2"
PR      = "r0"
PV      = "5"

BUILDROOT = "${BUILDROOT_CPI_OSS}"

MVPREMIRRORS = "http://.*/.*/.*/.*/.* file:////${BUILDROOT}/OSS_SSW/src/Security/rngd/src/"

SRC_URI = " \
           http://downloads.sourceforge.net/project/gkernel/rng-tools/4/rng-tools-4.tar.gz \
           file:////${BUILDROOT}/OSS_SSW/src/Security/rngd/service/rngd.service   \
           file:////${BUILDROOT}/OSS_SSW/src/Security/rngd/service/80-rngd.rules  \
"

SRC_URI[md5sum] = "ae89dbfcf08bdfbea19066cfbf599127"
SRC_URI[80-rngd.rules.md5sum] = "870c7cbab27a44fe86502a2eb0f75e04"
SRC_URI[rngd.service.md5sum] = "9b8b855fa1afc16f8ed315cff67aac4f"

SRC_URI[sha256sum] = "b71bdfd4222c05e8316001556be90e1606f2a1bac3efde60153bd84e873cc195"
SRC_URI[80-rngd.rules.sha256sum] = "b8991705bea5176d2deeff6322e3f177af11b274a66514358209f95fd27ddd49"
SRC_URI[rngd.service.sha256sum] = "245ceda8df303c0cdb6ea4136becfb2d12272c5accaa1541586ece2a94d89738"

S="${WORKDIR}/rng-tools-4"

inherit autotools systemd

SYSTEMD_PACKAGES = "${PN}-systemd"
SYSTEMD_SERVICE = "rngd.service"

do_install () {
    install -d ${D}${systemd_unitdir}/system
    install -d ${D}${libdir}/udev/rules.d
    install -d ${D}${bindir}
    install -d ${D}${sbindir}
    install -m 0644 ${WORKDIR}/rngd.service ${D}${systemd_unitdir}/system
    install -m 0644 ${WORKDIR}/80-rngd.rules ${D}${libdir}/udev/rules.d
    install -m 0755 ${S}/rngd ${D}${sbindir}
    install -m 0755 ${S}/rngtest ${D}${bindir}
}

FILES_${PN} = "${sbindir}"
PACKAGES += "${PN}-test"
FILES_${PN}-test = "${bindir}"
PACKAGES += "${PN}-extra"
FILES_${PN}-extra = "${libdir}/"

