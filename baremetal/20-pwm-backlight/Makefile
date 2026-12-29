STARTUP_STAGE := 9
LDSCRIPT := obj/imx6ul.lds

TARGET ?= backlight

TOOLCHAIN_DIR := /usr/local/arm/gcc-linaro-4.9.4-2017.01-x86_64_arm-linux-gnueabihf
CROSS_COMPILE := $(TOOLCHAIN_DIR)/bin/arm-linux-gnueabihf-

CC := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump

CFLAGS := -Wall -nostdlib -fno-builtin -c -O2 -marm -march=armv7-a
LIBPATH := -L$(TOOLCHAIN_DIR)/lib/gcc/arm-linux-gnueabihf/4.9.4 -lgcc

INCDIRS	:= ../common/soc/cc05 ../common/soc/sdk ../common/soc/irq \
	../common/stdio/include \
	../common/bsp/clk/extended \
	../common/bsp/led \
	../common/bsp/delay/extended \
	../common/bsp/beep \
	../common/bsp/gpio/extended \
	../common/bsp/key \
	../common/bsp/exit \
	../common/bsp/int \
	../common/bsp/epit-timer \
	../common/bsp/key-filter \
	../common/bsp/uart \
	../common/bsp/lcd ../common/bsp/lcd/inc16 \
	../common/bsp/rtc \
	../common/bsp/i2c \
	../common/bsp/ap3216c \
	../common/bsp/spi \
	../common/bsp/icm20608 \
	../common/bsp/touchscreen \
	../common/bsp/backlight

SRCDIRS	:= project ../common/startup \
	../common/stdio/lib \
	../common/bsp/clk/extended \
	../common/bsp/led \
	../common/bsp/delay/extended \
	../common/bsp/beep \
	../common/bsp/gpio/extended \
	../common/bsp/key \
	../common/bsp/exit \
	../common/bsp/int \
	../common/bsp/epit-timer \
	../common/bsp/key-filter \
	../common/bsp/uart \
	../common/bsp/lcd ../common/bsp/lcd/inc16 \
	../common/bsp/rtc \
	../common/bsp/i2c \
	../common/bsp/ap3216c \
	../common/bsp/spi \
	../common/bsp/icm20608 \
	../common/bsp/touchscreen \
	../common/bsp/backlight \

INCLUDE := $(patsubst %, -I%, $(INCDIRS))

SFILES := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.S))
CFILES := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.c))

SFILENDIR := $(notdir $(SFILES))
CFILENDIR := $(notdir $(CFILES))

SOBJS := $(patsubst %, obj/%, $(SFILENDIR:.S=.o))
COBJS := $(patsubst %, obj/%, $(CFILENDIR:.c=.o))
OBJS := $(SOBJS) $(COBJS)

VPATH := $(SRCDIRS)

.PHONY: clean

$(TARGET).bin : $(OBJS) $(LDSCRIPT)
	$(LD) -T$(LDSCRIPT) -o $(TARGET).elf $(OBJS) $(LIBPATH)
	$(OBJCOPY) -O binary -S $(TARGET).elf $@
	$(OBJDUMP) -D -m arm $(TARGET).elf > $(TARGET).dis

$(SOBJS) : obj/%.o : %.S
	@mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -o $@ $<

$(COBJS) : obj/%.o : %.c
	@mkdir -p obj
	$(CC) $(CFLAGS) $(INCLUDE) -o $@ $<

clean:
	rm -rf $(LDSCRIPT) $(TARGET).elf $(TARGET).dis $(TARGET).bin $(COBJS) $(SOBJS)

obj/start.o: CC += -DSTARTUP_STAGE=$(STARTUP_STAGE)
$(OBJS): Makefile

$(LDSCRIPT): ../common/ld/imx6ul.lds Makefile
	@mkdir -p $(@D)
	$(CC) -E -P -x c -DSTARTUP_STAGE=$(STARTUP_STAGE) $< -o $@
