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

all: driver libsdio tools

install: all install_all

include helpers.mk

DRIVERTOP := $(call canonicalize,$(shell pwd)/..)
BUILDDIR := $(DRIVERTOP)/linux/_builds/$(CONFIG)

OSKADIR ?= $(DRIVERTOP)/../../oska/main
oskadir := $(call canonicalize,$(OSKADIR))
export oskadir

# Allow KBUILD_EXTRA_SYMBOLS to be set in the build line, in case OSKA's BUILDDIR was
# not the default path.
oskasyms := $(KBUILD_EXTRA_SYMBOLS)
export oskasyms

include config.$(CONFIG).mk

driver: buildtree modules

libsdio: buildtree
	$(MAKE) -C $(BUILDDIR)/libsdio OSKADIR=$(oskadir)

tools: buildtree
	$(MAKE) -C $(BUILDDIR)/tools/linux

install_all: install_driver install_libsdio install_tools post_install_hook

install_libsdio:
	$(MAKE) -C $(BUILDDIR)/libsdio install OSKADIR=$(oskadir)

install_driver: install_modules

install_tools:
	$(MAKE) -C $(BUILDDIR)/tools/linux install

clean: clean_libsdio clean_tools clean_modules

clean_libsdio:
	$(MAKE) -C $(BUILDDIR)/libsdio clean OSKADIR=$(oskadir)

clean_tools:
	$(MAKE) -C $(BUILDDIR)/tools/linux clean

buildtree:
	@if [ ! -d $(BUILDDIR) ]; then \
		mkdir -p  $(BUILDDIR) ; \
	fi
	@cd $(BUILDDIR)/$$d && $(DRIVERTOP)/scripts/lndir $(DRIVERTOP)/$$d

.PHONY: post_install_hook
