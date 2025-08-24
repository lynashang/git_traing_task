
CROSS_COMPILE ?= arm-linux-gnueabihf-
AS		= $(CROSS_COMPILE)as
LD		= $(CROSS_COMPILE)ld
CC		= $(CROSS_COMPILE)gcc
CPP		= $(CC) -E
AR		= $(CROSS_COMPILE)ar
NM		= $(CROSS_COMPILE)nm

STRIP		= $(CROSS_COMPILE)strip
OBJCOPY		= $(CROSS_COMPILE)objcopy
OBJDUMP		= $(CROSS_COMPILE)objdump

export AS LD CC CPP AR NM
export STRIP OBJCOPY OBJDUMP

CFLAGS := -Wall -O2 -g
CFLAGS += -I $(shell pwd)/include
#CFLAGS += -I /home/linux/tools/tslib/include
CFLAGS += -I /home/nana/linux/tools/tslib-1.21/tslib/include
CFLAGS += -I /home/nana/linux/tools/freetype/include/freetype2

LDFLAGS += -lpthread 
LDFLAGS += -L /home/nana/linux/tools/tslib-1.21/tslib/lib -lts
LDFLAGS += -L /home/nana/linux/tools/freetype/lib -lfreetype 
LDFLAGS += -L /home/nana/linux/tools/zlib/lib -lz
LDFLAGS += -L /home/nana/linux/tools/png/lib -lpng -lm
export CFLAGS LDFLAGS


TOPDIR := $(shell pwd)
export TOPDIR

TARGET := test


obj-y += display/  
#obj-y += unittest/
obj-y += input/
obj-y += font/
obj-y += ui/
obj-y += page/
obj-y += config/
obj-y += business/

all : start_recursive_build $(TARGET)
	@echo $(TARGET) has been built!

start_recursive_build:
	make -C ./ -f $(TOPDIR)/Makefile.build

$(TARGET) : built-in.o
	$(CC) -o $(TARGET) built-in.o $(LDFLAGS)

clean:
	rm -f $(shell find -name "*.o")
	rm -f $(TARGET)

distclean:
	rm -f $(shell find -name "*.o")
	rm -f $(shell find -name "*.d")
	rm -f $(TARGET)
	