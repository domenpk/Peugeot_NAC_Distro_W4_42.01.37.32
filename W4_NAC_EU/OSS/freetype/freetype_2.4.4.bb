DESCRIPTION = "Freetype font rendering library"
SECTION = "libs"
LICENSE = "FTL"
PR = "r8"
DEPENDS = "zlib"

SRC_URI = "\
  ${SOURCEFORGE_MIRROR}/freetype/freetype-${PV}.tar.bz2 \
  file://no-hardcode.patch \
  file://libtool-tag.patch \
  file://fix-configure.patch \
"

S = "${WORKDIR}/freetype-${PV}"

inherit autotools pkgconfig binconfig

EXTRA_OECONF += " --disable-static"
EXTRA_OEMAKE = "'LIBTOOL=${LIBTOOL}'"

LDFLAGS_append = " -Wl,-rpath-link -Wl,${STAGING_DIR_TARGET}${libdir}"


do_configure() {
        cd builds/unix
        libtoolize --force --copy
        aclocal -I .
        gnu-configize --force
        autoconf
        cd ${S}
        oe_runconf
}

do_configure_virtclass-native() {
        (cd builds/unix && gnu-configize) || die "failure running gnu-configize"
        oe_runconf
}

do_compile_prepend() {
	${BUILD_CC} -o objs/apinames src/tools/apinames.c
}

do_install_append() {
	rm ${D}${libdir}/*.a -rf
}

BBCLASSEXTEND = "native"

FILES_${PN} = "${libdir}/lib*.so.*"
FILES_${PN}-dev += "${bindir}"

SRC_URI[md5sum] = "b3e2b6e2f1c3e0dffa1fd2a0f848b671"
SRC_URI[sha256sum] = "4b8281c7dc4d375c6b65d3c6f4808e488a313fab47d7be82aad2c871c8480fef"

