DESCRIPTION = "tslib is a plugin-based flexible touchscreen access library."
HOMEPAGE = "https://github.com/kergoth/tslib"
AUTHOR = "Russell King w/ plugins by Chris Larson et. al."
SECTION = "base"
LICENSE = "GPL-2.0"

MVPREMIRRORS = "https://.*/.*/.*/.*/.*/.* file:////${BUILDROOT_CPI_OSS}/OSS_SSW/src/InputDevices/Dependencies/tslib/"	

SRC_URI = "https://github.com/kergoth/tslib/releases/download/1.8/tslib-1.8.tar.gz"

PR = "${INC_PR}.1"

S = "${WORKDIR}/tslib-1.8"

ac_cv_func_malloc_0_nonnull=yes

include tslib.inc

SRC_URI[md5sum] = "a5f5ea4dae7610003178a0bec348a396"
SRC_URI[sha256sum] = "e22fe48a717ecc78a31677f5668f74bf974ec025573c3e81cd642f24b00799e7"
