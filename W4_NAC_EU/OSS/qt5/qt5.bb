DEPENDS = "expat freetype jpeg libpng zlib sqlite3 icu alsa-lib openssl dbus fontconfig xproto-native xkbcommon wayland virtual/egl tslib virtual/opengles2 qt5-native"
DESCRIPTION = "oip-oss-hmi-qt5_5"
SECTION = "base"
PRIORITY = "optional"
LICENSE = "LGPLv2.1"
AUTHOR = "Digia Plc."
MAINTAINER = "Digia Plc."
PV = "5.5.0"
PR = "r18520"

PROVIDES += "virtual/qt5"
RRECOMMENDS_${PN} = "${PN}-fonts"
PACKAGES += "${PN}-fonts ${PN}-examples  ${PN}-examples-dbg"

ALLOW_EMPTY = "1"
EXTRA_OEMAKE = ""

BUILDROOT = ${BUILDROOT_HMI}


SRC_URI = "file:////${BUILDROOT}/src/Qt/QtExportForOIP/qt-everywhere-opensource-src-${PV}.tar.gz \
	   file:////${BUILDROOT}/src/Qt/QtExportForOIP/ \
           
"
S = "${WORKDIR}/qt-everywhere-opensource-src-${PV}"

export QMAKESPEC=""
export OE_QMAKE_INCDIR_QT="${STAGING_INCDIR}"
export OE_QMAKE_LIBDIR_QT="${STAGING_LIBDIR}"
export OE_QMAKE_CC="${CC}" 
export OE_QMAKE_CXX="${CXX}" 
export OE_QMAKE_AR="${AR}" 


