require glib.inc

PR = "r21"
PE = "1"

DEPENDS += "libffi python-argparse-native zlib"
DEPENDS_virtclass-native += "libffi-native python-argparse-native zlib-native"

SHRT_VER = "${@d.getVar('PV',1).split('.')[0]}.${@d.getVar('PV',1).split('.')[1]}"

MG_SUFFIX = "-mg1"

SRC_URI = "ftp://example.com/glib-${PV}${MG_SUFFIX}.tar.gz \
           file://0002-Patchify-Integrate-configure-libtool.patch \
           file://0003-Patchify-Integrate-60_wait-longer-for-threads-to-die.patch \
           file://0004-Patchify-Integrate-glib-2.0_fix_for_x32.patch \
           file://0005-Patchify-Integrate-nodbus.patch \
           file://0006-Patchify-Integrate-wrappers_g_once_init.patch \
	   file://0007-Patchify-Integrate-test_g_once_init.patch \
	   file://0008-Patchify-Integrate-glib-gdbus-codegen-on-adk.patch \
	   file://glib-remove-headers-warning.patch \
	   file://0001-CSP_WZ-27468-glib-add-patch-header-to-memory.patch.patch \
	   file://0002-CSP_WZ-27468-glib-add-patch-header-to-libcharset-gli.patch \
	   "
SRC_URI[md5sum] = "b0640bbe9d21409aa1a923f687b32be4"
SRC_URI[sha256sum] = "d32ccc9281762ac3c444384e6f2e34cc5829d189583d4280ff04b6a91c8ba622"

# Only apply this patch for target recipe on uclibc
SRC_URI_append_libc-uclibc = " ${@['', 'file://0011-Patchify-Integrate-no-iconv.patch']['${PN}' == '${BPN}']}"

SRC_URI_append_virtclass-native = " file://0012-Patchify-Integrate-glib-gettextize-dir.patch"
BBCLASSEXTEND = "native"

do_configure_prepend() {
  # missing ${topdir}/gtk-doc.make and --disable-gtk-doc* is not enough, because it calls gtkdocize (not provided by gtk-doc-native)
  sed -i '/^docs/d' ${S}/configure.ac
  sed -i 's/SUBDIRS = . m4macros glib gmodule gthread gobject gio tests po docs/SUBDIRS = . m4macros glib gmodule gthread gobject gio tests po/g' ${S}/Makefile.am
  sed -i -e "s:TEST_PROGS += gdbus-serialization::g"  ${S}/gio/tests/Makefile.am
}

do_install_append() {
  # remove some unpackaged files
  rm -f ${D}${libdir}/gdbus-2.0/codegen/*.pyc
  rm -f ${D}${libdir}/gdbus-2.0/codegen/*.pyo
  # and empty dirs
  rmdir ${D}${libdir}/gio/modules/
  rmdir ${D}${libdir}/gio/
}

PACKAGES += "${PN}-codegen"
FILES_${PN}-codegen = "${libdir}/gdbus-2.0/codegen/*.py"
FILES_${PN} += "${datadir}/glib-2.0/gettext/mkinstalldirs ${datadir}/glib-2.0/gettext/po/Makefile.in.in"
