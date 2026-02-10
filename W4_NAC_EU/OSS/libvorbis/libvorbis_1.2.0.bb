SECTION = "libs"
DEPENDS = "libogg"
DESCRIPTION = "Ogg Vorbis is a high-quality lossy audio codec \
that is free of intellectual property restrictions. libvorbis \
is the main vorbis codec library."
LICENSE = "BSD-3-Clause"
PR = "4"

SRC_URI = "http://downloads.xiph.org/releases/vorbis/libvorbis-${PV}.tar.gz \
	   file://r14598-CVE-2008-1420.patch;apply=yes \
	   file://r14602-CVE-2008-1419.patch;apply=yes \
	   file://r14602-CVE-2008-1423.patch;apply=yes \
	   file://get-rid-of-multiple-install.patch;apply=yes \
	  "

inherit autotools  pkgconfig

# vorbisfile.c reveals a problem in the gcc register spilling for the
# thumb instruction set...
FULL_OPTIMIZATION_thumb = "-O0"

EXTRA_OECONF = "--with-ogg-libraries=${STAGING_LIBDIR} \
		--with-ogg-includes=${STAGING_INCDIR} \
		--disable-static \
		"

do_stage () {
	oe_libinstall -so -C lib libvorbis ${STAGING_LIBDIR}
	oe_libinstall -so -C lib libvorbisfile ${STAGING_LIBDIR}
	oe_libinstall -so -C lib libvorbisenc ${STAGING_LIBDIR}

	install -d ${STAGING_INCDIR}/vorbis
	install -m 0644 include/vorbis/vorbisenc.h \
			include/vorbis/vorbisfile.h \
			include/vorbis/codec.h ${STAGING_INCDIR}/vorbis/
	install -d ${STAGING_DATADIR}/aclocal
	install -m 0644 vorbis.m4 ${STAGING_DATADIR}/aclocal/
}
