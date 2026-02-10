require qt-modules.inc

DESCRIPTION = "qt3d module"
PR          = "${INC_PR}.1"

QTMODULE = "qt3d"

SRCREV                  = "d3338a9f7fcac109d7bc7f600d5974ff333782ad"
SRC_URI[qt3d.md5sum]    = "318c6915fa7ddb1d13c8126b17b2b9fa"
SRC_URI[qt3d.sha256sum] = "193a2486c7ba1252379901f2c6ba9ff2a9bacf2c4dc01add1fe34b247e583b79"
SRC_URI                += " \
   ${MVL_MIRROR}/qt/git_gitorious.org.qt.${PN}.git_${SRCREV}.tar.gz \
   file://qt3d_remove_openglqt4.patch \
"

do_install_append(){
   for QML in $(find ${D}/usr/share/qt5/examples/qt3d/resources/ -name '*.qml');do sed -i -e 's#running: Qt.application.active#running: true#g' $QML ;done
}
