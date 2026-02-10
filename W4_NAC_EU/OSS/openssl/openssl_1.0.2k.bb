require openssl.inc

# For target side versions of openssl enable support for OCF Linux driver
# if they are available.
#DEPENDS += "cryptodev-linux"
DEPENDS += "cryptodev"
PR = "${INC_PR}.1"

EXTRA_OECONF += " no-ec"

CFLAGS += "-DHAVE_CRYPTODEV -DOPENSSL_NO_HEARTBEATS -DOPENSSL_NO_EC -DOPENSSL_NO_ECDH -DOPENSSL_NO_ECDSA"

LIC_FILES_CHKSUM = "file://LICENSE;md5=f9a8f968107345e0b75aa8c2ecaa7ec8"

export DIRS = "crypto ssl apps engines"
export OE_LDFLAGS="${LDFLAGS}"

SRC_URI += " \
	    file://0001-openssl-configure-target.patch \
	    file://0002-openssl-1.0.1m-shared-libs.patch \
	    file://0003-openssl-oe-ldflags-update.patch \
	    file://0004-openssl-engines-install-in-libdir-ssl.patch \
	    file://0006-openssl-debian-pic-patch.patch \
	    file://0007-openssl-debian-create-old-hash-compatibility.patch \
	    file://0008-openssl-debian-make-target.patch \
	    file://0009-openssl-debian-no-rpath.patch \
	    file://0010-openssl-debian-man-dir-path.patch \
	    file://0011-openssl-debian-add-man-section.patch \
	    file://0012-openssl-debian-remove-symbolic-option.patch \
	    file://0013-openssl-debian-Add-debian-targets.patch \
	    file://0014-openssl-fix-cipher-des-ede3-cfb1.patch \
	    file://0015-openssl-avoid-NULL-pointer-dereference-in-EVP_Digest.patch \
	    file://0016-openssl-fix-pod2man-des.pod-error.patch \
	    file://0017-openssl-remove-ptest-dependency.patch \
	    file://0018-openssl-version-script-v2.patch \
	    file://find.pl \
	    file://run-ptest \
	    "
SRC_URI[md5sum] = "f965fc0bf01bf882b31314b61391ae65"
SRC_URI[sha256sum] = "6b3977c61f2aedf0f96367dcfb5c6e578cf37e7b8d913b4ecb6643c3cb88d8c0"

PACKAGES =+ " \
	${PN}-engines \
	${PN}-engines-dbg \
	"

FILES_${PN}-engines = "${libdir}/ssl/engines/*.so ${libdir}/engines"
FILES_${PN}-engines-dbg = "${libdir}/ssl/engines/.debug"

PARALLEL_MAKE = ""
PARALLEL_MAKEINST = ""

do_configure_prepend() {
  cp ${WORKDIR}/find.pl ${S}/util/find.pl
}
