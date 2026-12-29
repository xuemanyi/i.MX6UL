# i.MX6UL 裸机实验 04～20 的 common 目录整合方案

## 1. 使用方式与边界

在 `baremetal/` 下共用一个 `common/`，保留 17 个实验原有目录名、入口和独立构建命令。每个实验的 `main.c` 和 Makefile 直接放在实验根目录。04～20 共用一份 `common/startup/start.S` 和一份 `common/ld/imx6ul.lds`，通过注释标明各实验阶段的增量。下载工具保留原位。此后复制单个实验到其他位置时，需要一起带上同级的 `common/`。

以仓库 `b3ad71b98` 对应的实验文件为基线，按用途和文件原始字节分组。仅统计 `.c`、`.h`、`.S`、`.lds`，共 632 份。方案保留 78 份公共文件和 17 份实验私有文件，合计 95 份，比原来少 537 份。17 个 `main.c` 都不同。共享范围按实验实际需要确定，不能让所有实验都编译 20 的全套驱动。

已整合这两份公共文件，添加中文分阶段注释和编译条件。其余源码及头文件仅移动或去重，保留原始字节、换行符、文件名、API 和初始化顺序。范围不含 00～03、25 和 51 以后的实验。

从 `baremetal/` 运行以下命令。清理仅删除当前配置对应的生成物，旧版多层 obj 子目录中的文件不会参与新链接。切换工具链或通过命令行更改编译选项前应先使用原配置执行 clean。

```bash
make -C 04-led-sdk -j4
make -C 13-uart -j4
make -C 20-pwm-backlight -j4
make -C 20-pwm-backlight clean
```

## 2. 目录布局

以下路径相对于 `baremetal/`。目录名带数字时表示从哪个实验开始使用。花括号表示并列目录。

```text
common/
├── mk/                         公共构建规则
│   ├── toolchain.mk
│   ├── modules.mk
│   └── rules.mk
├── soc/
│   ├── sdk/                     MCIMX6Y2.h、fsl_common.h、fsl_iomuxc.h
│   ├── {cc04,cc05}/             各自的 cc.h
│   ├── basic/                   imx6ul.h
│   └── irq/                     imx6ul.h、core_ca7.h
├── startup/start.S              04～20 共用，按阶段预处理
├── ld/imx6ul.lds                04～20 共用，按阶段预处理
├── bsp/
│   ├── clk/{basic,extended}/
│   ├── gpio/{basic,extended}/
│   ├── delay/{basic,extended}/
│   ├── lcd/                     两个 .c 和 font.h
│   │   └── {inc15,inc16}/       各自的 bsp_lcd.h、bsp_lcdapi.h
│   ├── led/ beep/ key/ int/ exit/ epit-timer/ key-filter/ uart/
│   └── rtc/ i2c/ ap3216c/ spi/ icm20608/ touchscreen/ backlight/
└── stdio/{include,lib}/
04-led-sdk/ … 20-pwm-backlight/  各自保留 main.c 和构建入口
```

除启动和链接文件外，每组取最早使用该版本的实验作为来源，复制前对照其余副本逐字节检查。下表以外的 BSP 子目录沿用原名，放到 `common/bsp/<原模块名>/`。仅 20 使用的 backlight 也归入 BSP，方便以后实验复用，仅 20 选入。14～20 的 stdio 共 17 个文件，整棵目录共享。

| 原文件或模块 | 选择规则 | 依据与约束 |
| --- | --- | --- |
| 04 根目录、05～20 的 imx6ul/ | 三个 SDK 头共用，04 选 cc04，05～20 选 cc05 | 05 的 cc.h 增加 ON、OFF。SDK 中的双引号包含会先查当前目录，sdk/ 内不能留下 cc.h |
| imx6ul/imx6ul.h | 05～08 选 basic，09～20 选 irq，04 不选 | 09 起包含 core_ca7.h |
| start.S、project/start.S | 合为 startup/start.S | 保留基础启动与 IRQ 启动两条路径，复用 SVC 栈设置和跳转 main 的指令 |
| imx6ul.lds | 合为 ld/imx6ul.lds | 以 05～20 为基础，保留 04 专用的输入对象匹配规则 |
| bsp/clk | 05～07 basic，08～20 extended | 08-clk/bsp/clk/bsp_clk.c 引入 imx6u_clkinit |
| bsp/gpio | 07～08 basic，09～20 extended | 09 增加 gpio_intconfig 等中断接口 |
| bsp/delay | 05～11 basic，12～20 extended | 12-high-precision-delay/bsp/delay/bsp_delay.c 使用 GPT1，增加 delay_init、delayus、delayms |
| bsp/lcd | 15 选 inc15，16～20 选 inc16 | 两个头文件各差一空行，仍保留原字节。两个版本都移出 .c 所在目录，避免本地头遮蔽 -I |

