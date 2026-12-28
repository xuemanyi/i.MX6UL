CROSS_COMPILE := arm-linux-gnueabihf-
CC      := $(CROSS_COMPILE)gcc
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
COMMON  := start.o uart.o main.o
OBJS    := $(COMMON) board.o board-ul.o
ARCH_FLAGS := -mcpu=cortex-a7 -marm -mfloat-abi=soft
CFLAGS := $(ARCH_FLAGS) -std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-pie -MMD -MP

.PHONY: all clean test
all: uart.bin uart.dis

%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

uart.dis: uart.elf
	$(OBJDUMP) -d $< > $@

uart.elf: board.o
uart-ul.elf: board-ul.o
uart.elf uart-ul.elf: $(COMMON) imx6ul.lds
	$(LD) -T imx6ul.lds -o $@ $(filter %.o,$^)

board-ul.o: board.c
	$(CC) $(CFLAGS) -DIMX6UL -c -o $@ $<

start.o: start.s
	$(CC) $(ARCH_FLAGS) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

test: uart.bin uart-ul.bin
	python3 check_uart.py

clean:
	$(RM) $(OBJS) $(OBJS:.o=.d) uart.elf uart.bin uart.dis uart-ul.elf uart-ul.bin

-include $(OBJS:.o=.d)
