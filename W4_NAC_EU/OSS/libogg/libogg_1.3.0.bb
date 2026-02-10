SECTION = "libs"
DESCRIPTION = "libogg is the bitstream and framing library \
for the Ogg project. It provides functions which are \
necessary to codec libraries like libvorbis."
LICENSE = "BSD"

PR = "r4.1"

SRC_URI = "http://downloads.xiph.org/releases/ogg/libogg-${PV}.tar.gz"

inherit autotools pkgconfig

EXTRA_OECONF += " --disable-static"

SRC_URI[md5sum] = "0a7eb40b86ac050db3a789ab65fe21c2"
SRC_URI[sha256sum] = "a8de807631014615549d2356fd36641833b8288221cea214f8a72750efe93780"

do_stage () {
	oe_libinstall -so -C src libogg ${STAGING_LIBDIR}

	install -d ${STAGING_INCDIR}/ogg
	(cd ${S}/include/ogg; cp config_types.h ogg.h os_types.h ${STAGING_INCDIR}/ogg/)
	install -m 0644 ${S}/ogg.m4 ${STAGING_DATADIR}/aclocal/
}
