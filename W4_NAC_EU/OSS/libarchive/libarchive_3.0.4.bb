################################################################################
# Manually-generated file. You are allowed to edit!
################################################################################
DESCRIPTION = "Libarchive is an open-source BSD-licensed C programming library that provides streaming access to a variety of different archive formats, including tar, cpio, pax, Zip, and ISO9660 images."
HOMEPAGE = "http://www.libarchive.org/"
SECTION = "devel"
LICENSE = "BSD"
LIC_FILES_CHKSUM = "file://COPYING;md5=4255e2e6f0349a4ac8fbd68459296e46"
PR = "r7"
S = "${WORKDIR}/libarchive-${PV}"

DEPENDS = "libxml2 zlib"

BUILDROOT = "${BUILDROOT_CPI_OSS}"

MVPREMIRRORS = "http://.*/.* file:////${BUILDROOT}/OSS_SSW/src/Persistence/Dependencies/libarchive/"
SRC_URI = "http://www.libarchive.org/downloads/libarchive-${PV}.tar.gz \
           file://${BUILDROOT}/OSS_SSW/bitbake/recipes/cpiOssSsw/recipes/libarchive/files/0001_ignore_lchmod.patch \
           file://${BUILDROOT}/OSS_SSW/bitbake/recipes/cpiOssSsw/recipes/libarchive/files/0002_close_file_handle_after_extract_err.patch \
           file://${BUILDROOT}/OSS_SSW/bitbake/recipes/cpiOssSsw/recipes/libarchive/files/pkgconfig.patch"

EXTRA_OECONF = "--without-bz2lib --without-lzmadec --without-iconv --without-lzma --without-nettle --without-openssl --disable-bsdtar --disable-bsdcpio --enable-static=no --disable-acl --disable-xattr"

SRC_URI[md5sum] = "af443ca9a10ddbcbf00f7ae34ca7fc16"
SRC_URI[sha256sum] = "76e8d7c7b100ec4071e48c1b7d3f3ea1d22b39db3e45b7189f75b5ff4df90fac"

inherit autotools

# With CSP_WZ#8488 the recipe was renamed because of OSRB concerns.
# Keep on providing the "old" name to avoid incompatible changes.
PROVIDES += "oip-oss-ssw-libarchive"

