TARGET ?= lcd
MAIN_SRC := project/main.c
STARTUP_STAGE := 9
TOOLCHAIN := linaro
ARCH_FLAGS := -marm -march=armv7-a
USE_STDIO := yes
LCD_HEADERS := inc15
MODULES := clk/extended led delay/extended beep gpio/extended key exit int \
	epit-timer key-filter uart lcd

include ../common/mk/rules.mk
