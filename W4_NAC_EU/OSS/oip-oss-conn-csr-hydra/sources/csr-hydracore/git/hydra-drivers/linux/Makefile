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

all: driver libhydra_user.a

install: all install_all

include helpers.mk

DRIVERTOP := $(call canonicalize,$(shell pwd)/..)
BUILDDIR := $(DRIVERTOP)/linux/_builds/$(CONFIG)

OSKADIR ?= $(DRIVERTOP)/../../../common/oska/main
oskadir := $(call canonicalize,$(OSKADIR))
export oskadir

SDIOEMBDIR ?= $(DRIVERTOP)/../../../common/sdioemb/main/
sdioembdir := $(call canonicalize,$(SDIOEMBDIR))
export sdioembdir

TRBMUXDIR ?= $(DRIVERTOP)/trb/mux/
trbmuxdir := $(call canonicalize,$(TRBMUXDIR))
export trbmuxdir

include config.$(CONFIG).mk

export CONFIG_DRV_CFLAGS

driver: buildtree modules

libhydra_user.a:
	$(MAKE) -C userspace libhydra_user.a
	cp userspace/libhydra_user.a $(BUILDDIR)/linux

clean_userspace:
	$(MAKE) -C userspace clean
	rm -f $(BUILDDIR)/linux/libhydra_user.a

install_all: install_driver install_tools post_install_hook

install_driver: install_modules

install_tools:
	install -d $(DESTDIR)$(prefix)/bin
	install tools/hydra-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-reload-modules-mmc $(DESTDIR)$(prefix)/bin
	install tools/hydra-bt-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-bt-uart-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-uart-split-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-synergy-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-only-reload-modules $(DESTDIR)$(prefix)/bin
	install tools/hydra-unload-modules $(DESTDIR)$(prefix)/bin
	if [ ! -e $(DESTDIR)/etc/udev/rules.d/40-hydra.rules ]; then \
		install -m 0644 tools/40-hydra.rules $(DESTDIR)/etc/udev/rules.d ; \
	fi

clean: clean_userspace clean_modules

buildtree:
	@if [ ! -d $(BUILDDIR) ]; then \
		mkdir -p $(BUILDDIR) ; \
	fi
	@rm -f $(DRIVERTOP)/lib/mbuf.o
	@cd $(BUILDDIR) && $(DRIVERTOP)/scripts/lndir $(DRIVERTOP)

.PHONY: post_install_hook
