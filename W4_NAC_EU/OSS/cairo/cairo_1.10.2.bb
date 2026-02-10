require cairo.inc

PR = "${INC_PR}.1"

SRC_URI = "http://cairographics.org/releases/cairo-${PV}.tar.gz;name=cairo \
"

EXTRA_OECONF += "--enable-tee \
		 --enable-vg=no \
		 --enable-xcb=no \
		 --enable-xlib=no \
                 --enable-xlib-render=no \"

SRC_URI[md5sum] = "f101a9e88b783337b20b2e26dfd26d5f"
SRC_URI[sha256sum] = "32018c7998358eebc2ad578ff8d8559d34fc80252095f110a572ed23d989fc41"

