TARGET ?= uart
MAIN_SRC := project/main.c
STARTUP_STAGE := 9
TOOLCHAIN := linaro

# 原工程未链接 epit-timer 和 key-filter，保留实际链接清单。
MODULES := clk/extended led delay/extended beep gpio/extended key exit int \
	uart

include ../common/mk/rules.mk
