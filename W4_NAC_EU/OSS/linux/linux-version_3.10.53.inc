require oip-linux.inc

#MENTOR_KERNEL_BRANCH ?= "conti-rel100ga-int"
#MENTOR_KERNEL_SRCREV ?= "MG_20151127_M11_7.0.41p2"
MENTOR_KERNEL_SRC_URI ?= "git://continental_oip@source.mentor.com/linux.git;protocol=ssh;branch=${MENTOR_KERNEL_BRANCH}"
#MENTOR_KERNEL_TAG ?= "ps-111011-fsl-mvatp2-imx6er5-3.10-1510131744"

#   NOTE: variables, which are commented out in this file, 
#   are set now in oip-kernel-conf.inc in CM workarea.