do_patch () {
	rm -rf ${WORKDIR}/patches
    mkdir ${WORKDIR}/patches
    tar -xzf ${BUILDROOT}/src/Qt/QtExportForOIP/patches.tar.gz -C ${WORKDIR}/patches/
    cp ${BUILDROOT}/src/Qt/patches/* ${WORKDIR}/patches/qt-src/
    cp -fr ${WORKDIR}/patches/qt-src/* ${S}
}


SKIP_MODULES="\
  -skip qtwebkit \
  -skip qtwebkit-examples \
  -skip qtmultimedia \
  -skip qtquick1 \
  -skip qtwebchannel \
  -skip qtwebsockets \
  -skip qtxmlpatterns \
  -skip qtscript \
  -skip qtandroidextras \
  -skip qtenginio \
  -skip qtsensors \
  -skip qtmacextras \
  -skip qtlocation \
  -skip qtconnectivity \
  -skip qtactiveqt \
  -skip qtserialport \
  -skip qtquickcontrols \
  -skip qtcanvas3d"
  
BUILD_VARIANT="\
  -release -force-debug-info"
  
EXTRA_DEFINES="\
  -DWL_EGL_PLATFORM \
  -DEGL_API_FB \
  -DLINUX \
  -DQT_NO_PRINTER \
  -DQT_NO_PRINTDIALOG"
  
NO_MAKE_MODULES="\
  -nomake tests"
  
REMOVE_FEATURES="\
  -no-sm \
  -no-linuxfb \
  -no-directfb \
  -no-qpa-platform-guard \
  -no-cups \
  -no-nis \
  -no-iconv \
  -no-pch \
  -no-rpath \
  -no-openvg"
  
FORCE_FEATURES="\
  -system-xkbcommon \
  -openssl-linked \
  -audio-backend \
  -plugin-sql-sqlite \
  -force-pkg-config"
  
QPA_PLATFORM="\
  -qpa wayland"
  
TARGET_LOCATION="\
  -prefix /usr \
  -plugindir /usr/lib/qt5/plugins \
  -qmldir /usr/lib/qt5/qml \
  -importdir /usr/lib/qt5/imports \
  -libdir /usr/lib \
  -examplesdir /usr/share/qt5/examples \ 
"
  
HOST_LOCATION="\
  -extprefix  ${D}/usr -archdatadir ${D}/usr/lib/qt5"

LICENSE_SPEC="\
  -opensource \
  -confirm-license"

OPENGL_OPTS="\
  -egl \
  -eglfs \
  -opengl es2"
  
PLATFORM_SPEC="\
   -platform linux-g++ \
   -xplatform linux-oe-g++"

do_configure () {

    if [ -d "${WORKDIR}/qt-build" ]; then
      rm -rf ${WORKDIR}/qt-build
    fi

    mkdir ${WORKDIR}/qt-build
    pushd ${WORKDIR}/qt-build
    
    export OE_QMAKE_CC="${CC}" 
    export OE_QMAKE_CXX="${CXX}" 
    export OE_QMAKE_AR="${AR}" 

   
   
    # unset variables
    # Still to investigate why/which env variables break the build
    # apparently, they modify the compiler used for native builds (arm compiler used instead of regular g++)
    # TO INVESTIGATE
    export CC=""
    export CXX=""
    export F77=""
    export CPP=""
    export LD=""
    export CCLD=""
    export AR=""
    export AS=""
    export RANLIB=""
    export STRIP=""
    export OBJCOPY=""
    export OBJDUMP=""
    export NM=""
    export CFLAGS=""
    export CPPFLAGS=""
    export CXXFLAGS=""
    export LDFLAGS=""

    export QMAKESPEC=""
    export OE_QMAKE_INCDIR_QT="${STAGING_INCDIR}"
    export OE_QMAKE_LIBDIR_QT="${STAGING_LIBDIR}"
    
    ${S}/configure -v \
                                         ${SKIP_MODULES} ${BUILD_VARIANT} \
                                         ${EXTRA_DEFINES} ${NO_MAKE_MODULES} \
                                         ${REMOVE_FEATURES} ${FORCE_FEATURES} \
                                         ${QPA_PLATFORM} \
                                         ${TARGET_LOCATION} ${HOST_TOOLS_LOCATION} ${HOST_LOCATION} \
                                         ${LICENSE_SPEC} \
                                         ${OPENGL_OPTS} ${PLATFORM_SPEC}
}

do_compile() {

   export QMAKESPEC=""
   export OE_QMAKE_INCDIR_QT="${STAGING_INCDIR}"
   export OE_QMAKE_LIBDIR_QT="${STAGING_LIBDIR}"

   echo "Using qmake: `which qmake`" 

   pushd ${WORKDIR}/qt-build
   oe_runmake -f ${WORKDIR}/qt-build/Makefile \ 
      module-qtbase \
      module-qtsvg \
      module-qtdeclarative \
      module-qtimageformats \
      module-qtgraphicaleffects \
      module-qtwayland
}

do_install () {
  pushd ${WORKDIR}/qt-build
    oe_runmake install -f ${WORKDIR}/qt-build/Makefile \ 
      module-qtbase-install_subtargets \
      module-qtsvg-install_subtargets \
      module-qtdeclarative-install_subtargets \
      module-qtimageformats-install_subtargets \
      module-qtgraphicaleffects-install_subtargets \
      module-qtwayland-install_subtargets

  # Fix QA issues related to sanity check in pkgconfig
   sed -i -e s#^prefix=\.*#prefix=/usr#g \
          -e s#-L${D}/usr/lib#-L\$\{libdir\}#g \
          ${D}/usr/lib/pkgconfig/Qt5*.pc


   sed -i -e s#${D}/usr/lib#/usr/lib#g \
          ${D}/usr/lib/*.la
          
   sed -i -e s#${STAGING_DIR}#\$\{ADK_PREFIX\}#g \
	   ${D}/usr/lib/qt5/mkspecs/qconfig.pri


  #install fonts and create symbolic links for it
  #move to the directory you want the symbolic link, then:
  #ln -s path-to-actual-folder name-of-link

  install -d  ${D}${libdir}/fonts
  install -d  ${D}${datadir}
  install -d  ${D}${datadir}/qt5

  install -m 0755 ${S}/qtbase/lib/fonts/*.* ${D}${libdir}/fonts
  pushd  ${D}${datadir}
  ln -sf /usr/lib/fonts ${D}/usr/share/fonts
  
  #create symbolic links for mkspecs
  pushd ${D}${datadir}/qt5
  test ! -L mkspecs && ln -sf ../../lib/qt5/mkspecs mkspecs
  chmod a+rw -R mkspecs
  
  # install qtquickcompiler.prf to ADK imx6x-std-adk/armv7a-mv-linux/usr/lib/qt5/mkspecs/features/
  pushd ${WORKDIR}/QtExportForOIP/
  install -d ${D}/usr/lib
  install -m 0666 qtquickcompiler.prf ${D}/usr/lib/qt5/mkspecs/features/

  # remove native binaries from target ipk
  if [ -e "${D}/usr/bin" ]; then
      rm -r ${D}/usr/bin
  fi

  
}


#set patterns for FILES_${PN}-examples-base and FILES_${PN}-examples-base-dbg
python __anonymous () {
    import bb, re, sys

    fileListExamples = []

    rootdir = bb.data.expand('${WORKDIR}/image${datadir}/qt5/examples/' , d)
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

# qt5.ipk
# 	take all libraries from /usr/lib
# 	take plugins folder
# 	take qml folder

FILES_${PN} = " \
  ${libdir}/*.so.* \   
  ${libdir}/qt5/plugins/* \
  ${libdir}/qt5/qml/* \
"

# qt5-dbg.ipk
# 	take all debug symbols from /usr/lib
# 	take all debug symbols from all plugin folders
# 	qml folder contains multiple levels of subfolders 																						
# 	take all debug symbols

FILES_${PN}-dbg = " \
  ${libdir}/.debug/*.so*  \   
  ${libdir}/qt5/plugins/*/.debug/* \   
  ${libdir}/qt5/qml/*/.debug/* \     
  ${libdir}/qt5/qml/*/*/.debug/* \     
  ${libdir}/qt5/qml/*/*/*/.debug/* \   
  ${libdir}/qt5/qml/*/*/*/*/.debug/* \
"

# qt5-dev.ipk
# 	BIG NOTE: bin/ folder contains both native and target executables. Can we create a separate native package for native executables out of this recipe?
# 	development requires everything things built

FILES_${PN}-dev = " \ 
  ${includedir}/* \
  ${libdir}/qt5/mkspecs \
  ${datadir}/qt5/mkspecs \ 
 "

FILES_${PN}-fonts = "${datadir}/fonts \
                     ${libdir}/fonts/Vera*.ttf \
"

FILES_${PN}-examples-dbg = " \
  ${datadir}/qt5/examples/*/*/.debug/ \
  ${datadir}/qt5/examples/*/*/*/.debug/ \
  ${datadir}/qt5/examples/*/*/*/*/.debug/ \
  ${datadir}/qt5/examples/*/*/*/*/*/.debug/ \
"
