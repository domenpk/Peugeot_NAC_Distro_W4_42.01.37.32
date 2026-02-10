PR .= ".2"

EXTRA_OECONF += "--with-data-packaging=archive"

do_configure() {
	libtoolize --force
	gnu-configize --force
	oe_runconf
}


do_install_append() {
	sed -i -e 's#^CFLAGS.*#CFLAGS = $(THREADSCFLAGS)#g' \
		-e 's:^#CXXFLAGS.*:#CXXFLAGS = $(THREADSCXXFLAGS):g' \
		${D}/usr/lib/pkgconfig/*.pc
}

SYSROOT_PREPROCESS_FUNCS += "icu_sysroot_preprocess"

# We need to append this so it runs *after* binconfig's preprocess function
icu_sysroot_preprocess () {
        sed -i -e s:^prefix=:prefix=\"${STAGING_DIR_TARGET}/usr\": ${SYSROOT_DESTDIR}${STAGING_BINDIR_CROSS}/icu-config
	sed -i -e 's#^CFLAGS.*#CFLAGS = $(THREADSCFLAGS)#g' \
		-e 's:^#CXXFLAGS.*:#CXXFLAGS = $(THREADSCXXFLAGS):g' \
		${SYSROOT_DESTDIR}/${STAGING_LIBDIR}/pkgconfig/*.pc
}
