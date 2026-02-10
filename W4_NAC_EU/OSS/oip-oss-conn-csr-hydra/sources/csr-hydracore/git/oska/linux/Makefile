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
ifeq ($(CONFIG),)
$(error CONFIG not set)
endif

all: driver liboska

install: all install_all

include helpers.mk

DRIVERTOP := $(call canonicalize,$(shell pwd)/..)
BUILDDIR := $(DRIVERTOP)/linux/_builds/$(CONFIG)

include config.$(CONFIG).mk

driver: buildtree modules

liboska: buildtree
	$(MAKE) -C $(DRIVERTOP)/posix

install_all: install_driver install_liboska post_install_hook

install_driver: install_modules

install_liboska:
	$(MAKE) -C $(DRIVERTOP)/posix install

clean: clean_driver clean_liboska

clean_driver: clean_modules

clean_liboska:
	$(MAKE) -C $(DRIVERTOP)/posix clean

buildtree:
	@if [ ! -d $(BUILDDIR) ]; then \
		mkdir -p $(BUILDDIR) ; \
	fi
	@cd $(BUILDDIR) && $(DRIVERTOP)/scripts/lndir $(DRIVERTOP)

.PHONY: post_install_hook
