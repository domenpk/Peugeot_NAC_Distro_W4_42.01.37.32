# Copyright (c) 2012 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".9"

SRC_URI += "file://0009-Patchify-Integrate-qsort_r_dont_check.patch \
	    file://0010-Patchify-Integrate-glib-mkenums-interpreter.patch \
	    file://0013-GVariant-add-preconditions-to-ref.-counting-function.patch \
	    file://0001-GBytes-A-new-type-for-an-immutable-set-of-bytes.patch \
	    file://0002-GBytes-add-a-size-argument-to-g_bytes_get_data.patch  \
	    "

do_stage () {
        autotools_stage_all
        install -d ${STAGING_INCDIR}/glib-2.0/glib
        install -m 0755 ${S}/glib/glibconfig.h ${STAGING_INCDIR}/glib-2.0/glibconfig.h
        install -d ${STAGING_DATADIR}/aclocal
        install -m 0644 ${S}/m4macros/glib-2.0.m4 ${STAGING_DATADIR}/aclocal/glib-2.0.m4
        install -m 0644 ${S}/m4macros/glib-gettext.m4 ${STAGING_DATADIR}/aclocal/glib-gettext.m4
}

do_stage_virtclass-native () {
        install -m 0755 gobject/glib-mkenums ${STAGING_BINDIR}/
        install -m 0755 gobject/.libs/glib-genmarshal ${STAGING_BINDIR}/
        install -m 0755 ${S}/gio/glib-compile-schemas ${STAGING_BINDIR}/
        install -m 0755 glib-gettextize ${STAGING_BINDIR}/
        oe_libinstall -so -C glib libglib-2.0 ${STAGING_LIBDIR}
        oe_libinstall -so -C gmodule libgmodule-2.0 ${STAGING_LIBDIR}
        oe_libinstall -so -C gthread libgthread-2.0 ${STAGING_LIBDIR}
        oe_libinstall -so -C gobject libgobject-2.0 ${STAGING_LIBDIR}
        oe_libinstall -so -C gio libgio-2.0 ${STAGING_LIBDIR}
        autotools_stage_includes
        install -d ${STAGING_INCDIR}/glib-2.0/glib
        install -m 0755 ${S}/glib/glibconfig.h ${STAGING_INCDIR}/glib-2.0/glibconfig.h
        install -d ${STAGING_DATADIR}/aclocal
        install -m 0644 ${S}/m4macros/glib-2.0.m4 ${STAGING_DATADIR}/aclocal/glib-2.0.m4
        install -m 0644 ${S}/m4macros/glib-gettext.m4 ${STAGING_DATADIR}/aclocal/glib-gettext.m4
        install -d ${STAGING_DATADIR}/glib-2.0/gettext/po
        install -m 0755 mkinstalldirs ${STAGING_DATADIR}/glib-2.0/gettext/
        install -m 0644 po/Makefile.in.in ${STAGING_DATADIR}/glib-2.0/gettext/po/
}

do_install_virtclass-native () {
	:
}

PACKAGES =+ "gobject-2.0 gmodule-2.0 gthread-2.0 gio-2.0 "
LEAD_SONAME = "libglib-2.0.*"
FILES_glib-2.0-utils = "${bindir}/*"
FILES_${PN} = "${libdir}/lib*so.* ${libdir}/gio/modules/*.so"
FILES_${PN}-dev += "${libdir}/glib-2.0 ${datadir}/glib-2.0 ${libdir}/gio/modules/*.la"
FILES_${PN}-dbg += "${libdir}/gio/modules/.debug  ${libdir}/.debug"
FILES_gmodule-2.0 = "${libdir}/libgmodule-2.0.so.*"
FILES_gobject-2.0 = "${libdir}/libgobject-2.0.so.*"
FILES_gio-2.0 = "${libdir}/libgio-2.0.so.*"
FILES_gthread-2.0 = "${libdir}/libgthread-2.0.so.*"

# Let various glib components end up in glib package
# for compatibility (with binary packages from Maemo).
FILES_gthread-2.0_chinook-compat = ""
FILES_gmodule-2.0_chinook-compat = ""
FILES_gobject-2.0_chinook-compat = ""
FILES_gio-2.0_chinook-compat = ""
