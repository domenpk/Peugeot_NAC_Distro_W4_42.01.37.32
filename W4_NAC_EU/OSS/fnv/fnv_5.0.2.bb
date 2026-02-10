DESCRIPTION = "Fowler–Noll–Vo hash function"
SECTION = "devel"
PR = "r5"
LICENSE = "PD"

SRC_URI = "http://isthe.com/chongo/src/fnv/fnv-${PV}.tar.gz \
	   file://fix-fnv64-declaration.patch \
	   file://fix-makefile.patch \
	   file://fnv-64BIT_LONG_LONG_YES.patch \
	   file://makefile-shared-lib-creation.patch"

inherit autotools

S = "${WORKDIR}/fnv-${PV}"

do_create_srcdir () {
	cd ${WORKDIR}
	rm -rf fnv-${PV}
	mkdir fnv-${PV}
	mv fnv32.c \
	   fnv64.c \
	   fnv.h  \
	   hash_32a.c  \
	   hash_32.c \
	   hash_64a.c \
	   hash_64.c \
	   have_ulong64.c \
	   longlong.h \
	   Makefile \
	   README \
	   test_fnv.c "${WORKDIR}/fnv-${PV}"
}

addtask create_srcdir after do_unpack before do_patch


do_install () {
	install -d ${D}${bindir} ${D}${libdir} ${D}${includedir}
	install -m 0755 fnv032 fnv064 fnv132 fnv164 fnv1a32 fnv1a64 ${D}${bindir}
	install -m 0755 libfnv.so ${D}${libdir}
	install -m 0755 fnv.h longlong.h ${D}${includedir}
}

PACKAGES += "${PN}-test"

FILES_${PN} = "${libdir}"
FILES_${PN}-test = "${bindir}"
FILES_${PN}-dev = "${includedir}"

SRC_URI[md5sum] = "bf57ed5f332cbf22f47525eb093ad139"
SRC_URI[sha256sum] = "2098e6a4f3da7a8c2b29011dbdc23d93d2279fb39835dd53d770aef0d2de5892"


