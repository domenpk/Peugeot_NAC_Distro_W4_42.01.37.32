require connman-1.23.inc

PR = "${INC_PR}.0"

SRC_URI  = "https://www.kernel.org/pub/linux/network/connman/connman-1.33.tar.xz \
            file://0001-plugin.h-Change-visibility-to-default-for-debug-symb.patch \
            file://add_xuser_dbus_permission.patch \
            file://0001-Adding-ncurses-library-to-solve-dependencies.patch \
            file://0001-connman-generate-.service-files.patch \
            file://connman \
            "
SRC_URI[md5sum] = "c51903fd3e7a6a371d12ac5d72a1fa01"
SRC_URI[sha256sum] = "bc8946036fa70124d663136f9f6b6238d897ca482782df907b07a428b09df5a0"

RRECOMMENDS_${PN} = "connman-conf"
