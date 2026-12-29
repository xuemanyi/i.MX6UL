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

# 仅扫描显式选定的目录，保留清单顺序，目录写错时直接报错。
module_sources = $(or $(wildcard $(COMMON)/$(1)/*.c),$(error No C sources in $(1)))
BSPDIRS := $(addprefix bsp/,$(MODULES))
BSP_C := $(foreach dir,$(BSPDIRS),$(call module_sources,$(dir)))
ifneq ($(words $(BSP_C)),$(words $(sort $(notdir $(BSP_C)))))
$(error Duplicate BSP source or conflicting module versions)
endif

ifeq ($(USE_STDIO),yes)
INCDIRS += stdio/include
STDIO_C := $(call module_sources,stdio/lib)
STDIO_ASM := obj/lib1funcs.o
endif
INCDIRS += $(BSPDIRS)
ifneq ($(filter lcd,$(MODULES)),)
ifneq ($(words $(filter inc15 inc16,$(LCD_HEADERS))),1)
$(error Select inc15 or inc16 for LCD_HEADERS)
endif
INCDIRS += bsp/lcd/$(LCD_HEADERS)
endif
INCLUDE := $(addprefix -I$(COMMON)/,$(INCDIRS))

# 04 按对象名链接。Linaro 将汇编对象路径写入 ELF，保留原路径。
ifeq ($(STARTUP_STAGE),4)
START_OBJ := start.o
MAIN_OBJ := main.o
else
START_OBJ := obj/start.o
MAIN_OBJ := obj/project/main.o
endif
COMMON_OBJS := $(patsubst $(COMMON)/%.c,obj/%.o,$(STDIO_C) $(BSP_C))
OBJS := $(START_OBJ) $(STDIO_ASM) $(MAIN_OBJ) $(COMMON_OBJS)
