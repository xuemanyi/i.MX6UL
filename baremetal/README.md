# i.MX6UL / i.MX6ULL 裸机实验

本目录包含面向 ALPHA 开发板的裸机学习工程，覆盖启动镜像、LED、GPIO、时钟、中断、定时器、串口、显示和传感器等内容。板端实验直接运行在 Cortex-A7 上，不依赖 Linux 内核；下载工具则运行在宿主 Linux 上。

原有的三组相似子目录，分别用于保留早期实现、提供标准化整理版本，以及展示不依赖 SDK 和运行时库的直接寄存器实现。它们按相同实验主题编号，并不是三套面向不同芯片或不同操作系统的工程。

新增的 `25–45` 是按当前重构方案独立实现的第四组，公共源码位于 [24-common](24-common/README.md)，硬件驱动自行实现且允许标准库，具体实验索引、构建和验证见该公共说明。

## 为什么保留三组类似目录

| 目录范围 | 定位 | 主要特点 |
| --- | --- | --- |
| `00_download`、`01–20` | 早期学习与参考版本 | 保留早期源码布局，部分目录附有函数讲解、设计文档及历史构建产物 |
| `50–70` | 对应实验的标准化整理版 | 沿用原实验主题和大部分 BSP 组织，整理注释、格式与 Makefile，部分程序另有实现调整 |
| `100–120` | 直接寄存器重写版 | 自行维护最小寄存器定义、启动和外设代码，不依赖 NXP SDK、CMSIS、原移植 stdio、libc 或 libgcc |
| `100-120-common` | 第三组的公共源码与验证入口 | 供各实验直接编译所需模块，集中维护构建规则、寄存器定义及宿主测试，不是额外的实验编号 |

对应关系是：早期实验编号加 `50` 得到整理版编号，加 `100` 得到重写版编号。例如 `17-i2c → 67-i2c → 117-i2c`；下载工具对应 `00_download → 50-download → 100-download`。

### 第一组：保留早期学习材料

`01–04` 展示 LED 控制从汇编、C 地址宏、寄存器结构体到 SDK 头文件的不同写法。`05` 开始使用 `project/`、`bsp/`、`imx6ul/` 等目录组织代码，后续实验逐步加入更多外设。

例如，`02-led-c` 附有 LED 和多模式控制设计文档，`05-led-bsp` 附有 BSP 函数及链接脚本说明，`00_download` 附有工具分析文档。部分目录已有 `.o`、`.elf`、`.bin`、`.dis`、`load.imx` 或下载工具文件，这些是已有产物，不能据此认定当前源码已经在本次环境编译或上板通过。

### 第二组：保留实验主线，整理工程写法

Git 提交 `15c9d6a4b` 的说明为 `refactor: add standardized bare-metal examples 50 through 70`，可确认这一组以标准化实验工程为目标。源码对比也能看到：`17-i2c` 与 `67-i2c` 的主流程一致，主要调整换行和注释；`16-rtc` 与 `66-rtc` 的日期转换实现保留了相同主线。

但这一组不能简单理解成第一组的逐字复制或仅修改编号。例如，`00_download/imxdownload.c` 使用 `system()` 调用 shell 和 `sudo dd`；`50-download/imxdownload.c` 改用文件描述符读写，处理短写、`EINTR` 和 `fsync()`，要求调用者自行具备目标写权限。两者的实现已有实质差异。

整理版仍保留原来的依赖路线：`54-led-sdk/main.c` 使用 `MCIMX6Y2.h`、`fsl_iomuxc.h` 和 `IOMUXC_SetPinMux()`；后续 BSP 工程继续携带相关设备头文件；`64-printf` 编译 `stdio/lib` 源码并链接 `-lgcc`。因此，标准化整理不等于去除厂商头文件或运行时支持。

### 第三组：同一主题，独立重写实现

`100–120` 的既有[公共说明](100-120-common/README.md)明确记录了其与 `50–70` 的对应关系和无库实现边界。源码中，各实验通过 Makefile 包含 `../100-120-common/lab.mk`；公共头文件 `include/registers.h` 只定义所需 MMIO 地址、偏移和基本类型。公共源码直接参与编译，不构建或链接 `.a/.so` 库。

这组并不保证与旧版逐项行为相同，主要差异包括：

- `104-led-register` 对应 `54-led-sdk`，以自写引脚配置替代 SDK，所以目录名称改为 `register`。
- `102-led-c` 保留直接寄存器 LED 闪烁主线，没有照搬 `52-led-c` 的全部多模式实现。
- 时钟初始化采用 ARM 528 MHz 配置；按键 IRQ 与消抖采用新的实现约束，不能直接套用旧版时序结论。
- `114-printf` 使用有限格式化和整行整数解析，不是完整标准 `printf/scanf`；`118-spi` 使用整数定点处理数据。
- LCD 使用自绘固定字模；启动、总线错误处理、触摸读取和 PWM 管理也由本组源码实现。
- `100-download` 使用 Linux x86-64 系统调用，不链接 libc；镜像生成和显式 `--write` 下载分开。

