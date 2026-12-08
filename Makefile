.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment")
endif

PORTLIBS	?= $(PS3DEV)/portlibs/ppu

CC		:= ppu-gcc
CXX		:= ppu-g++
LD		:= ppu-gcc
AS		:= ppu-as
AR		:= ppu-ar
OBJCOPY		:= ppu-objcopy

TARGET		:= gta6_ps3
TITLE_ID	:= GTA600001
CONTENTID	:= UP0001-$(TITLE_ID)_00-0000000000000001

CFLAGS		:= -O2 -Wall -mcpu=cell -mhard-float -mminimal-toc -D__PSL1GHT__ -ffunction-sections -fdata-sections \
		   -I. -I$(PSL1GHT)/ppu/include -I$(PORTLIBS)/include
LDFLAGS		:= -mcpu=cell -mhard-float -L$(PSL1GHT)/ppu/lib -L$(PORTLIBS)/lib
LIBS		:= -ltiny3d -lio -lsysutil -lsysmodule -lrsx -lgcm_sys -lm

OBJS		:= build/main.o

.PHONY: all clean pkg

all: $(TARGET).elf

build/main.o: main.c assets_data.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

clean:
	rm -rf build $(TARGET).elf $(TARGET).pkg

pkg: $(TARGET).elf
	rm -rf build/pkg
	mkdir -p build/pkg/USRDIR
	sfo.py -f sfo.xml build/pkg/PARAM.SFO || sfo.py sfo.xml build/pkg/PARAM.SFO
	cp ICON0.PNG build/pkg/ICON0.PNG
	make_self_npdrm $(TARGET).elf build/pkg/USRDIR/EBOOT.BIN $(CONTENTID)
	pkg.py --contentid $(CONTENTID) build/pkg/ $(TARGET).pkg
	ls -lh build/pkg/PARAM.SFO build/pkg/ICON0.PNG build/pkg/USRDIR/EBOOT.BIN $(TARGET).pkg
