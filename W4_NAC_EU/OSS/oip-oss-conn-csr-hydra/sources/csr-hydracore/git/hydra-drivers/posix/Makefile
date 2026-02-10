#############################################################################
#
# Copyright (c) 2010-2015 Qualcomm Technologies International, Ltd.
#
# All Rights Reserved.
#
#############################################################################
CONFIG ?= debug

CPPFLAGS += -I../include -I../../common/interface/gen/host
CFLAGS += -Wall -g -Werror

ifdef OSKADIR
CPPFLAGS += -I$(OSKADIR)/posix/include -I$(OSKADIR)/include
endif
ifdef SDIOEMBDIR
CPPFLAGS += -I$(SDIOEMBDIR)/include
endif

libs_test := libhydra.a libhydra_user_test.a

libs := libhydra_user.a

hydra_sources := \
	../chip/chip.c \
	../chip/chip_driver.c \
	../chip/complete.c \
	../chip/hif.c \
	../chip/queue.c \
	../chip/queue_pair.c \
	../chip/service.c \
	../chip/service_manager.c \
	../chip/service_record.c \
	../chip/isp.c \
	../chip/ccp.c \
	../chip/hostmsg.c \
	../chip/ptap.c \
	../chip/ptap_rx.c \
	../chip/ptap_tx.c \
	../chip/ptap_data_ops.c \
	../chip/ptap_isp_client_ops.c \
	../chip/ptap_service_driver_api_ops.c \
	../chip/ptap_q_pair_ops.c \
	../chip/ptap_query_ops.c \
	../chip/ptap_service_ops.c \
	../chip/file_server.c \
	../chip/secondary_hif.c \
	../generic/driver.c \
	../hif/loopback/loopback_hif.c \
	../hif/sdio/bta.c \
	../hif/sdio/card.c \
	../hif/sdio/card_io.c \
	../hif/sdio/func.c \
	../hif/sdio/hsp.c \
	../hif/sdio/hsp_io.c \
	../hif/sdio/request.c \
	../lib/mbuf.c \
	core_lib.c \
	ptap_tcp.c \
	file.c \
	service/proxy.c

hydra_user_test_sources := \
	../lib/mbuf.c \
	../userspace/isp_client_user_space.c \
	../userspace/service_driver_user_space.c \
	userspace/libptap.c

hydra_user_sources := \
	../lib/mbuf.c \
	../userspace/isp_client_user_space.c \
	../userspace/service_driver_user_space.c \
	../linux/userspace/libptap.c

BUILDDIR := _builds/$(CONFIG)/posix

hydra_objs := $(hydra_sources:%.c=$(BUILDDIR)/%.o)
hydra_deps := $(hydra_objs:.o=.d)

hydra_user_objs := $(hydra_user_sources:%.c=$(BUILDDIR)/%.o)
hydra_user_deps := $(hydra_user_objs:.o=.d)

hydra_user_test_objs := $(hydra_user_test_sources:%.c=$(BUILDDIR)/%.o)
hydra_user_test_deps := $(hydra_user_test_objs:.o=.d)


$(BUILDDIR)/%.o: %.c
	@test -e $(dir $@) || mkdir -p $(dir $@)
	@$(CC) $(CPPFLAGS) -M  -MF $(@:.o=.d) -MT "$@ $(@:.o=.d)" $<
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

all: $(libs)

test: $(libs_test)

libhydra.a: $(hydra_objs)
	$(AR) r $@ $^

libhydra_user.a: $(hydra_user_objs)
	$(AR) r $@ $^

libhydra_user_test.a: $(hydra_user_test_objs)
	$(AR) r $@ $^

clean:
	rm -rf _builds/$(CONFIG)
	rm -f $(libs)
	rm -f $(libs_test)

-include $(hydra_deps) $(hydra_user_deps) $(hydra_user_test_deps)
