require libtool.inc
PR = "${INC_PR}.7"
MG_SUFFIX = "-mg1"

SRC_URI = "ftp://example.com/libtool-${PV}${MG_SUFFIX}.tar.gz \
	   file://0001-patchify-Integrate-prefix-manpage-fix.patch \	   
	  "
S = "${WORKDIR}/libtool-${PV}"

PACKAGES =+ "libltdl libltdl-dev libltdl-dbg"
FILES_${PN} += "${datadir}/aclocal*"
FILES_libltdl = "${libdir}/libltdl.so.*"
FILES_libltdl-dev = "${libdir}/libltdl.* ${includedir}/ltdl.h"
FILES_libltdl-dbg = "${libdir}/.debug/"

inherit autotools

EXTRA_AUTORECONF = "--exclude=libtoolize"

do_stage () {
       install -d ${STAGING_INCDIR}/libltdl
       install -m 0644 libltdl/ltdl.h ${STAGING_INCDIR}/
       install -m 0644 libltdl/libltdl/*.h ${STAGING_INCDIR}/libltdl/
       oe_libinstall -so -C libltdl libltdl ${STAGING_LIBDIR}
}

SRC_URI[md5sum] = "eaa1dfe9fe80b0c6d1c09934f617fc38"
SRC_URI[sha256sum] = "2b0dac3ee9e437dabe39fb6d5083ca1bb9d9b51dba6ea71a41511d30c5914c5c"
