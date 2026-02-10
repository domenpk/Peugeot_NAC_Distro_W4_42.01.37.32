MAJOR_VERSION = "2.29"
require util-linux.inc

PR .= ".1"

# To support older hosts, we need to patch and/or revert
# some upstream changes.  Only do this for native packages.
OLDHOST = ""
OLDHOST_class-native = "file://util-linux-native-qsort.patch"

MG_SUFFIX = "-mg1"

SRC_URI = "ftp://example.com/util-linux-${PV}${MG_SUFFIX}.tar.xz \
            file://configure-sbindir.patch \
            file://runuser.pamd \
            file://runuser-l.pamd \
            ${OLDHOST} \
            file://ptest.patch \
            file://run-ptest \
            file://display_testname_for_subtest.patch \
            file://uuid-test-error-api.patch \
	    file://0001-libblkid-don-t-check-for-size-on-UBI-char-dev.patch \
"
SRC_URI[md5sum] = "32ef81911f78716c4021dda403f09b2e"
SRC_URI[sha256sum] = "d64a9354ff074673f4221bd375e46e03ca1c4e604aec73d380228ec70f9b30a4"

CACHED_CONFIGUREVARS += "scanf_cv_alloc_modifier=ms"

EXTRA_OECONF_class-native = "${SHARED_EXTRA_OECONF} \
                             --disable-fallocate \
			     --disable-use-tty-group \
"
EXTRA_OECONF_class-nativesdk = "${SHARED_EXTRA_OECONF} \
                                --disable-fallocate \
				--disable-use-tty-group \
"
