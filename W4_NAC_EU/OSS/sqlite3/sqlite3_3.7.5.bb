require sqlite3.inc
PR = "${INC_PR}.4"
DEPENDS += "sqlite3-native"

SRC_URI = "http://www.sqlite.org/sqlite-autoconf-3070500.tar.gz \
           file://0001-sqlite3-sort-the-empty-elements-at-the-end.patch;apply=yes \
          "

S = "${WORKDIR}/sqlite-autoconf-3070500"

SRC_URI[md5sum] = "a9604a82613ade2e7f4c303f233e477f"
SRC_URI[sha256sum] = "cb5b86926ec9f65882b2dddd244f2d620337d911ec73411863f77e48cf6a2f94"
