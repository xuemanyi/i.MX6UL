CROSS_COMPILE := arm-linux-gnueabihf-
CC      := $(CROSS_COMPILE)gcc
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
# 每个镜像只链接一个板级对象。应用、启动和串口驱动在 UL 与 ULL 间共用。
COMMON  := start.o uart.o printf.o input.o main.o
OBJS    := $(COMMON) board.o board-ul.o
# 前级无需开启浮点单元。裸机链接直接使用 ld，不引入系统启动文件。
ARCH_FLAGS := -mcpu=cortex-a7 -marm -mfloat-abi=soft
CFLAGS := $(ARCH_FLAGS) -std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-pie -MMD -MP

.PHONY: all clean test
all: printf.bin printf.dis

%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

printf.dis: printf.elf
	$(OBJDUMP) -d $< > $@

# 同名目标的依赖会合并。链接时过滤出目标文件，链接脚本通过 -T 单独传入。
printf.elf: board.o
printf-ul.elf: board-ul.o
printf.elf printf-ul.elf: $(COMMON) imx6ul.lds
	$(LD) -T imx6ul.lds -o $@ $(filter %.o,$^)

# 用不同的目标文件名隔离两种预处理结果，允许并行构建。
board-ul.o: board.c
	$(CC) $(CFLAGS) -DIMX6UL -c -o $@ $<

start.o: start.s
	$(CC) $(ARCH_FLAGS) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# 两种镜像都检查构建，QEMU 的 UL 机型只运行 printf-ul.bin。
test: printf.bin printf-ul.bin
	python3 check_printf.py

clean:
	$(RM) $(OBJS) $(OBJS:.o=.d) printf.elf printf.bin printf.dis printf-ul.elf printf-ul.bin

# -MMD 记录项目头文件依赖，首次构建时允许 .d 文件尚不存在。
-include $(OBJS:.o=.d)
