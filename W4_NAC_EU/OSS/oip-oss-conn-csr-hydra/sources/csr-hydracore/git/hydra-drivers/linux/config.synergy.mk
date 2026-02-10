#############################################################################
#
# Copyright (c) 2013-2015 The Linux Foundation. All rights reserved.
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
CONFIG_DRV_CFLAGS += -DUC_DEBUG_ADD_LOGGERS -DHYDRA_CARD_DEBUG_EVENT_LOG_LEN=8192 -DHYDRA_DEBUG
CONFIG_DRV_CFLAGS += -DDRV_BCSP_SPLIT
#CONFIG_DRV_CFLAGS += -DHYDRA_CARD_DEBUG_EVENT_LOG_DATA_LEN=131072
export BLDTYPE +=-m32
export DRV_BCSP_SPLIT=1

KMAJ := $(shell uname -r | \
	sed -e 's/^\([0-9][0-9]*\)\.[0-9][0-9]*\.[0-9][0-9]*.*/\1/')
KMIN := $(shell uname -r | \
	sed -e 's/^[0-9][0-9]*\.\([0-9][0-9]*\)\.[0-9][0-9]*.*/\1/')
KREV := $(shell uname -r | \
	sed -e 's/^[0-9][0-9]*\.[0-9][0-9]*\.\([0-9][0-9]*\).*/\1/')

KVER_LE_2_6_32 := $(shell [ $(KMAJ) -lt 2 -o \
	$(KMAJ) -eq 2 -a $(KMIN) -lt 6 -o \
        $(KMAJ) -eq 2 -a $(KMIN) -eq 6 -a $(KREV) -le 32 ] && \
	echo 1 || echo 0)

ifeq ($(KVER_LE_2_6_32), 1)
	CONFIG_DRV_CFLAGS += -DUSE_OLD_KERNEL_FOR_USERMODEHELPER
endif

include config.generic.mk
