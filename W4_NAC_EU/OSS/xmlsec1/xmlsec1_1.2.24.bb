SUMMARY = "XML Security Library is a C library based on LibXML2"
DESCRIPTION = "\
    XML Security Library is a C library based on \
    LibXML2 and OpenSSL. The library was created with a goal to support major \
    XML security standards "XML Digital Signature" and "XML Encryption". \
    "
HOMEPAGE = "http://www.aleksey.com/xmlsec/"
DEPENDS = "libtool libxml2 libxslt openssl zlib libgpg-error"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://COPYING;md5=352791d62092ea8104f085042de7f4d0"
PR="r0"

SECTION = "libs"

SRC_URI = "http://www.aleksey.com/xmlsec/download/${BP}.tar.gz \
    file://fix-ltmain.sh.patch \
    file://change-finding-path-of-nss.patch \
    file://makefile-ptest.patch \
    file://xmlsec1-examples-allow-build-in-separate-dir.patch \
    file://run-ptest \
    "

SRC_URI[md5sum] = "2f4944356b69ea14c18814d9248fbbd8"
SRC_URI[sha256sum] = "99a8643f118bb1261a72162f83e2deba0f4f690893b4b90e1be4f708e8d481cc"

inherit autotools_base pkgconfig

CFLAGS += "-I${STAGING_INCDIR}/nspr4 -I${STAGING_INCDIR}/nss3"
CPPFLAGS += "-I${STAGING_INCDIR}/nspr4 -I${STAGING_INCDIR}/nss3"

EXTRA_OECONF = "\
    --with-nss=${STAGING_LIBDIR}/../.. --with-nspr=${STAGING_LIBDIR}/../.. \
    --without-gnutls --without-gcrypt \
    "

PACKAGES = "${PN} ${PN}-dbg ${PN}-doc \
libxmlsec1 libxmlsec1-doc libxmlsec1-dev libxmlsec1-dbg \
libxmlsec1-gnutls libxmlsec1-gnutls-dbg \
libxmlsec1-openssl libxmlsec1-openssl-dbg \
libxmlsec1-nss libxmlsec1-nss-dbg"

FILES_${PN} = "${bindir}/xmlsec1"
FILES_${PN}-dbg = "${bindir}/.debug/xmlsec1"
FILES_${PN}-doc = "${mandir}/man1/xmlsec1.1"

FILES_libxmlsec1 = "${libdir}/libxmlsec1.so*"
FILES_libxmlsec1-doc = "${docdir}/xmlsec1 ${mandir}/man1/xmlsec1-config.1"
SECTION_libxmlsec1-doc = "doc"

FILES_libxmlsec1-dbg = "${libdir}/.debug/libxmlsec1.*"
RDEPENDS_libxmlsec1-dbg = "libxmlsec1 (= ${EXTENDPV})"

FILES_libxmlsec1-dev = "${libdir}/*.la ${datadir}/aclocal ${libdir}/pkgconfig ${includedir} ${bindir}/xmlsec1-config"
RDEPENDS_libxmlsec1-dev = "libxmlsec1 (= ${EXTENDPV})"
SECTION_libxmlsec1-dev = "devel"

FILES_libxmlsec1-gnutls = "${libdir}/libxmlsec1-gnutls.so.*"
FILES_libxmlsec1-gnutls-dbg = "${libdir}/.debug/libxmlsec1-gnutls.*"
RRECOMMENDS_libxmlsec1-gnutls-dbg = "libxmlsec1-gnutls (= ${EXTENDPV})"

FILES_libxmlsec1-openssl = "${libdir}/libxmlsec1-openssl.so*"
FILES_libxmlsec1-openssl-dbg = "${libdir}/.debug/libxmlsec1-openssl.*"
RRECOMMENDS_libxmlsec1-openssl-dbg = "libxmlsec1-openssl (= ${EXTENDPV})"

FILES_libxmlsec1-nss = "${libdir}/libxmlsec1-nss.so.*"
FILES_libxmlsec1-nss-dbg = "${libdir}/.debug/libxmlsec1-nss.*"
RRECOMMENDS_libxmlsec1-nss-dbg = "libxmlsec1-nss (= ${EXTENDPV})"

RDEPENDS_${PN}-ptest += "${PN}-dev"
INSANE_SKIP_${PN}-ptest += "dev-deps"

PTEST_EXTRA_ARGS = "top_srcdir=${S} top_builddir=${B}"

do_compile_ptest () {
    oe_runmake -C ${S}/examples ${PTEST_EXTRA_ARGS} all
}

do_install_append() {
  #  sed -i -e "s@${STAGING_DIR_HOST}@@g" ${D}${bindir}/xmlsec1-config
}

do_install_ptest () {
    oe_runmake -C ${S}/examples DESTDIR=${D}${PTEST_PATH} ${PTEST_EXTRA_ARGS} install-ptest
}