这里的“无库”指程序不依赖上述 SDK 和运行时库，仍需要编译器、binutils、make 和宿主操作系统。具体实现选择、板级前提与限制见公共说明和各实验 README。

三组目录的保留价值在于：可以沿同一主题对照学习早期写法、整理后的 BSP 工程，以及最小依赖的寄存器实现。编号关系不代表它们需要同时构建，也不代表可以混用启动文件、头文件或 BSP 接口。现有记录能确认整理版和重写版的定位；最初决定长期保留三组目录的完整历史动机尚未从源码记录确认。

## 子目录与实验对应表

下表列出原有三组的 64 个直接子目录：21 个主题各有三份目录，另有一个公共目录。新增 `24-common` 与 `25–45` 共 22 个目录在 [新组索引](24-common/README.md) 中单独列出。表中第三组链接指向各实验的详细说明；各组的具体行为以各自源码为准。

| 早期版本 | 整理版本 | 直接寄存器版本 | 实验内容 |
| --- | --- | --- | --- |
| [00_download](00_download/) | [50-download](50-download/) | [100-download](100-download/README.md) | 宿主工具：给 BIN 添加 IVT/DCD 启动信息并下载到介质 |
| [01-led-s](01-led-s/) | [51-led-s](51-led-s/) | [101-led-s](101-led-s/README.md) | 汇编访问时钟、IOMUX 和 GPIO，控制 LED |
| [02-led-c](02-led-c/) | [52-led-c](52-led-c/) | [102-led-c](102-led-c/README.md) | 汇编启动后进入 C，通过寄存器地址宏控制 LED |
| [03-led-stm32](03-led-stm32/) | [53-led-stm32](53-led-stm32/) | [103-led-stm32](103-led-stm32/README.md) | 使用类似 STM32 的寄存器结构体写法；目标仍是 i.MX6UL/ULL |
| [04-led-sdk](04-led-sdk/) | [54-led-sdk](54-led-sdk/) | [104-led-register](104-led-register/README.md) | 前两组使用 SDK 设备定义和引脚接口，第三组使用自写寄存器封装 |
| [05-led-bsp](05-led-bsp/) | [55-led-bsp](55-led-bsp/) | [105-led-bsp](105-led-bsp/README.md) | 将 LED、时钟和延时组织为板级接口 |
| [06-beep](06-beep/) | [56-beep](56-beep/) | [106-beep](106-beep/README.md) | GPIO 控制蜂鸣器 |
| [07-key](07-key/) | [57-key](57-key/) | [107-key](107-key/README.md) | 按键输入、轮询与消抖 |
| [08-clk](08-clk/) | [58-clk](58-clk/) | [108-clk](108-clk/README.md) | 系统时钟树和分频配置 |
| [09-interrupt](09-interrupt/) | [59-interrupt](59-interrupt/) | [109-interrupt](109-interrupt/README.md) | 异常向量、GIC 和 GPIO 按键中断 |
| [10-epit-timer](10-epit-timer/) | [60-epit-timer](60-epit-timer/) | [110-epit-timer](110-epit-timer/README.md) | EPIT 定时器与周期中断 |
| [11-key-filter](11-key-filter/) | [61-key-filter](61-key-filter/) | [111-key-filter](111-key-filter/README.md) | 用定时器配合按键中断消抖 |
| [12-high-precision-delay](12-high-precision-delay/) | [62-high-precision-delay](62-high-precision-delay/) | [112-high-precision-delay](112-high-precision-delay/README.md) | GPT 计数器与微秒级延时 |
| [13-uart](13-uart/) | [63-uart](63-uart/) | [113-uart](113-uart/README.md) | UART 初始化、字符收发与回显 |
| [14-printf](14-printf/) | [64-printf](64-printf/) | [114-printf](114-printf/README.md) | 串口格式化输出与整数输入 |
| [15-lcd](15-lcd/) | [65-lcd](65-lcd/) | [115-lcd](115-lcd/README.md) | LCDIF、帧缓冲、颜色和文本显示 |
| [16-rtc](16-rtc/) | [66-rtc](66-rtc/) | [116-rtc](116-rtc/README.md) | SNVS RTC、日期设置和时间转换 |
| [17-i2c](17-i2c/) | [67-i2c](67-i2c/) | [117-i2c](117-i2c/README.md) | I2C 与 AP3216C 红外、接近、环境光传感器 |
| [18-spi](18-spi/) | [68-spi](68-spi/) | [118-spi](118-spi/README.md) | ECSPI 与 ICM20608 加速度、陀螺仪和温度读取 |
| [19-touch-screen](19-touch-screen/) | [69-touch-screen](69-touch-screen/) | [119-touch-screen](119-touch-screen/README.md) | GT9147/GT9xx、FT5xx6 电容触摸屏 |
| [20-pwm-backlight](20-pwm-backlight/) | [70-pwm-backlight](70-pwm-backlight/) | [120-pwm-backlight](120-pwm-backlight/README.md) | PWM 背光亮度控制 |

