LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=e54c573c49435ccbbd3f6dc9e49a065e"

PR = "r4"

MG_SUFFIX = "-mg1"

SRC_URI = "ftp://example.com/libffi-${PV}${MG_SUFFIX}.tar.gz \
           file://fix-libffi.la-location.patch \
           file://0001-Modify-the-configure-script-to-use-autoconf-2.65.patch \
           file://0002-Modify-execlibdir-setting.patch"

SRC_URI[md5sum] = "a9e494e20a3d8f6f8397083216d83566"
SRC_URI[sha256sum] = "6ea9a8328b2a873d6fbbcc23fb3a9928988a8b431d2b1d85bce9e554264bf3cb"

EXTRA_OECONF += "--disable-builddir --disable-static"

inherit autotools

FILES_${PN}-dev += "${libdir}/libffi-${PV}"

BBCLASSEXTEND = "native"

do_install_append() {
        install -d ${D}${includedir}
        mv ${D}${libdir}/libffi-${PV}/include/* ${D}${includedir}/ || true
}

