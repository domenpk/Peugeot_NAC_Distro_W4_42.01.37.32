#############################################################################
#
# Copyright (c) 2007-2015 The Linux Foundation. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted (subject to the limitations in the disclaimer
# below) provided that the following conditions are met:
#    * Redistributions of source code must retain the above copyright notice,
#      this list of conditions and the following disclaimer.
#    * Redistributions in binary form must reproduce the above copyright
#      notice, this list of conditions and the following disclaimer in the
#      documentation and/or other materials provided with the distribution.

# NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
# THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
# CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
# BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
# FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
# OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
# OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
# ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#############################################################################
KDIR   ?= /lib/modules/$(shell uname -r)/build
prefix ?= /usr/local

# Directory underneath /lib/firmware for firmware
HYDRA_FW_SUBDIRECTORY ?= ""

ifneq ($(HYDRA_FW_SUBDIRECTORY), "")
CONFIG_DRV_CFLAGS += -DHYDRA_FTP_FW_SUBDIRECTORY=\"$(HYDRA_FW_SUBDIRECTORY)\"
endif

kbuild_extra_symbols := \
	$(call module_symvers,$(oskadir)) \
	$(call module_symvers,$(sdioembdir)) \
	$(call module_symvers,$(pcietdir))

modules:
	$(MAKE) -C $(KDIR) M=$(BUILDDIR)/linux \
		O=$(O) V=$(V) KBUILD_EXTRA_SYMBOLS="$(kbuild_extra_symbols)"

install_modules:
	$(MAKE) -C $(KDIR) M=$(BUILDDIR)/linux modules_install INSTALL_MOD_PATH=$(DESTDIR) \
		O=$(O) V=$(V) KBUILD_EXTRA_SYMBOLS="$(kbuild_extra_symbols)"

clean_modules:
	$(MAKE) -C $(KDIR) M=$(BUILDDIR)/linux clean \
		O=$(O) V=$(V)
	rm -rf _builds/$(CONFIG)

ifneq ($(CROSS_COMPILE),)
export CROSS_COMPILE
endif

ifneq ($(ARCH),)
export ARCH
endif

export prefix