不要把 `imxdownload` 当作编译输入。05 与 06～20 的可执行文件内容不同，合并可能影响原下载命令。保留现有工具，排除 `obj/`、`*.elf`、`*.bin`、`*.dis`、`load.imx` 等产物。05～20 的教学文档与对应源码同目录，按实验选用的模块版本归档。04 的实验说明书保留在原处。文档正文中的历史路径对应迁移前布局，当前路径见上表。

### 2.1 单份启动汇编和链接脚本

每个实验 Makefile 显式指定 `STARTUP_STAGE`。04 取 4，05～08 取 5，09～20 取 9。数值代表该启动方式首次出现的实验。未设置或取值非法时预处理应报错。两份文件使用同一个值，中文注释放在对应代码块前，说明来源、适用范围和保留原因。

| 注释示例 | start.S 的处理 | imx6ul.lds 的处理 |
| --- | --- | --- |
| `/* 04 引入，04～20 共用 */` | 共用 _start 标签、SVC 模式与栈顶 0x80200000、跳转 main | 共用起始地址 0x87800000、主要段及 BSS 边界符号 |
| `/* 04 引入，仅 04～08 执行 */` | 在跳转 main 前执行 clear_bss，09～20 原启动代码没有这段循环 | 仅 04 在 .text 最前保留单独两行 start.o、main.o，见下文 |
| `/* 05 新增 */` | 仅 05～08 保留 .note.GNU-stack 声明，04 和 09～20 原文件没有该声明 | 05～20 引入 ENTRY(_start)、KEEP、子段匹配和 BSS 边界对齐，统一模板沿用这些规则 |
| `/* 09 新增，09～20 使用 */` | 异常向量、复位时屏蔽 IRQ、配置 CP15、设置 IRQ/SYS 栈，在 SVC 栈就绪后恢复原有 cpsie i，保留异常处理和 IRQ 分发 | 沿用 05 的规则，无新增链接布局 |

**不能直接让所有实验执行 20 的启动代码。** 以 09～20 为骨架，将向量表和复位前段放在 `#if STARTUP_STAGE == 9` 内，随后共用 SVC 初始化。跳转 main 前按阶段选择 cpsie i 或清 BSS。异常处理部分仅编入 09～20，避免 04～08 引用尚未引入的 `system_irqhandler`（定义见 `09-interrupt/bsp/int/bsp_int.c:51`）。不要为统一入口额外引入空中断处理函数，也不要顺带改变 09～20 的 BSS 初始化行为。

**04 的链接兼容处理。** 原脚本在 .text 内按对象名匹配所有输入段，实测链接 map 中包含 .ARM.attributes、.comment。直接换成 05 的脚本会使 04 的 main 从 0x8780005c 移至 0x8780003c，BSS 边界从 0x87800150 移至 0x878000d0。保留原对象名和链接工作目录，在公共 .text 内按以下顺序放置规则。

```ld
/* 04 专用，保留原镜像布局，要求当前目录下有同名对象。 */
#if STARTUP_STAGE == 4
    start.o
    main.o
#endif
/* 05 新增，公共模板沿用。 */
    KEEP(*(.text._start))
    *(.text)
    *(.text.*)
```

将 `-DSTARTUP_STAGE=$(STARTUP_STAGE)` 传给编译 start.S 的 GCC 和链接脚本预处理命令。大写 .S 由 GCC 自动预处理，.lds 必须显式预处理，不能直接交给 ld。下面是简化的 Make 片段，各实验在自己的目录运行。

```make
STAGE_FLAG := -DSTARTUP_STAGE=$(STARTUP_STAGE)
LDSCRIPT := obj/imx6ul.lds

$(LDSCRIPT): ../common/ld/imx6ul.lds Makefile
	@mkdir -p $(@D)
	$(CC) -E -P -x c $(STAGE_FLAG) $< -o $@
```

公共规则通过 `.DEFAULT_GOAL` 指定默认目标。链接目标依赖生成脚本，用 `-T$(LDSCRIPT)` 和显式对象列表链接。start.o 和脚本均依赖阶段配置，切换配置后重新生成，clean 删除本实验生成的脚本。每个实验的生成物独立，仓库只维护一份脚本源文件。

## 3. 构建清单与实测基线

下表从上一行继承模块，按顺序追加或按注明的位置替换。以原 Makefile 实际展开的输入为准。哈希列为本次原版与临时整合版相同的 SHA-256 前 12 位，便于定位，验收仍用完整文件比较。

