# Copyright (c) 2010 MontaVista Software, LLC.  All rights reserved.
#
# Released under the MIT license (see LICENSE.MIT for the terms)

PR .= ".5"

# This package is fairly bizarre from a build point of view, but the
# recipe does a bizarre thing with sed.  Fix it up.
do_install() {
    export PKG_BIN_DIR=${D}${bindir}
    export PKG_SBIN_DIR=${D}${sbindir}
    export PKG_LIB_DIR=${D}${libdir}
    export PKG_DEVLIB_DIR=${D}${libexecdir}
    export PKG_INC_DIR=${D}${includedir}
    export PKG_MAN_DIR=${D}${mandir}
    export PKG_DOC_DIR=${D}${datadir}/doc/acl
    export PKG_LOCALE_DIR=${D}${datadir}/locale
    # ensure the subdir Makefile do not use the (wrong) variable overrides from the include file
    export MAKE="${MAKE} -e"

    oe_runmake -e install install-dev install-lib

    # Removed -e s:${STAGING_LIBDIR}:${libdir}:g  from the following so
    # -L/usr/lib wouldn't get into the build.
    sed -i -e s:installed=yes:installed=no: ${D}${libdir}/libacl.la

    # Move .a and .la into libdir and remove symlinks pointing to ${S}
    for file in ${D}${libexecdir}/*a ; do
        rm ${D}${libdir}/$(basename $file)
        mv $file ${D}${libdir}
    done
    rm -rf ${D}${libexecdir}
    rm -rf ${D}/usr/lib/*.a

    # add execute permissions so that 'runstrip' could operate over the library
    chmod +x ${D}${libdir}/libacl.so.*
}
