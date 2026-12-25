CROSS_COMPILE ?= arm-linux-gnueabihf-
CC := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
COMMON := ../24-common
clock := soc/imx6ul/clock
gpio := soc/imx6ul/gpio
gic := soc/imx6ul/gic
board := board/alpha/io
gpt := drivers/gpt
epit := drivers/epit
uart := drivers/uart
i2c := drivers/i2c
spi := drivers/ecspi
rtc := drivers/rtc
pwm := drivers/pwm
lcd := drivers/lcd
panels := board/alpha/panels
light := devices/ap3216c
motion := devices/icm20608
touch := devices/touch
format := core/format
input := core/input
date := core/date
samples := core/samples
graphics := core/graphics
memory := runtime/memory
requires_clock := gpt
requires_gpt := clock
requires_gpio :=
requires_board := clock gpio uart
requires_uart := clock gpt
requires_epit := clock gpt
requires_i2c := clock gpt
requires_spi := clock gpio gpt
requires_rtc := date gpt
requires_pwm := clock gpio gpt gic
requires_lcd := clock gpio gpt graphics panels
requires_light := i2c samples
requires_motion := spi samples
requires_touch := i2c gpio clock gpt samples
expand = $(sort $(1) $(foreach m,$(1),$(requires_$(m))))
RESOLVED := $(call expand,$(MODULES) memory)
RESOLVED := $(call expand,$(RESOLVED))
RESOLVED := $(call expand,$(RESOLVED))
RESOLVED := $(call expand,$(RESOLVED))
RESOLVED := $(call expand,$(RESOLVED))
ifneq ($(RESOLVED),$(call expand,$(RESOLVED)))
$(error Module dependency closure did not converge)
endif
$(foreach m,$(RESOLVED),$(if $($(m)),,$(error Unknown module $(m))))
SOURCES := $(foreach m,$(RESOLVED),$($(m)).c)
OBJECTS := build/main.o $(addprefix build/common/,$(SOURCES:.c=.o)) build/start.o
ifeq ($(ASSEMBLY_ONLY),1)
OBJECTS := build/led.o
endif
CPPFLAGS := -I$(COMMON)/include
CFLAGS := -std=c11 -Os -g -Wall -Wextra -Werror -Wshadow -ffreestanding \
 -fno-builtin -fno-stack-protector -fno-pie -fno-common -fno-unwind-tables \
 -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections \
 -mcpu=cortex-a7 -marm -mfloat-abi=soft
# 当前工具链无裸机libc，显式链接本组所需实现，仍可使用标准头文件。
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--gc-sections,-Map=build/$(TARGET).map \
 -T$(COMMON)/arch/arm/linker.ld
.PHONY: all check clean
all: build/$(TARGET).bin build/$(TARGET).dis
$(OBJECTS): Makefile $(COMMON)/build.mk
build/main.o: main.c
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(EXTRA_CFLAGS) -MD -MP -MF $(@:.o=.d) -c $< -o $@
build/common/%.o: $(COMMON)/%.c
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MD -MP -MF $(@:.o=.d) -c $< -o $@
build/start.o: $(COMMON)/arch/arm/start.S
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MD -MP -MF build/start.d -c $< -o $@
build/led.o: led.S
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MD -MP -MF build/led.d -c $< -o $@
build/$(TARGET).elf: $(OBJECTS) $(COMMON)/arch/arm/linker.ld $(COMMON)/build.mk
	$(CC) -### $(CFLAGS) $(LDFLAGS) $(OBJECTS) -o $@ 2> build/$(TARGET).link.txt
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJECTS) -o $@
build/$(TARGET).bin: build/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
build/$(TARGET).dis: build/$(TARGET).elf
	$(OBJDUMP) -d $< > $@
check: all
	python3 $(COMMON)/tests/audit.py --prefix $(CROSS_COMPILE) build/$(TARGET).elf
clean:
	rm -rf build
-include $(OBJECTS:.o=.d)
