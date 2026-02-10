inherit qmake-qt5 qt5_version

AUTHOR     = "Digia Plc."
MAINTAINER = "Digia Plc."
HOMEPAGE   = "http://qt.digia.com/"
SECTION    = "console/utils"
LICENSE    = "LGPLv2.1"
PV         = "${QT_USE_VERSION}"
INC_PR     = "r2"
S          = "${WORKDIR}/git"
PR_append  = "+git"

EXTRA_OEQMAKE = ""
DEPENDS      += "qt5"
QT_DIR_NAME   = "qt5"
PACKAGES     += "${PN}-examples ${PN}-examples-dbg"

## module version may differ from main qt version but correct version
## is required for the build of the module. 5.2.1 is a preparation for 
## 5.3.0 and the qt module versions have already been incremented
SYNCQT_HEADER_VERSION ?= "5.3.0"

addtask do_fix_directories_after_git_clone after do_unpack before do_patch
do_fix_directories_after_git_clone() {
    #write .qmake.conf files to all module folders
    if [ ! -e ${S}/.qmake.conf ]; then
         echo 'load(qt_build_config)' > ${S}/.qmake.conf
         echo 'MODULE_VERSION = ${QT_USE_VERSION}' >> ${S}/.qmake.conf
    fi
}

do_configure() {
   ${STAGING_DIR_NATIVE}/usr/bin/syncqt.pl -version ${SYNCQT_HEADER_VERSION}
   qmake -recursive ${EXTRA_OEQMAKE}
}

do_compile() {
    oe_runmake -C ${S}
}

do_install() {
    oe_runmake -C ${S} install_subtargets INSTALL_ROOT=${D}

    #clean up image folder
    mv ${D}${STAGING_DIR_TARGET}/* ${D}
    find ${D} -maxdepth 1 -mindepth 1 -not -name usr -exec rm -rf {} \;
 
    mkdir -p ${D}/usr/lib/${QT_DIR_NAME}/
    #move imports (qml plugins) and mkspecs to correct folder
    if [ -e ${D}/usr/qml/ ]; then
        mv ${D}/usr/qml/ ${D}/usr/lib/${QT_DIR_NAME}/qml
    fi

    mkdir -p ${D}${datadir}/${QT_DIR_NAME}/
    if [ -e ${D}/usr/mkspecs/ ]; then   
        mv ${D}/usr/mkspecs/ ${D}${datadir}/${QT_DIR_NAME}/mkspecs
    fi

    #move examples to correct folder
    if [ -e ${D}/usr/examples ]; then
        mv ${D}/usr/examples ${D}/usr/share/${QT_DIR_NAME}/
    fi

    #move plugins to correct folder
    if [ -e ${D}/usr/plugins ]; then
        mv ${D}/usr/plugins ${D}/usr/lib/${QT_DIR_NAME}/
    fi

    if [ -e ${D}/usr/lib/pkgconfig ]; then
	    # Fix up invalid things in pkgconfig, again, as staging messed them up.
	    sed -i -e s#-L${STAGING_LIBDIR}##g \
               -e s#-L${S}/lib##g\ 
               -e s#-L${S}/\.*/lib##g \
               -e s#-L${S}/\.*/\.*##g \
               -e s#-L${S}/\.*/\.*/\.*##g \
               -e s#-L/usr/lib##g \
               -e s#-L\$\{libdir\}##g \
               -e s#prefix=\.*#prefix=/usr/#g \
               -e s#lupdate_location=\.*/lupdate#lupdate_location=\$\(OE_QMAKE_LUPDATE\)#g \
               -e s#lrelease_location=\.*/lrelease#lrelease_location=\$\(OE_QMAKE_LRELEASE\)#g \
               ${D}/usr/lib/pkgconfig/*.pc

	    sed -i -e s#-L${S}/lib##g \
               -e s#-L${STAGING_LIBDIR}##g \
               -e s#-L${S}/\.*/lib##g \
               -e s#-L/usr/lib##g\
               ${D}/usr/lib/*.la ${D}/usr/lib/*.prl
   fi
}

#set patterns for FILES_${PN}-examples-base and FILES_${PN}-examples-base-dbg
python __anonymous () {
    import bb, re, sys

    fileListExamples = []

    rootdir = bb.data.expand('${WORKDIR}/image${datadir}/${QT_DIR_NAME}/examples/' , d)
    pattern = re.escape(bb.data.expand('${WORKDIR}/image' , d))
    for root, subFolders, files in os.walk(rootdir):
        for file in files:
            reldir = re.sub(pattern,'', root)
            devfile = re.search(r"(\.pro)|(\.pri)|(\.h)|(\.cpp)|(\.ui)|(\.qrc)|(\.qmlproject)|(\.qdoc)|(README)$", file) #exclude source and project 
            svnfile = re.search(r"\.svn", root) #matches all files in any /.svn/ subfolder
            dbgfile = re.search(r"\.debug", root) #matches all files in any /.debug/ subfolder
            staticlib = re.search(r"\.a", root) #matches all static libs
            if not devfile and not svnfile and not dbgfile and not staticlib:
                fileListExamples.append(os.path.join(reldir,file))           
    strlist = '[ %s ]' % '\n '.join(map(str, fileListExamples))
    #print 'Resulting file list: ' + strlist
    d.setVar(bb.data.expand('FILES_${PN}-examples', d), strlist)
}

FILES_${PN} = " \
   ${libdir}/*.so.* \
   ${libdir}/${QT_DIR_NAME}/plugins/*/*.so \
   ${libdir}/${QT_DIR_NAME}/plugins/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/qml/*/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/qml/*/*.qml \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*.qml \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*.qml \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*/qmldir \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*/*.qml \
   ${libdir}/${QT_DIR_NAME}/qml/Qt3D/Shapes/*.obj \
   ${libdir}/${QT_DIR_NAME}/qml/Qt3D/Shapes/teapot.bez \
   ${libdir}/${QT_DIR_NAME}/qml/QtTest/testlogger.js \
"

FILES_${PN}-dbg = " \
   ${libdir}/.debug/*.so.* \
   ${libdir}/${QT_DIR_NAME}/plugins/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/.debug/*.so \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*/.debug/*.so \
"

FILES_${PN}-examples-dbg = " \
   ${datadir}/${QT_DIR_NAME}/examples/*/*/.debug/ \
   ${datadir}/${QT_DIR_NAME}/examples/*/*/*/.debug/ \
   ${datadir}/${QT_DIR_NAME}/examples/*/*/*/*/.debug/ \
   ${datadir}/${QT_DIR_NAME}/examples/*/*/*/*/*/.debug/ \
"

FILES_${PN}-dev = " \
   ${includedir}/* \
   ${libdir}/*.so \
   ${libdir}/*.prl \
   ${libdir}/*.la \
   ${libdir}/cmake/*/*.cmake \
   ${libdir}/pkgconfig \
   ${datadir}/${QT_DIR_NAME}/mkspecs \
   /usr/mkspecs \
   ${libdir}/${QT_DIR_NAME}/imports/*.qmltypes \
   ${libdir}/${QT_DIR_NAME}/imports/*/*.qmltypes \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*.qmltypes \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*.qmltypes \
   ${libdir}/${QT_DIR_NAME}/imports/*/*/*/*/*.qmltypes \
   ${libdir}/${QT_DIR_NAME}/qml/*/plugins.qmltypes \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/plugins.qmltypes \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/plugins.qmltypes \
   ${libdir}/${QT_DIR_NAME}/qml/*/*/*/*/plugins.qmltypes \
"

do_package_stage[depends] =+ "qt5:do_package_stage"
