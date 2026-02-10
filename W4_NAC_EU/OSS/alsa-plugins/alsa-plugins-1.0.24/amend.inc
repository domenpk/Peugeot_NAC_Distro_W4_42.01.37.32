PR .= ".4"

DEPENDS += "libsndfile1"

PACKAGES += " ${PN}-extra "

FILES_${PN}-extra = "${libdir}/alsa-lib/libasound_module_*.so "

FILES_${PN} = "${libdir}/alsa-lib/libasound_module_*pulse*.so \
               ${libdir}/alsa-lib/libasound_module_pcm_usb_stream.so \
              "