| 实验 | 相对上一行的变化 | 输出 | 字节 | SHA-256 前缀 |
| --- | --- | --- | ---: | --- |
| 04-led-sdk | SDK、阶段 4 和 main | ledc.bin | 336 | 1bcb962640ea |
| 05-led-bsp | 切换到阶段 5，加入 clk、led、delay | bsp.bin | 288 | 83d3f6fbd472 |
| 06-beep | 加 beep | bsp.bin | 384 | a606d498ed23 |
| 07-key | 加 gpio、key | bsp.bin | 649 | 7bf48e78d2b2 |
| 08-clk | 换 clk | bsp.bin | 833 | 18439b32a32a |
| 09-interrupt | 切换到阶段 9，换 SoC 头、gpio，加 int、exit | bsp.bin | 1649 | 8149e229cab6 |
| 10-epit-timer | 加 epit-timer | bsp.bin | 1785 | 0b72a9f9037f |
| 11-key-filter | 加 key-filter | bsp.bin | 2209 | a5488b702e89 |
| 12-high-precision-delay | 换 delay | bsp.bin | 2377 | 946d073b0720 |
| 13-uart | key 后改为 exit、int、uart，跳过两个定时和滤波模块 | uart.bin | 3885 | e4ba51fd635b |
| 14-printf | 加 stdio，在 int 和 uart 间恢复 epit-timer、key-filter | uart.bin | 15705 | 378e700599c5 |
| 15-lcd | 加 lcd | lcd.bin | 37949 | f0e08998ba8a |
| 16-rtc | 换 LCD 头，加 rtc | rtc.bin | 39749 | cb3e75348516 |
| 17-i2c | 加 i2c、ap3216c | i2c.bin | 41709 | 3c147f8ee27b |
| 18-spi | 加 spi、icm20608 | spi.bin | 44217 | 57e276f7c13d |
| 19-touch-screen | 加 touchscreen | touch.bin | 46792 | 25fea2819c34 |
| 20-pwm-backlight | 加 backlight | backlight.bin | 46312 | 74438613c314 |

**13-uart 有两个独立问题。** 原 Makefile 第 61、64 行编译前未创建 obj，空目录构建报 `can't create obj/start.o: No such file or directory`。原版基线先创建 obj，迁移版在编译规则中创建目标目录。另一个问题是 Makefile 写成 `bsp/epittimer`、`bsp/keyfilter`，实际目录有连字符，wildcard 结果为空。迁移时明确省略这两个模块。若直接修正拼写，会额外链接两个对象，应作为另一个功能变更评估。

## 4. 两步迁移记录

### 第一步，迁移路径并统一启动与链接

1. 在干净的独立副本生成基线。建立源路径、目标路径和 SHA-256 清单，除第 2.1 节外，同一目标有不同内容时停止合并。保留所有独立版本，特别注意已有 CRLF 文件。
2. 按第 2 节建立 common。按第 2.1 节配置启动阶段和生成脚本。04 增加 `-I../common/soc/cc04 -I../common/soc/sdk`，显式从 `../common/startup/start.S` 生成本地 `start.o`。05～20 从本地 main.c 编译入口，加入 `../common/startup`。原有 VPATH 和对象顺序暂时保留。移出本地旧副本后再测试，避免旧文件遮蔽。
3. 例如 12 的头文件路径依次为 `soc/cc05 soc/sdk soc/irq` 和选定 BSP 目录。编译输入包括本地 main.c、公共 startup（阶段 9）、公共 BSP。BSP 顺序为 `clk/extended led delay/extended beep gpio/extended key int exit epit-timer key-filter`。公共路径都从 `../common/` 起算，BSP 再加 `bsp/`。
4. 14 起将 stdio/include 插在 SoC 和 BSP 头之间，stdio/lib 放在启动目录与 BSP 之间。15 起 LCD 的源文件来自 lcd 根目录，头文件路径另加选定的 inc15 或 inc16。先验证全部镜像，再单独提交路径迁移。

### 第二步，提取公共 Make 规则

每个实验 Makefile 显式声明目标名、工具链配置、启动阶段和有序模块列表。用 `include ../common/mk/...` 引入规则。避免根据目录编号自动推导依赖，以免改名或插入新实验后改变构建。04 同样复用公共规则，保留 NAME 和根目录的 main.c。

| 文件 | 职责 |
| --- | --- |
| toolchain.mk | 04～12 保留 PATH 中的 arm-linux-gnueabihf- 和 -ffreestanding。13～20 保留原 Linaro 4.9.4、-fno-builtin 和末尾的 -lgcc。仅 14～20 使用原有 -marm -march=armv7-a。保留命令行覆盖能力 |
| modules.mk | 根据显式清单生成有序的源文件和 -I 参数。一个模块只允许选一个版本，缺失路径立即报错。禁止递归扫描整个 common |
| rules.mk | 先列 .S，再列 .c，保持组内顺序，14 起前几个对象为 start.o、lib1funcs.o、main.o。保留原默认目标、04 的 NAME、其他实验的 TARGET、clean 及产物路径 |

