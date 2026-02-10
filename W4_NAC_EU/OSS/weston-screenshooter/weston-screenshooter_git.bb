require weston-screenshooter.inc

PR = "${INC_PR}.1"
PV = "${SRCREV}"
S  = "${WORKDIR}/git/clients"

SRC_URI = " \
   git://anongit.freedesktop.org/wayland/weston;protocol=git;name=weston \
   file://configure.ac \
   file://Makefile.am \
"
SRCREV                    = "fa80e11c84a00227ebec79d22bb1cc5e054b3e19"
SRC_URI[weston.md5sum]    = "cf176bc16bc4e7ba51dc5331bcd9dfd3"
SRC_URI[weston.sha256sum] = "889aa8c785f5f814aa6ccae5c6bebe9298d205db3ff097eee59f013618264b4a"
LIC_FILES_CHKSUM          = "file://../COPYING;md5=275efac2559a224527bd4fd593d3846"
