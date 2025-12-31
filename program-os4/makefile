
###########################################################################

.PHONY: all clean revision install makedirs

###########################################################################
#
# Compile info:
#
# Compile : make SYS=AOS4 GUI=RA GFX=P96
#
# Options:
#
#  SYS = AmigaOS3 (AOS3), AmigaOS4 (AOS4)
#  SYS - 'AOS3' 'AOS4'			-- Target System
#

TARGET		:= DOpus4
FLEXCAT		:= flexcat

# Default
SYS			?= AOS4

# Object Dir
OBJDIR		:= obj

# Binary Dir
BINDIR		:= bin

# Compiler Flags
CFLAGS		:= -O2
CFLAGS		+= -I.
CFLAGS		+= -I../include-os4
#CFLAGS		+= -DDEBUG
CFLAGS		+= -gstabs
CFLAGS		+= -Wno-deprecated-declarations

# Linker Flags
LDFLAGS		:=

# Link Libraries
LIBS		+= # -lauto 
LIBS		+= # -lraauto

# Empty Source File List (Will grow)
SRCS		:=

# Host SYS we compile on
HOSTOS		:= $(shell uname)

###########################################################################

# --

ifeq ($(HOSTOS),AmigaOS)

LS			:= list
RM			:= rm
RMDIR		:= rm -rf
MKDIR		:= mkdir -p

# --

else ifeq ($(HOSTOS),Linux)

LS			:= ls -lort
RM			:= rm
RMDIR		:= rm -rf
MKDIR		:= mkdir -p

# --

else

$(error Unknown Host SYS type: $(HOSTOS).)

endif

###########################################################################
# Set Target System
# -- AmigaOS3

ifeq ($(SYS),AOS3)

  $(info Compiling for AmigaOS3)

  CFLAGS	+= -D_AOS3_
  CFLAGS	+= -Isys_aos3

  LIBS		+= -lamiga

  TARGET	:= $(TARGET)_aos3

  OBJDIR	:= obj/aos3
  SRCDIRS	+= sys_aos3
  OSDIR		:= sys_aos3

  # Set Compiler
  CC		:= vc
  LD		:= vlink
  AS		:= vasmm68k_mot

###########################################################################
# Set Target System
# -- AmigaOS4

else ifeq ($(SYS),AOS4)

  $(info Compiling for AmigaOS4)

  CFLAGS	+= -D_AOS4_
  CFLAGS	+= -Isys_aos4
  CFLAGS	+= -mcrt=newlib

  LDFLAGS	+= -mcrt=newlib

  TARGET	:= $(TARGET)_aos4

  OBJDIR	:= obj/aos4
  SRCDIRS	+= sys_aos4
  OSDIR		:= sys_aos4

  # Set Compiler
  ifeq ($(HOSTOS),AmigaOS)

    STRIP	:= strip
    CC		:= gcc

  else

    STRIP	:= ppc-amigaos-strip
    CC		:= ppc-amigaos-gcc

  endif

  # Compiler flags that vbcc don't like
  CFLAGS	+= -W
  CFLAGS	+= -Wall
  CFLAGS	+= -MMD
  CFLAGS	+= -MP

###########################################################################
# Set Target System
# -- unknown

else

  $(error Unknown Target SYS type: $(SYS). Please set SYS to 'AOS3' or 'AOS4')

endif

###########################################################################
# - DOpus4 -

SRCDIRS		+= src

###########################################################################

SRCS		+= $(wildcard $(addsuffix /*.c, $(SRCDIRS)))
SRCS		+= sd/DOpus_Strings.c
SRCS		:= $(sort $(SRCS))

OBJS		:= $(SRCS:%.c=$(OBJDIR)/%.o)
DEPS		:= $(SRCS:%.c=$(OBJDIR)/%.d)

TARGET		:= $(BINDIR)/$(TARGET).exe
all:		makedirs sd/DOpus_Strings.c $(TARGET)

-include $(DEPS)

makedirs:
	@$(MKDIR) $(OBJDIR) $(OBJDIR)/$(OSDIR) $(OBJDIR)/$(GUIDIR) $(OBJDIR)/src $(BINDIR)

$(TARGET): $(OBJS)
	@echo "Linking '$@'"
	@$(CC) $(LDFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

clean:
	$(RMDIR) $(OBJDIR) $(TARGET) sd/DOpus_Strings.c sd/DOpus_Strings.h

revision:
	bumprev -v $(VERSION) -r $(REVISION) -n rVNCd -b rVNCd

strip:
	@$(LS) $(TARGET)
	@$(STRIP) $(TARGET)
	@$(LS) $(TARGET)

sd/DOpus_Strings.c:	../locale/DOpus4.cd sd/DOpus_Strings.h sd/DOpus_Strings_c.sd
	$(FLEXCAT)		../locale/DOpus4.cd sd/DOpus_Strings.c=sd/DOpus_Strings_c.sd

sd/DOpus_Strings.h:	../locale/DOpus4.cd sd/DOpus_Strings_h.sd
	$(FLEXCAT)		../locale/DOpus4.cd sd/DOpus_Strings.h=sd/DOpus_Strings_h.sd

$(OBJDIR)/%.o: %.c
	@echo "Compiling '$@'"
	@$(MKDIR) $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@

###########################################################################
