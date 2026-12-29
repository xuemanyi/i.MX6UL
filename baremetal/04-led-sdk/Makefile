STARTUP_STAGE := 4
LDSCRIPT := obj/imx6ul.lds

CROSS_COMPILE := arm-linux-gnueabihf-
NAME          ?= ledc

CC      := $(CROSS_COMPILE)gcc
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump

OBJS := start.o main.o

CFLAGS := -Wall -O2 -nostdlib -ffreestanding -I../common/soc/cc04 -I../common/soc/sdk

all: $(NAME).bin

$(NAME).bin: $(OBJS) $(LDSCRIPT)
	$(LD) -T$(LDSCRIPT) -o $(NAME).elf $(OBJS)
	$(OBJCOPY) -O binary -S $(NAME).elf $@
	$(OBJDUMP) -D -m arm $(NAME).elf > $(NAME).dis

start.o: ../common/startup/start.S
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.s
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(LDSCRIPT) *.o $(NAME).bin $(NAME).elf $(NAME).dis

.PHONY: all clean

start.o: CC += -DSTARTUP_STAGE=$(STARTUP_STAGE)
$(OBJS): Makefile

$(LDSCRIPT): ../common/ld/imx6ul.lds Makefile
	@mkdir -p $(@D)
	$(CC) -E -P -x c -DSTARTUP_STAGE=$(STARTUP_STAGE) $< -o $@
