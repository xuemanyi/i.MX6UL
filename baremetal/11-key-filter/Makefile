TARGET ?= bsp
MAIN_SRC := project/main.c
STARTUP_STAGE := 9
TOOLCHAIN := system
MODULES := clk/extended led delay/basic beep gpio/extended key int exit \
	epit-timer key-filter

include ../common/mk/rules.mk
