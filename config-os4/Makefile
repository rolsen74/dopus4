# Makefile for ConfigOpus module

NAME := ConfigOpus
DESTDIR  := ../.bin
TARGET   := $(DESTDIR)/$(NAME)

CC = ppc-amigaos-gcc
STRIP = ppc-amigaos-strip
TOUCH = touch
MAKEDIR = mkdir -p
REMOVE = rm -r -f

OPTIMIZE = -O3
WARNINGS = -Wall -Wwrite-strings
DEBUG = -g
CFLAGS = -mcrt=newlib $(DEBUG) $(OPTIMIZE) $(WARNINGS) -I../include-os4
LDFLAGS = -mcrt=newlib -lauto

FLEXCAT = flexcat

ifdef REVISE
BUMPREV:= revision
else
REVISE = sub
endif

OBJS = main.o main1.o main2.o main3.o main4.o main5.o screen.o \
screen_arrows.o screen_colors.o screen_fonts.o screen_palette.o \
screen_sliders.o screen_screenmode.o data.o main7.o main8.o \
main9.o gadgets.o strings.o paint_mode.o chipdata.o swapmem.o \
autoinit_layers_base.o autoinit_layers_main.o

.PHONY: all debug clean
all: $(TARGET)

debug: all
ifneq ($(filter debug,$(MAKECMDGOALS)),)
CFLAGS += -DDEBUG
BUILD_MODE = debug
OTHER_MODE = release
else
BUILD_MODE = release
OTHER_MODE = debug
endif

%.o : %.c
	@echo ">>>>>Compiling $<"
	@$(CC) -c $< $(CFLAGS) -MMD -MP -o $@

$(TARGET): $(TARGET).debug
	$(STRIP) -s $< -o $@

$(TARGET).debug: $(OBJS)
	@$(MAKEDIR) $(DESTDIR)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

$(OBJS): configstrings.h .build-$(BUILD_MODE).d

.build-$(BUILD_MODE).d:
	@$(REMOVE) .build-$(OTHER_MODE).d
	@$(TOUCH) $@

data.o: data.c ConfigOpus_rev.h
ifdef BUMPREV
data.o: $(BUMPREV)
endif

configstrings.h: ../locale/DOpus4_Config.cd configstrings_h.sd
	$(FLEXCAT) ../locale/DOpus4_Config.cd configstrings.h=configstrings_h.sd

strings.c: ../locale/DOpus4_Config.cd configstrings.h strings_c.sd
	$(FLEXCAT) ../locale/DOpus4_Config.cd strings.c=strings_c.sd

# revision target
.PHONY: revision
revision:
	revbump ConfigOpus $(REVISE)

# clean target
clean:
	@$(REMOVE) *.o *.d .build-release.d .build-debug.d $(TARGET) $(TARGET).debug
	@$(REMOVE) configstrings.h strings.c

-include $(OBJS:.o=.d)
