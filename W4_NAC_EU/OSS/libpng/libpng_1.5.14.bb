SUMMARY = "PNG Library"
DESCRIPTION = "PNG Library"
HOMEPAGE = "http://www.libpng.org/"
SECTION = "libs"
LICENSE = "Libpng"
DEPENDS = "zlib"
PRIORITY = "required"
PR = "r6"
LIBV = "15"

SRC_URI = "http://sourceforge.net/projects/libpng/files/libpng${LIBV}/older-releases/${PV}/libpng-${PV}.tar.xz \
	   file://adding-zlib-h.patch \
           file://0001-libpng-Fixed-CVE-2014-9495.patch \
           file://0001-libpng-CVE-2015-8126-patch-1-Reject-att.patch \
           file://0002-libpng-CVE-2015-8126-patch-2-Prevent-re.patch \
           file://0003-libpng-CVE-2015-8126-patch-3-Silently-t.patch \
           file://0004-libpng-CVE-2015-8126-patch-4-Clean-up-c.patch \
           file://0005-libpng-CVE-CVE-2015-8472-Fixed-new-bug-.patch \
          "

S = "${WORKDIR}/libpng-${PV}"

inherit autotools binconfig pkgconfig

BBCLASSEXTEND = "native"

EXTRA_OECONF += " --disable-static --enable-arm-neon"

PACKAGES =+ "libpng15"
ALLOW_EMPTY_${PN} = "1"
FILES_${PN} = " "
FILES_libpng15 = "${libdir}/libpng15.so.*"
FILES_${PN}-dev = "${includedir} ${libdir}/lib*.so ${libdir}/*.la \
                ${libdir}/*.a ${libdir}/pkgconfig \
                ${datadir}/aclocal ${bindir} ${sbindir}"

SRC_URI[md5sum] = "94284b01d62ca43c5eb3f6702db08ed8"
SRC_URI[sha256sum] = "1459488e1b58d3be1c798453cf40c522c05bd66b61156cd51f469f17dff87b54"
