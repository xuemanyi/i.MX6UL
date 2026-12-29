# 04～12 使用 PATH 中的工具链，13 起保留原 Linaro 和 libgcc 路径。
ifeq ($(TOOLCHAIN),system)
CROSS_COMPILE := arm-linux-gnueabihf-
CFLAGS := -Wall -O2 -nostdlib -ffreestanding
else ifeq ($(TOOLCHAIN),linaro)
TOOLCHAIN_DIR := /usr/local/arm/gcc-linaro-4.9.4-2017.01-x86_64_arm-linux-gnueabihf
CROSS_COMPILE := $(TOOLCHAIN_DIR)/bin/arm-linux-gnueabihf-
CFLAGS := -Wall -nostdlib -fno-builtin -O2
LIBPATH := -L$(TOOLCHAIN_DIR)/lib/gcc/arm-linux-gnueabihf/4.9.4 -lgcc
else
$(error Unknown TOOLCHAIN: $(TOOLCHAIN))
endif

CC      := $(CROSS_COMPILE)gcc
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
