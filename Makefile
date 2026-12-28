ifeq ($(strip $(DEVKITPRO)),)
export DEVKITPRO := /opt/devkitpro
endif

ifeq ($(strip $(DEVKITARM)),)
export DEVKITARM := $(DEVKITPRO)/devkitARM
endif

include $(DEVKITPRO)/devkitARM/3ds_rules

TARGET := lumen-drift
BUILD := build
SOURCES := source
INCLUDES := include

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -Wall -O2 -mword-relocations $(ARCH)
CFLAGS += -I$(DEVKITPRO)/libctru/include
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -L$(DEVKITPRO)/libctru/lib -Wl,-Map,$(notdir $*.map)
LIBS := -lctru -lm

ifeq ($(OS),Windows_NT)
RM = del /Q
else
RM = rm -f
endif

SRCS := $(shell find $(SOURCES) -name '*.c')
OBJS := $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET).3dsx $(TARGET).smdh

$(BUILD)/%.o: $(SOURCES)/%.c
	@mkdir -p $(dir $@)
	$(CC) -MMD -MP -MF $(@:.o=.d) -c $< -o $@ $(CFLAGS)

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	@mkdir -p $(BUILD)
	3dsxtool $< $@ --smdh=$(TARGET).smdh

$(TARGET).smdh:
	@smdhtool --create "Lumen Drift" "Recover every light shard." "VORAH" $(DEVKITPRO)/libctru/default_icon.png $(TARGET).smdh

clean:
	$(RM) -r $(BUILD) 2>/dev/null || true
	$(RM) $(TARGET).elf $(TARGET).3dsx $(TARGET).smdh

-include $(DEPS)
