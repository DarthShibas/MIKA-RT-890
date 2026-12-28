TARGET = firmware

OBJS =

# Startup files
OBJS += startup/start.o
OBJS += startup/init.o

# BSP
OBJS += bsp/crm.o
OBJS += bsp/gpio.o
OBJS += bsp/misc.o
OBJS += bsp/tmr.o

# Drivers
OBJS += driver/audio.o
OBJS += driver/backlight.o
OBJS += driver/battery.o
OBJS += driver/beep.o
OBJS += driver/bk1080.o
OBJS += driver/bk4819.o
OBJS += driver/crm.o
OBJS += driver/delay.o
OBJS += driver/key.o
OBJS += driver/led.o
OBJS += driver/pwm.o
OBJS += driver/serial-flash.o
OBJS += driver/speaker.o
OBJS += driver/st7735s.o
OBJS += driver/uart.o

# "App" logic
OBJS += app/css.o
OBJS += app/flashlight.o
OBJS += app/fm.o
OBJS += app/lock.o
OBJS += app/menu.o
OBJS += app/radio.o
OBJS += app/spectrum.o
OBJS += app/t9.o
OBJS += app/uart.o
OBJS += app/update.o

# Helper code
OBJS += helper/dtmf.o
OBJS += helper/helper.o
OBJS += helper/inputbox.o

# Misc data
OBJS += misc.o

# Radio management
OBJS += radio/channels.o
OBJS += radio/data.o
OBJS += radio/detector.o
OBJS += radio/frequencies.o
OBJS += radio/hardware.o
OBJS += radio/scheduler.o
OBJS += radio/settings.o

# Tasks
OBJS += task/alarm.o
OBJS += task/am-fix.o
OBJS += task/battery.o
OBJS += task/cursor.o
OBJS += task/encrypt.o
OBJS += task/fmscanner.o
OBJS += task/keyaction.o
OBJS += task/keys.o
OBJS += task/idle.o
OBJS += task/incoming.o
OBJS += task/lock.o
OBJS += task/noaa.o
OBJS += task/ptt.o
OBJS += task/rssi.o
OBJS += task/scanner.o
OBJS += task/screen.o
OBJS += task/sidekeys.o
OBJS += task/timeout.o
OBJS += task/voice.o
OBJS += task/vox.o

# User Interface
OBJS += ui/boot.o
OBJS += ui/dialog.o
OBJS += ui/font.o
OBJS += ui/gfx.o
OBJS += ui/helper.o
OBJS += ui/theme.o
OBJS += ui/main.o
OBJS += ui/menu.o
OBJS += ui/noaa.o
OBJS += ui/version.o
OBJS += ui/vfo.o

# Main

OBJS += main.o

TOP := $(shell pwd)
SDK := $(TOP)/external/SDK

# build.sh sets CC, LD, AS, OBJCOPY and SIZE: clang, by way of toolchain/cc
OBJCOPY = llvm-objcopy
SIZE = llvm-size

CFLAGS = -Oz -Wall -mcpu=cortex-m4 -flto -fno-builtin -fshort-enums -fno-delete-null-pointer-checks -ffunction-sections -std=c2x -MMD
CFLAGS += -DAT32F421C8T7
LDFLAGS = -mcpu=cortex-m4 -flto -Oz -Wl,-T,firmware.ld -Wl,--gc-sections

INC =
INC += -I $(TOP)
INC += -I $(SDK)/libraries/cmsis/cm4/device_support
INC += -I $(SDK)/libraries/cmsis/cm4/core_support/
INC += -I $(SDK)/libraries/drivers/inc/

DEPS = $(OBJS:.o=.d)

all: $(TARGET)
	$(OBJCOPY) -O binary $< $<.bin
	python3 -c "d=open('$<.bin','rb').read();assert len(d)<=60416,'too big';print('used',len(d),'of 60416');open('$<.bin','wb').write(d+bytes(max(0,60416-len(d))))"
	$(SIZE) $<

$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

%.o: %.S
	$(AS) $< -o $@

-include $(DEPS)

clean:
	rm -f $(TARGET).bin $(TARGET)
	find . \( -name '*.o' -o -name '*.d' \) -not -path './.git/*' -delete
