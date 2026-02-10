################################################################################
# OSS AudioManager Media recipe, unpacks, patches, builds and deploys AudioManager
################################################################################

SUMMARY     = "Genivi AudioManager"
DESCRIPTION = "Genivi AudioManager daemon, provided by OSS_MEDIA"
MAINTAINER  = "GENIVI Alliance, Project AudioManager"
HOMEPAGE    = "http://git.projects.genivi.org/AudioManager.git" 
LICENSE     = "MPL-2.0"

DEPENDS  = "cmake-native oip-oss-media-audiomanager-native dlt-daemon systemd"
RDEPENDS = "dlt-daemon"
SECTION  = "base"
PRIORITY = "optional"
PR = "r0.7"
BUILDROOT = "${BUILDROOT_PI_OSS}"

MVPREMIRRORS = "git://.*/ file:////${BUILDROOT}/OSS_MEDIA/packages/"

SRC_URI = "git://git.projects.genivi.org/AudioManager.git;protocol=git;tag=4.2-5-g0b12180 \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManager-projecttypes.h.patch \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManager-port-DatabaseHandlerMap-back-to-gcc_4_4.patch \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManager-Fix-for-Bug-439-use-std-map-assign-instead-of-insert.patch \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManager-Fix-for-Bug-439-check-retval-of-async.patch \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManager-Added-overflow-handling-for-timer-and-poll-handles.patch \
           file:////${BUILDROOT}/OSS_MEDIA/packages/AudioManagerUtils-CMakeLists.txt.patch"

# packages
PKG_AUDIOMANAGER = "OSS_MEDIA/packages/AudioManager"

# GIT Version      = 4.2-5-g0b12180
PV                 = "4.2-5"
SRC_URI[md5sum]    = "f336c9fc16ab1f71a58bd17905b9ae73"
SRC_URI[sha256sum] = "5b7f828c3a9b785d1515fcae63e21a127a739d3454b9a02f3bb9b01eddfac521"

# build source dir from version string (use python code to replace '-' by '.') 
PV_DOT="${@'${PV}'.replace('-', '.')}"
S = "${WORKDIR}/git"

# additional variables
STAGING_INC_PUB = "${STAGING_DIR_TARGET}/usr/include/oip/public/OIP_MEDIA/"


inherit cmake 


do_stage() {
    install -d ${STAGING_INC_PUB}/Audio/AudioManager
    install -m 0644 ${S}/include/config.h ${STAGING_INC_PUB}/Audio/AudioManager
    
    install -d ${STAGING_DIR_TARGET}/usr/lib
    install -m 0644 ${S}/bin/libAudioManagerUtils.so ${STAGING_DIR_TARGET}/usr/lib
}

do_install_append() {
    # public header provided by oip-media-publicapis
    rm -rf ${D}${includedir}
}

EXTRA_OECMAKE = "\
  -DWITH_DLT=ON \
  -DWITH_DBUS_WRAPPER=OFF \
  -DWITH_CAPI_WRAPPER=OFF \
  -DWITH_SYSTEMD_WATCHDOG=ON \
  -DWITH_PLUGIN_COMMAND=OFF \
  -DWITH_PLUGIN_CONTROL=OFF \
  -DWITH_PLUGIN_ROUTING=OFF \
  -DWITH_TELNET=OFF \
  -DWITH_TESTS=OFF \
  -DWITH_NSM=OFF \
  -DWITH_ENABLED_IPC=OFF \
  -DCMAKE_BUILD_TYPE=Release \
  -DVERSION=${PV_DOT} \
"

OECMAKE_CXX_FLAGS += "-rdynamic"

FILES_${PN} = "${bindir} \
               ${libdir}"
