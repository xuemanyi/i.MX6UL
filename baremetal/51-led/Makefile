CROSS_COMPILE := arm-linux-gnueabihf-
CC      := $(CROSS_COMPILE)gcc
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump

OBJS := start.o main.o led.o
ARCH_FLAGS := -mcpu=cortex-a7 -marm -mfloat-abi=soft
CFLAGS := $(ARCH_FLAGS) -O2 -Wall -Wextra -ffreestanding -fno-pie

.PHONY: all clean
all: led.bin led.dis

led.bin: led.elf
	$(OBJCOPY) -O binary $< $@

led.dis: led.elf
	$(OBJDUMP) -d $< > $@

led.elf: $(OBJS) imx6ul.lds
	$(LD) -T imx6ul.lds -o $@ $(OBJS)

start.o: start.s
	$(CC) $(ARCH_FLAGS) -c -o $@ $<

%.o: %.c led.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	$(RM) $(OBJS) led.elf led.bin led.dis
