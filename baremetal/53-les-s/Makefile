CROSS_COMPILE := arm-linux-gnueabihf-
AS      := $(CROSS_COMPILE)as
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
LOAD_ADDR := 0x87800000

.PHONY: all test clean
all: led.bin led.dis

test: led.bin
	python3 check_pwm.py

led.o: led.s
	$(AS) -mcpu=cortex-a7 -o $@ $<

led.elf: led.o
	$(LD) -Ttext $(LOAD_ADDR) -e _start -o $@ $<

led.bin: led.elf
	$(OBJCOPY) -O binary $< $@

led.dis: led.elf
	$(OBJDUMP) -d $< > $@

clean:
	$(RM) led.o led.elf led.bin led.dis
