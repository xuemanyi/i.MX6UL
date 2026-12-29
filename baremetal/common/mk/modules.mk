# 每个阶段只暴露一套同名头文件，避免双引号包含命中错误的版本。
ifeq ($(STARTUP_STAGE),4)
INCDIRS := soc/cc04 soc/sdk
else ifeq ($(STARTUP_STAGE),5)
INCDIRS := soc/cc05 soc/sdk soc/basic
else ifeq ($(STARTUP_STAGE),9)
INCDIRS := soc/cc05 soc/sdk soc/irq
ifeq ($(filter int,$(MODULES)),)
$(error IRQ startup requires the int module)
endif
else
$(error Invalid STARTUP_STAGE: $(STARTUP_STAGE))
endif

# MODULES 相对于公共 BSP 根目录，源码和头文件共用同一组有序路径。
BSP_ROOT := $(COMMON)/bsp
BSPDIRS := $(addprefix $(BSP_ROOT)/,$(MODULES))
module_sources = $(or $(wildcard $(1)/*.c),$(error No C sources in $(1)))
BSP_C := $(foreach dir,$(BSPDIRS),$(call module_sources,$(dir)))

ifeq ($(USE_STDIO),yes)
INCDIRS += stdio/include
STDIO_C := $(call module_sources,$(COMMON)/stdio/lib)
STDIO_ASM := obj/lib1funcs.o
endif
INCDIRS := $(addprefix $(COMMON)/,$(INCDIRS)) $(BSPDIRS)
ifneq ($(filter lcd,$(MODULES)),)
ifneq ($(words $(filter inc15 inc16,$(LCD_HEADERS))),1)
$(error Select inc15 or inc16 for LCD_HEADERS)
endif
INCDIRS += $(BSP_ROOT)/lcd/$(LCD_HEADERS)
endif
INCLUDE := $(addprefix -I,$(INCDIRS))

# 04 按对象名链接。Linaro 将汇编对象路径写入 ELF，保留原路径。
ifeq ($(STARTUP_STAGE),4)
START_OBJ := start.o
MAIN_OBJ := main.o
else
START_OBJ := obj/start.o
MAIN_OBJ := obj/main.o
endif
COMMON_C := $(STDIO_C) $(BSP_C)
COMMON_OBJS := $(addprefix obj/,$(notdir $(COMMON_C:.c=.o)))
OBJS := $(START_OBJ) $(STDIO_ASM) $(MAIN_OBJ) $(COMMON_OBJS)
ifneq ($(words $(OBJS)),$(words $(sort $(OBJS))))
$(error Duplicate object name or conflicting module versions)
endif
