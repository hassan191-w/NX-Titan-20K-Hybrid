# devkitPro / libnx Makefile
# Builds an SDL2 homebrew NRO for Nintendo Switch.

TARGET      := NX_Titan_Driver
BUILD       := build
SOURCES     := source
DATA        :=
INCLUDES    := include

ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft
CFLAGS      := -g -Wall -Wextra -O2 -ffunction-sections -fdata-sections \
               $(ARCH) -I$(INCLUDES) -D__SWITCH__
CXXFLAGS    := $(CFLAGS) -std=gnu++17
ASFLAGS     := $(CFLAGS)

LDFLAGS     := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) \
               -Wl,-Map,$(notdir $*).map
LIBS        := -lSDL2_ttf -lfreetype -lSDL2 -lEGL -lglapi \
               -ldrm_nouveau -lstdc++ -lnx -lm
LIBDIRS     := $(PORTLIBS)

APP_TITLE   := NX-Titan 20K Hybrid
APP_AUTHOR  := NX-Titan Project
APP_VERSION := 1.0.0

include $(DEVKITPRO)/libnx/switch_rules
