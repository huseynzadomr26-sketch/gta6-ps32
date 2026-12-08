.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment. export PSL1GHT=<path to>/psl1ght")
endif

include $(PSL1GHT)/ppu_rules

TARGET		:= gta6_ps3
BUILD		:= build
SOURCES		:= source
INCLUDES	:= include
DATA		:= data

TITLE_ID	:= GTA600001
CONTENTID	:= UP0001-$(TITLE_ID)_00-0000000000000001

CFLAGS		:= -g -O2 -Wall -ffunction-sections -fdata-sections $(MACHDEP) $(INCLUDE)
CXXFLAGS	:= $(CFLAGS)
LDFLAGS		:= $(MACHDEP) -Wl,-Map,$(notdir $@).map

LIBS		:= -ltiny3d -lio -lsysutil -lsysmodule -lrsx -lgcm_sys -lm

LIBDIRS		:= $(PORTLIBS) $(PSL1GHT)/ppu

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT	:= $(CURDIR)/$(TARGET)
export VPATH	:= $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:= $(CURDIR)/$(BUILD)

CFILES		:= $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES	:= $(CFILES:.c=.o)

export INCLUDE	:= $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
		   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
		   -I$(CURDIR)/$(BUILD)

export LIBPATHS	:= $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean pkg all

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo Clean...
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).pkg

pkg: $(BUILD)
	@rm -rf $(BUILD)/pkg
	@mkdir -p $(BUILD)/pkg/USRDIR
	@cp pkgfiles/PARAM.SFO $(BUILD)/pkg/PARAM.SFO
	@cp pkgfiles/ICON0.PNG $(BUILD)/pkg/ICON0.PNG
	make_self_npdrm $(TARGET).elf $(BUILD)/pkg/USRDIR/EBOOT.BIN $(CONTENTID)
	pkg.py --contentid $(CONTENTID) $(BUILD)/pkg/ $(TARGET).pkg
	@ls -lh $(BUILD)/pkg/PARAM.SFO $(BUILD)/pkg/ICON0.PNG $(BUILD)/pkg/USRDIR/EBOOT.BIN $(TARGET).pkg

else

$(OUTPUT).elf: $(OFILES)

endif
