# Cypress SDK application build. Set FX3FWROOT to the SDK installation root
# and provide ARMGCC_INSTALL_PATH / ARMGCC_VERSION required by the SDK.
# Mock example (default):
#   make FX3FWROOT=/opt/ez-usb-fx3-linux ARMGCC_INSTALL_PATH=/opt/gcc-arm \
#        ARMGCC_VERSION=13.2.1
# Production DMA example (requires the real generated GPIF II header):
#   make METOO_FX3_BACKEND=dma \
#        METOO_FX3_GPIF_INCLUDE_DIR=/path/to/generated \
#        METOO_FX3_GPIF_CONFIG_HEADER=metoo_gpif2config.h \
#        FX3FWROOT=/opt/ez-usb-fx3-linux ARMGCC_INSTALL_PATH=/opt/gcc-arm \
#        ARMGCC_VERSION=13.2.1

ifndef FX3FWROOT
$(error FX3FWROOT must point to the Cypress FX3 SDK installation root)
endif

all: compile

include $(FX3FWROOT)/fw_build/fx3_fw/fx3_build_config.mak

MODULE = metoo_fx3
METOO_FX3_BACKEND ?= mock

ifeq ($(METOO_FX3_BACKEND),mock)
METOO_FX3_BACKEND_VALUE = 0
else ifeq ($(METOO_FX3_BACKEND),dma)
METOO_FX3_BACKEND_VALUE = 1
ifndef METOO_FX3_GPIF_CONFIG_HEADER
$(error DMA backend requires METOO_FX3_GPIF_CONFIG_HEADER naming the real generated GPIF II header)
endif
else
$(error METOO_FX3_BACKEND must be mock or dma)
endif

USER_CFLAGS += -Iinclude -I../../protocol/include \
               -DMETOO_FX3_BACKEND=$(METOO_FX3_BACKEND_VALUE) \
               -Wall -Wextra -Wpedantic

# The editable GPIF II project is under gpif/metoo_gpif.cydsn/. Generate its
# configuration header with GPIF II Designer before production GPIF activation.
# Step 3A only selects and compiles the DMA application backend; Step 3B must
# add the matching CyU3PGpifLoad()/GPIF-start calls before hardware use.
ifeq ($(METOO_FX3_BACKEND),dma)
USER_CFLAGS += -DMETOO_FX3_GPIF_CONFIG_HEADER=\"$(METOO_FX3_GPIF_CONFIG_HEADER)\"
ifdef METOO_FX3_GPIF_INCLUDE_DIR
USER_CFLAGS += -I$(METOO_FX3_GPIF_INCLUDE_DIR)
endif
endif

SOURCE = src/metoo_fx3_main.c \
         src/metoo_fx3_app.c \
         src/metoo_fx3_descriptors.c \
         src/metoo_fx3_ep0.c \
         src/metoo_fx3_async.c \
         src/metoo_fx3_dma_transport.c \
         src/metoo_fx3_mock_core.c \
         ../../protocol/src/metoo_protocol.c \
         cyfxtx.c

ifeq ($(CYFXBUILD),arm)
SOURCE_ASM = cyfx_startup.S
else
SOURCE_ASM = cyfx_gcc_startup.S
endif

C_OBJECT = $(SOURCE:%.c=./%.o)
A_OBJECT = $(SOURCE_ASM:%.S=./%.o)
EXES = $(MODULE).$(EXEEXT)

$(MODULE).$(EXEEXT): $(A_OBJECT) $(C_OBJECT)
	$(LINK)

cyfxtx.c:
	cp $(FX3FWROOT)/fw_build/fx3_fw/cyfxtx.c .

cyfx_startup.S:
	cp $(FX3FWROOT)/fw_build/fx3_fw/cyfx_startup.S .

cyfx_gcc_startup.S:
	cp $(FX3FWROOT)/fw_build/fx3_fw/cyfx_gcc_startup.S .

$(C_OBJECT): %.o: %.c
	$(COMPILE)

$(A_OBJECT): %.o: %.S
	$(ASSEMBLE)

clean:
	rm -f ./$(MODULE).$(EXEEXT) ./$(MODULE).map
	rm -f $(C_OBJECT) $(A_OBJECT)
	rm -f cyfxtx.c cyfx_startup.S cyfx_gcc_startup.S

compile: $(C_OBJECT) $(A_OBJECT) $(EXES)

.PHONY: all compile clean
