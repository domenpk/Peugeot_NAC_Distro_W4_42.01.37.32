inherit qmake-qt5

DESCRIPTION = "oip-oss-hmi-qtserviceFramework module"
DEPENDS = "qt5"
SECTION = "base"
PRIORITY = "optional"
LICENSE = "LGPLv2.1"
AUTHOR = "Digia Plc."
MAINTAINER = "Digia Plc."
PR = "r18520"
PV = '5.5.0'

ALLOW_EMPTY = "1"
PACKAGES += "${PN}-examples"

BUILDROOT = ${BUILDROOT_PI_OSS}
SRC_URI = "file:////${BUILDROOT}/OSS_HMI/src/git_gitorious.org.qt.qtsystems.git_aa651c73bf7bc57c1b6b1bfcfa9afe901884a102.tar.gz \
           file:////${BUILDROOT}/OSS_HMI/src/patches/ \
"
S = "${WORKDIR}/git"

do_fetch () {
    :
} 

do_patch () {
   cp -fr ${WORKDIR}/patches/qtserviceframework/git/* ${S}
}

do_compile () {

    pushd ${S}
    perl ${STAGING_BINDIR_NATIVE}/syncqt.pl -version 5.3.0
    qmake -r
    oe_runmake
}

addtask do_fix_servicefw before do_package_stage after do_populate_staging

do_fix_servicefw() {
        if [ -e ${TMPDIR}/staged-export/${MULTIMACH_HOST_SYS}/usr/bin/ ] 
        then 
            install -d ${PSTAGE_TMPDIR_STAGE}/staging/${MULTIMACH_HOST_SYS}/usr/bin/
            cp -rf ${S}/bin/servicefw ${PSTAGE_TMPDIR_STAGE}/staging/${MULTIMACH_HOST_SYS}/usr/bin/
        fi
} 


do_install () {

    oe_runmake install 

    #fix QA issues related to sanity check in pkgconfig
    sed -i -e s#^prefix=\.*#prefix=/usr#g \
           -e s#-L${STAGING_LIBDIR}#-L\$\{libdir\}#g \
           ${STAGING_LIBDIR}/pkgconfig/Qt5*.pc

    #install bins
    pushd ${S}/bin
    install -d ${D}${bindir}/
    install -m 0777 servicefw ${D}/${bindir}
           
    #install libs
    pushd ${S}/lib
    install -d ${D}${libdir}/
    install -m 0755 libQt5ServiceFramework.so.5.3.0 ${D}/usr/lib

    pushd ${D}/usr/lib
    ln -sf libQt5ServiceFramework.so.5.3.0 libQt5ServiceFramework.so
    ln -sf libQt5ServiceFramework.so.5.3.0 libQt5ServiceFramework.so.5
    ln -sf libQt5ServiceFramework.so.5.3.0 libQt5ServiceFramework.so.5.3

    #install cmake
    install -d ${D}${libdir}/cmake/Qt5ServiceFramework
    install -m 0755 ${S}/lib/cmake/Qt5ServiceFramework/*.cmake ${D}/usr/lib/cmake/Qt5ServiceFramework

    #install headers
    install -d ${D}/usr/include/QtServiceFramework
    install -d ${D}/usr/include/QtServiceFramework/5.3.0
    install -d ${D}/usr/include/QtServiceFramework/5.3.0/QtServiceFramework
    install -d ${D}/usr/include/QtServiceFramework/5.3.0/QtServiceFramework/private
    install -m 0777 ${STAGING_INCDIR}/QtServiceFramework/Q* ${D}/usr/include/QtServiceFramework
    install -m 0777 ${STAGING_INCDIR}/QtServiceFramework/q* ${D}/usr/include/QtServiceFramework
    install -m 0777 ${STAGING_INCDIR}/QtServiceFramework/5.3.0/QtServiceFramework/private/* ${D}/usr/include/QtServiceFramework/5.3.0/QtServiceFramework/private


    #install qml
    install -d ${D}${libdir}/qt5/qml/QtServiceFramework
    install -m 0755 ${S}/qml/QtServiceFramework/* ${D}${libdir}/qt5/qml/QtServiceFramework
    install -m 0755 ${S}/src/imports/serviceframework/qmldir ${D}${libdir}/qt5/qml/QtServiceFramework
    install -m 0755 ${S}/src/imports/serviceframework/plugins.qmltypes ${D}${libdir}/qt5/qml/QtServiceFramework


    #install mkspecs
    #create symbolic links for mkspecs
    install -d ${D}${libdir}/qt5/mkspecs/modules
    install -m 0777 ${S}/mkspecs/modules/qt_lib_serviceframework.pri ${D}${libdir}/qt5/mkspecs/modules
    install -m 0777 ${S}/mkspecs/modules-inst/qt_lib_serviceframework*.pri ${D}${libdir}/qt5/mkspecs/modules
    install -d ${D}${datadir}/qt5
    pushd ${D}${datadir}/qt5
    test ! -L mkspecs && ln -sf ../../lib/qt5/mkspecs mkspecs
    chmod a+rw -R mkspecs
}

FILES_${PN} = " \
  ${bindir}/* \
  ${libdir}/*.so* \   
  ${libdir}/qt5/qml/* \
"

FILES_${PN}-dbg = " \
  ${bindir}/.debug/* \
  ${libdir}/.debug/*.so*  \   
  ${libdir}/qt5/qml/*/.debug/* \     
"

FILES_${PN}-dev = " \ 
  ${libdir}/* \
  ${includedir}/* \
  ${libdir}/qt5/mkspecs \
  ${datadir}/qt5/mkspecs \
" 

FILES_${PN}-examples = " \
"
 

