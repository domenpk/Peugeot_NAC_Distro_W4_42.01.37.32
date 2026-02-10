DESCRIPTION = "libjpeg is a library for handling the JPEG (JFIF) image format."
LICENSE = "IJG"
SECTION = "libs"
PRIORITY = "required"
PR = "r4"

# TODO: really needed?
RPROVIDES_${PN} = "jpeg"

MG_SUFFIX = "-mg1"

SRC_URI = "\
    ftp://example.com/jpegsrc.v${PV}${MG_SUFFIX}.tar.gz \
    file://0001-configure-make-jpeg-work-with-older-autotools.patch \
    "
S = "${WORKDIR}/jpeg-${PV}"

inherit autotools

EXTRA_OECONF += " --disable-static"
CFLAGS_append = " -D_REENTRANT"

PACKAGES =+ "${PN}-tools "
FILES_${PN}-tools = "${bindir}/*"

BBCLASSEXTEND = "native"

SRC_URI[md5sum] = "aae2d838a0c39a67bdaaae7906703e36"
SRC_URI[sha256sum] = "086139adfb3d96caf30ede9b84f7f46ba1c05f9806c4d9f0339f813a56389f1a"