05～20 的中间文件统一放在单层 `obj/` 下。每个对象显式依赖选定的源文件，例如 `obj/bsp_clk.o` 对应 `../common/bsp/clk/basic/bsp_clk.c` 或 `../common/bsp/clk/extended/bsp_clk.c`。同一实验中出现重复对象名时，Make 在编译前报错。编译前执行 `mkdir -p $(@D)`，禁止在 common 中写入对象。用 `-MMD -MP` 和 `-include` 跟踪头文件，规则及实验配置变化触发重编，链接脚本变化触发重链。链接命令显式传对象列表，避免把脚本通过 `$^` 再传一次。clean 只处理本实验生成物。汇编对象保留原路径（05 起的 `obj/start.o` 和 14 起的 `obj/lib1funcs.o`），因为 Linaro 会把路径记录到 ELF 的 .strtab。

## 5. 验证与回退

**目录简化复测**以 `a85014930` 为对照，移动 16 个 main.c 和 27 份教学文档后，在干净副本中构建 17 个实验。每个实验只生成一层 obj 目录，51 对 BIN、ELF、DIS 文件逐字节一致，`make -q` 和 `make clean` 检查通过。

**公共目录整合实测**在独立的干净副本中，以 `b3ad71b98` 为基线，分别对目录迁移和提取公共构建规则后的版本执行 `make -j4`。04～12 使用系统 ARM GCC 13，13～20 使用 Linaro 4.9.4。原版 13 预建 obj，整合版所有实验均自动建目录。

- 17 个实验全部构建成功。最终版与原版的 BIN、ELF、DIS 共 51 对文件逐字节一致。另核对了 ELF 头、段表、入口、main、BSS 边界及存在时的 system_irqhandler。
- 按迁移清单核对 SHA-256，除统一的启动和链接文件外，所有 C 源码、头文件和汇编内容不变。
- 17 个实验重复执行 `make -q` 均无需重建。并行构建 13 和 14 时各自的 uart.bin 与基线一致。单独清理 13 未影响 14 和 common。所有实验 clean 后均无本次生成的对象、依赖、链接脚本和镜像残留。
- 在副本中更新 bsp_uart.h 时间戳，13 和 14 重编 UART 并重链。更新公共链接脚本后 13 仅重新生成脚本并链接、导出产物。修改 14 的 Makefile 时间戳后重新编译了启动和标准库汇编。04 的 NAME 和 13 的 TARGET 覆盖测试通过。
- 非法启动阶段、缺失模块、重复选择两个 clk 版本和 IRQ 阶段缺少 int 的测试均按预期拒绝构建。
- 保留原版的 GNU-stack 与 RWX LOAD 段链接警告，未增加新的链接警告。未下载到开发板，未验证硬件和时序。

**复现镜像比较**可在两个无历史产物的独立副本中执行以下命令。OLD 和 NEW 分别指向迁移前后的 baremetal 绝对路径。只在测试副本中创建 obj。

```bash
set -eu
: "${OLD:?}" "${NEW:?}"
mkdir -p "$OLD/13-uart/obj"
count=0
for path in "$OLD"/0[4-9]-* "$OLD"/1[0-9]-* "$OLD"/20-*; do
    test -d "$path" || continue
    count=$((count + 1))
    d=${path##*/}
    make -C "$path" -j4
    make -C "$NEW/$d" -j4
    set -- "$path"/*.bin
    test "$#" -eq 1 && test -s "$1" || exit 1
    for file in "$path"/*.bin "$path"/*.elf "$path"/*.dis; do
        cmp "$file" "$NEW/$d/${file##*/}"
    done
done
test "$count" -eq 17
```

复核时可另查 `make -Bn` 的编译参数和对象顺序，用 `arm-linux-gnueabihf-readelf -h -S` 和 `arm-linux-gnueabihf-nm -n` 核对入口、段地址、_start、main 和 BSS 边界。并发构建 13 和 14，确认两个 uart.bin 互不覆盖。修改测试副本中公共头的时间戳检查依赖重编，单独 clean 后确认相邻实验和 common 未变。后续上板可按 LED、IRQ、GPT、UART、LCD、触摸和背光抽测。

若 bin 不一致，先检查头文件实际命中路径、工具链及链接顺序，暂停下一步。两步独立提交，公共规则出现问题时只回退第二步即可保留已验证的共享目录。
