#/**********************************************************************
# *
# *  Makefile
# *
# Copyright (c) 2012-2015 The Linux Foundation. All rights reserved.
# *
# *  This is trb_mux Makefile
# *
# ***********************************************************************/
#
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


obj-m := trb_mux.o

trb_mux-y := \
        ../../../linux/trb/mux/trb_mux_module.o \
        ../muxscheduler.o \
        ../trbapi.o \
        ../muxqueue.o \
        ../muxdebug.o \
        ../muxschedpolicy.o

U_INCLUDES = -I$(HYDRADIR)/include -I$(BUILD_DIR)/.. -I$(OSKADIR)/include


KBUILD_EXTMOD=$(OSKADIR)/linux/_builds/debug/linux

ifeq ($(mode),debug)
        EXTRA_CFLAGS += -DDEBUG -g -Wall $(U_INCLUDES)
else
        mode = release
        EXTRA_CFLAGS += -Wall $(U_INCLUDES)
endif

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(BUILD_DIR) modules
	mkdir -p obj
	mv ../*.o $(BUILD_DIR)/obj/
	mkdir -p $(MURPHY_COM_BUILD_ROOT)/../bin/$(mode)
	mv *.ko $(MURPHY_COM_BUILD_ROOT)/../bin/$(mode)

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(BUILD_DIR) clean
	rm -rf $(BUILD_DIR)/obj/
	rm -f $(MURPHY_COM_BUILD_ROOT)/../bin/$(mode)/trb_mux.ko

help:
	make -C /lib/modules/$(KVERSION)/build M=$(BUILD_DIR) help
	@echo CFLAGS=$(CFLAGS)
	@echo EXTRA_CFLAGS=$(EXTRA_CFLAGS)
	@echo CC=$(CC)
	@echo KBUILD_EXTMOD=$(KBUILD_EXTMOD)
