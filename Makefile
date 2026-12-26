# SPDX-License-Identifier: GPL-3.0-or-later
NAME := agonselect

# MOSlet: 24 KiB for the image and BSS, 8 KiB for the descending stack.
RAM_START := 0x0B0000
RAM_SIZE  := 0x006000
STACKTOP  := 0x0B8000

AGONVEC_DIR ?= ../agonvec
AGONRUNTIME_ADDON_DIR ?= ../agonruntime-addon
EZ80MATH_DIR ?= ../ez80math
AGONVEC_MODULES := cli clock config input mos_env text vdp
include $(AGONVEC_DIR)/mk/agonvec.mk

include $(shell agondev-config --makefile)
include $(AGONRUNTIME_ADDON_DIR)/runtime.mk
CFLAGS += $(AGONVEC_CPPFLAGS) -I$(EZ80MATH_DIR)/public -Wall -Wextra
LIBS := $(EZ80MATH_DIR)/lib/libez80math.a

# The heap-free addon supplies the runtime; add just the SDK's OSCLI wrapper.
OSCLI := $(OBJDIR)/mos_oscli.o
$(OSCLI): $(LIBDIR)/libagon.a
	@mkdir -p $(@D)
	$(V)$(AR) p $< mos_oscli.o > $@

AV_OBJS := $(patsubst $(AGONVEC_ROOT)/src/%,$(OBJDIR)/agonvec/%.o,$(basename $(AGONVEC_SOURCES)))
$(LINKBINARY): $(AV_OBJS) $(OSCLI) $(LIBS)
$(OBJS): src/select.h
$(OBJDIR)/preview.o: src/models.h $(EZ80MATH_DIR)/public/ez80math.h
OBJS += $(AV_OBJS) $(OSCLI)

$(OBJS): Makefile $(AGONVEC_DIR)/mk/agonvec.mk
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.c
	@mkdir -p $(@D)
	$(V)$(CC) $(CFLAGS) $< -c -o $@
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.asm
	@mkdir -p $(@D)
	$(V)$(ASM) $(ASMFLAGS) $< -o $@
