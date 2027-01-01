# Makefile for Reconstructed Midi Fighter 64 2026 Firmware (ATmega32U4 + LUFA-151115)
# Native Windows/POSIX compatible GNU Make build (does not require external /bin/sh).

MCU        = atmega32u4
ARCH       = AVR8
BOARD      = NONE
F_CPU      = 16000000
F_USB      = $(F_CPU)
OPT        = s
TARGET     = midifighter64
LUFA_PATH  = ../LUFA-151115
OBJDIR     = build

CC         = avr-gcc
OBJCOPY    = avr-objcopy
OBJDUMP    = avr-objdump
SIZE       = avr-size
NM         = avr-nm

LUFA_OPTS  = -DUSB_DEVICE_ONLY \
             -DFIXED_CONTROL_ENDPOINT_SIZE=64 \
             -DFIXED_NUM_CONFIGURATIONS=1 \
             -DUSE_FLASH_DESCRIPTORS \
             -DUSE_STATIC_OPTIONS="(USB_DEVICE_OPT_FULLSPEED | USB_OPT_REG_ENABLED | USB_OPT_AUTO_PLL)"

CDEFS      = -DF_CPU=$(F_CPU)UL \
             -DF_USB=$(F_USB)UL \
             -DBOARD=BOARD_$(BOARD) \
             -DARCH=ARCH_$(ARCH) \
             $(LUFA_OPTS) \
             -DLIGHTSHOW \
             -DCOMBO

CFLAGS     = -mmcu=$(MCU) \
             -O$(OPT) \
             -g \
             -std=gnu99 \
             -funsigned-char \
             -funsigned-bitfields \
             -ffunction-sections \
             -fno-inline-small-functions \
             -fpack-struct \
             -fshort-enums \
             -fno-strict-aliasing \
             -Wall \
             -Wstrict-prototypes \
             -I. \
             -I$(LUFA_PATH) \
             $(CDEFS)

LDFLAGS    = -mmcu=$(MCU) \
             -Wl,--relax \
             -Wl,--gc-sections \
             -Wl,-Map=$(TARGET).map,--cref \
             -lm

APP_SRC    = combo.c \
             config.c \
             display.c \
             eeprom.c \
             features_20260917.c \
             jumptoboot.c \
             key.c \
             led.c \
             midi.c \
             midifighter64.c \
             random.c \
             sysex.c \
             usb_descriptors.c

LUFA_USB   = $(LUFA_PATH)/LUFA/Drivers/USB
LUFA_SRC   = $(LUFA_USB)/Core/AVR8/USBController_AVR8.c \
             $(LUFA_USB)/Core/AVR8/USBInterrupt_AVR8.c \
             $(LUFA_USB)/Core/AVR8/Device_AVR8.c \
             $(LUFA_USB)/Core/AVR8/Endpoint_AVR8.c \
             $(LUFA_USB)/Core/AVR8/EndpointStream_AVR8.c \
             $(LUFA_USB)/Core/ConfigDescriptors.c \
             $(LUFA_USB)/Core/Events.c \
             $(LUFA_USB)/Core/USBTask.c \
             $(LUFA_USB)/Core/DeviceStandardReq.c \
             $(LUFA_USB)/Class/Device/MIDIClassDevice.c

APP_OBJ    = $(patsubst %.c,$(OBJDIR)/%.o,$(APP_SRC))
LUFA_OBJ   = $(patsubst %.c,$(OBJDIR)/lufa_%.o,$(notdir $(LUFA_SRC)))
ALL_OBJ    = $(APP_OBJ) $(LUFA_OBJ)

vpath %.c $(LUFA_USB)/Core/AVR8 $(LUFA_USB)/Core $(LUFA_USB)/Class/Device

.PHONY: all clean size disasm

all: $(TARGET).elf $(TARGET).hex size

$(OBJDIR):
ifeq ($(OS),Windows_NT)
	@if not exist "$(OBJDIR)" mkdir "$(OBJDIR)"
else
	@mkdir -p "$(OBJDIR)"
endif

$(OBJDIR)/%.o: %.c | $(OBJDIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(OBJDIR)/lufa_%.o: %.c | $(OBJDIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(TARGET).elf: $(ALL_OBJ)
	$(CC) $(ALL_OBJ) $(LDFLAGS) -o $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock -R .signature $< $@

disasm: $(TARGET).elf
	$(OBJDUMP) -d -S $< > $(TARGET).lss

size: $(TARGET).elf
	$(SIZE) $(TARGET).elf

clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(OBJDIR)" rmdir /s /q "$(OBJDIR)"
	@del /q $(TARGET).elf $(TARGET).hex $(TARGET).map $(TARGET).lss 2>nul || exit 0
else
	rm -rf $(OBJDIR) $(TARGET).elf $(TARGET).hex $(TARGET).map $(TARGET).lss
endif
