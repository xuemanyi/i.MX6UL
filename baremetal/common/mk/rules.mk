COMMON := ../common
include $(COMMON)/mk/toolchain.mk
include $(COMMON)/mk/modules.mk

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.PHONY: all clean

CONFIG := $(MAKEFILE_LIST)
STAGE_FLAG := -DSTARTUP_STAGE=$(STARTUP_STAGE)
LDSCRIPT := obj/imx6ul.lds
DEPS := $(OBJS:.o=.d)

all: $(TARGET).bin

$(TARGET).bin: $(TARGET).elf | $(TARGET).dis
	$(OBJCOPY) -O binary -S $< $@

$(TARGET).dis: $(TARGET).elf
	$(OBJDUMP) -D -m arm $< > $@

$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(LD) -T$(LDSCRIPT) -o $@ $(OBJS) $(LIBPATH)

# .lds 和 start.S 必须选择同一阶段，生成的脚本只写入本实验。
$(LDSCRIPT): $(COMMON)/ld/imx6ul.lds $(CONFIG)
	@mkdir -p $(@D)
	$(CC) -E -P -x c $(STAGE_FLAG) $< -o $@

$(START_OBJ): $(COMMON)/startup/start.S
$(START_OBJ): private ASM_FLAGS := $(STAGE_FLAG)
$(MAIN_OBJ): main.c
ifneq ($(STDIO_ASM),)
$(STDIO_ASM): $(COMMON)/stdio/lib/lib1funcs.S
endif

# 对象集中在一层 obj 中，依赖仍指向选定版本的完整源码路径。
$(foreach src,$(COMMON_C),$(eval obj/$(notdir $(src:.c=.o)): $(src)))

# 单独追加配置依赖，使编译规则的 $< 始终指向前面声明的源文件。
$(OBJS): $(CONFIG)
$(OBJS):
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(ARCH_FLAGS) $(INCLUDE) $(ASM_FLAGS) -MMD -MP -c -o $@ $<

clean:
	$(RM) $(filter-out obj/%,$(OBJS) $(DEPS)) ./*.elf ./*.dis $(TARGET).bin load.imx
	@if test -d obj && ! test -L obj; then \
		$(RM) obj/*.o obj/*.d $(LDSCRIPT) && rmdir --ignore-fail-on-non-empty obj; \
	fi

-include $(DEPS)
