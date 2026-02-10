DESCRIPTION = "ALSA Plugins"
HOMEPAGE = "http://www.alsa-project.org"
SECTION = "multimedia/alsa/plugins"
LICENSE = "GPLv2 & LGPLv2"
DEPENDS = "alsa-lib pulseaudio "
PR = "r6"

SRC_URI = "ftp://ftp.alsa-project.org/pub/plugins/alsa-plugins-${PV}.tar.bz2 \
           file://001-pcm_usb_stream-fix-build-with-glibc-2.18.patch \
 	  "

inherit autotools

EXTRA_OECONF += "   --prefix=/usr \
                    --enable-pulseaudio \
                    --disable-jack \
                    --disable-samplerate \
                    --disable-maemo-plugin \
                    --disable-avcodec"

PACKAGES_DYNAMIC = "libasound-module*"

python populate_packages_prepend() {
        plugindir = bb.data.expand('${libdir}/alsa-lib/', d)
        do_split_packages(d, plugindir, '^libasound_module_(.*)\.so$', 'libasound-module-%s', 'Alsa plugin for %s', extra_depends='' )
}

FILES_${PN} += "${libdir}/alsa-lib/libasound_module_*.so"
FILES_${PN}-dev += "${libdir}/alsa-lib/libasound*.a ${libdir}/alsa-lib/libasound*.la \
		    ${libdir}/alsa-lib/libasound_module_rate_*.so"
FILES_${PN}-dbg += "${libdir}/alsa-lib/.debug"


SRC_URI[md5sum] = "e4d4c90e11ab9d1a117afbbc1edd2b16"
SRC_URI[sha256sum] = "fa8e12eb2dfeac083f117c03b3708a017531426ba542a8a729e4801d37861263"