[100-120-common](100-120-common/README.md) 是第三组必需的配套目录，不能只复制单个 `100–120` 实验后删除公共目录。

## 常见文件布局

前两组从简单工程逐步演进为 BSP 工程，常见文件如下，并非每个实验都包含所有目录：

| 文件或目录 | 作用 |
| --- | --- |
| `main.c` 或 `project/main.c` | 外设初始化顺序和实验主循环 |
| `led.s`、`start.s`、`project/start.S` | 汇编入口、运行环境准备，后续实验还包含异常入口 |
| `imx6ul.lds` | 链接地址和段布局 |
| `bsp/` | 时钟、GPIO、定时器和具体外设实现；后续实验常携带前面实验的模块 |
| `imx6ul/` | SoC 寄存器、引脚和相关体系结构头文件 |
| `stdio/` | 后期实验使用的移植格式化、字符串等源码 |
| `Makefile` | 编译、链接和清理规则 |

第三组通常只在实验目录保留 `main.c`、Makefile 和 README；`101-led-s` 使用 `led.S`，`100-download` 有独立宿主入口。公共目录提供启动、链接、板级和外设模块，各实验用 `MODULES` 选择直接编译的源码，产物集中在各自的 `build/`。

## 构建与使用入口

以下命令均从 `baremetal/` 执行。板端实验需要 ARM 交叉工具链；下载工具使用宿主工具链。源码默认面向原 ALPHA 板引脚、DDR 和外设配置，移植到其他板卡前需要核对这些条件。

### 第一、二组

构建规则不完全统一，应先阅读目标实验的 Makefile。第二组多个 Makefile 直接使用 `CC`、`AS`、`LD`、`OBJCOPY` 和 `OBJDUMP`，仅设置 `CROSS_COMPILE` 不足以保证它们选择正确工具。可以使用项目已有环境脚本，例如：

```sh
source ../tools/envsetup.sh
make -C 55-led-bsp
```

环境脚本从 `../configs/imx6ul.env` 读取工具链配置。`50-download` 使用独立的 `HOSTCC`：

```sh
make -C 50-download HOSTCC=cc
```

注意 `50-download` 的命令行是 `<source_bin> <sd_device>`，生成 `load.imx` 后会直接写入指定目标；它不采用 `100-download` 的“先生成、再显式写入”接口。使用前必须确认目标介质及写权限。本文编写过程中未执行任何设备写入。

### 第三组

构建全部 21 个工程，或只构建一个板端实验：

```sh
make -C 100-120-common CROSS_COMPILE=arm-linux-gnueabihf-
make -C 117-i2c CROSS_COMPILE=arm-linux-gnueabihf-
```

只生成启动镜像的例子：

```sh
make -C 100-download
100-download/build/imxdownload 117-i2c/build/i2c.bin 117-i2c/build/i2c.imx
```

镜像输出文件必须不存在。实际 SD 下载的参数、偏移、设备选择及覆盖范围见 [100-download/README.md](100-download/README.md)。不要将不同工具的命令行参数相互套用。

第三组的宿主验证入口为：

```sh
python3 100-120-common/tests/verify.py
```

脚本用于构建与检查镜像、依赖和纯逻辑行为，不能证明目标板时钟、中断、电气或外设时序正确。[公共说明](100-120-common/README.md)记录了此前的宿主验证及未覆盖项；本 README 本次仅核对目录、源码、构建规则和既有记录，未重新执行构建、验证脚本或上板测试。

## 如何选择阅读版本

- 查看早期实现和已有设计讲解：从 `01–20` 开始，并结合 `00_download` 理解启动镜像。
- 沿用传统 BSP、SDK 设备头文件和移植 stdio 学习外设：查看对应的 `51–70`，下载工具为 `50-download`。
- 研究最小寄存器定义、启动、中断和无运行时库实现：查看 `101–120`，同时阅读 `100-120-common`；宿主镜像工具为 `100-download`。
- 对照实现：按同一行的三个目录比较，重点看入口、寄存器定义、启动代码、时钟来源和错误路径，不能仅凭编号认定行为完全一致。
