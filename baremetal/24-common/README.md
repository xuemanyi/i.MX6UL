# 24-common：25–45 实验的公共实现

本组包含21个工程：一个Linux宿主镜像工具和20个Cortex-A7裸机实验。硬件功能独立编写，不使用NXP SDK、厂商HAL、CMSIS任何组件、Arm启动模板或其内联/宏实现。标准头文件和适用的标准库、libgcc/compiler-rt允许使用。

当前环境只有已验证的 `arm-linux-gnueabihf-gcc`，没有找到可用的裸机C库工具链。因此板端使用标准 `stdint.h/stddef.h/stdbool.h/stdarg.h`，格式化与所需内存操作使用本组有限实现；`-nostdlib`是当前实现选择，不是重新禁止标准库。没有把Linux libc用于裸机。宿主工具和测试正常使用CRT/libc，测试调度使用Python标准库。以后接入裸机标准库时须核对ABI、初始化、串口/堆/锁等底层需求，不导入厂商BSP。

## 实验索引

| 目录 | 主要内容 |
| --- | --- |
| [25-download](../25-download/README.md) | 正常宿主程序入口，IVT/DCD镜像生成与显式写入 |
| [26-led-s](../26-led-s/README.md) | 纯汇编LED |
| [27-led-c](../27-led-c/README.md) | C地址宏，快闪/慢闪/软件PWM呼吸灯 |
| [28-led-stm32](../28-led-stm32/README.md) | 自定义寄存器结构体，仍面向i.MX |
| [29-led-register](../29-led-register/README.md) | 自写IOMUX/PAD/GPIO接口 |
| [30-led-bsp](../30-led-bsp/README.md) | 板级LED封装 |
| [31-beep](../31-beep/README.md) | 蜂鸣器 |
| [32-key](../32-key/README.md) | 轮询消抖 |
| [33-clk](../33-clk/README.md) | 时钟前提与ARM PLL切换 |
| [34-interrupt](../34-interrupt/README.md) | GPIO/GIC中断与主循环消抖 |
| [35-epit-timer](../35-epit-timer/README.md) | EPIT周期中断 |
| [36-key-filter](../36-key-filter/README.md) | GPIO IRQ + EPIT消抖 |
| [37-high-precision-delay](../37-high-precision-delay/README.md) | GPT微秒计数和回绕 |
| [38-uart](../38-uart/README.md) | UART1回显 |
| [39-printf](../39-printf/README.md) | 有界格式化、整行解析、溢出检查 |
| [40-lcd](../40-lcd/README.md) | LCDIF、自绘字模与图形 |
| [41-rtc](../41-rtc/README.md) | SNVS RTC与公历 |
| [42-i2c](../42-i2c/README.md) | I2C1/AP3216C |
| [43-spi](../43-spi/README.md) | ECSPI3/ICM20608 |
| [44-touch-screen](../44-touch-screen/README.md) | GT9xx/FT5xx6 |
| [45-pwm-backlight](../45-pwm-backlight/README.md) | PWM1背光/FIFO IRQ |

编号是早期实验编号加25；模块边界和依赖策略见[重构方案](../refactor_25_45_plan.md)。原有实验均未被替换。

## 模块布局与依赖

| 路径 | 职责 |
| --- | --- |
| `include/` | 各模块契约、状态、标准类型和自写MMIO接口 |
| `arch/arm/start.S`、`linker.ld` | 自写启动、IRQ入口、异常停止与内存布局 |
| `soc/imx6ul/` | 最小寄存器定义配套的时钟、GPIO、GIC实现 |
| `board/alpha/` | 引脚及电平、面板表、DDR/IVT/DCD数据 |
| `drivers/` | GPT、EPIT、UART、SNVS、I2C、ECSPI、LCDIF、PWM控制器 |
| `devices/` | AP3216C、ICM20608和两类触摸协议 |
| `core/` | 消抖、有限格式化、整数解析、公历、数据解析与图形 |
| `runtime/memory.c` | 当前无裸机libc配置实际所需的memcpy/memset |
| `tests/` | 宿主真实断言、MMIO模型、设备错误注入、镜像测试和来源审计 |

应用 → 板级/设备 → 控制器 → MMIO。纯逻辑不接触MMIO；板级配置与驱动分开。宿主不编译ARM硬件模块。本组没有自写宿主 `_start` 或系统ABI副本，也没有空的待实现驱动。

每个实验Makefile用 `MODULES` 声明入口依赖，`build.mk` 展开并校验传递依赖。只编译选定模块，按源相对路径放入各实验 `build/common/`，避免同名对象和并行构建冲突。链接按函数回收未使用部分；编译模块不等于初始化所有外设，没有隐藏的全外设 `board_init()`。

## 构建、验证和清理

从本目录执行：

```sh
make CROSS_COMPILE=arm-linux-gnueabihf- HOSTCC=cc
make check CROSS_COMPILE=arm-linux-gnueabihf- HOSTCC=cc
make test HOSTCC=cc
```

`all` 构建21个工程，`check`额外执行来源/链接/ELF审计，`test`只运行宿主测试与临时文件镜像测试，不要求开发板。显式前缀可避免继承shell中其他架构的 `CROSS_COMPILE`。改变工具链、CFLAGS或27的LED_MODE前先清理；Makefile/build.mk/头文件修改有依赖跟踪。

板端启用C11、Cortex-A7 ARM状态、soft-float和警告即错误；关闭FPU/NEON，采用自写启动和链接脚本，不调用操作系统。ELF/BIN/DIS、map、头文件依赖和编译器实际链接参数跟踪保留在各实验 `build/`。宿主使用独立HOSTCC。

`check`允许标准头文件和宿主标准库动态依赖，拒绝NXP/CMSIS支持文件与跨实验源码；检查ARM未解析符号、入口、段权限、映像和栈范围，并核对 `.d`、map及链接跟踪。自动检查不能独自证明任意改名源码的来源，仍需代码审查。

```sh
make clean
```

清理只删除本组各 `build/`。构建产物由各目录 `.gitignore` 排除，清理不会停止开发板程序。

## 启动与板级前提

只支持原ALPHA i.MX6UL/ULL板，Boot ROM + 对应DCD已初始化DDR，Secure SVC/Group0 IRQ入口且D-cache关闭。启动遇到其他CPU模式或开启D-cache时直接停止；不尝试清理未知固件缓存，不支持从运行Linux直接跳转。

| 区域或时钟 | 本组约定 |
| --- | --- |
| 入口、代码、数据、BSS和栈 | `0x87800000..0x87a00000` |
| IRQ/SVC栈 | 各16KiB，8字节对齐，由链接器检查 |
| 帧缓冲 | `0x89000000`，预留 `1366*800*4` 字节 |
| 目标时钟 | ARM 528MHz，AHB/IPG 132/66MHz，PERCLK 24MHz |
| GPT/EPIT | 24分频，1MHz计数 |
| UART1 | 80MHz根时钟，115200-8N1 |
| I2C1/2 | 24MHz/640，37.5kHz |
| ECSPI3 | 60MHz/10/8，750kHz mode0 |
| PWM1 | IPG 66MHz/66，1000tick，1kHz |

时钟代码检查ROM提供的PLL2/PLL3/PFD和AHB分频前提，只改变ARM PLL及必要根时钟，不改DDR依赖的PLL2/PFD。早期26–31不设置完整时钟树，只做必要门控与粗延时。代码按使用范围打开门控，未打开全部时钟。门控位置也与本地Linux 6.1.164时钟驱动的寄存器数据交叉核对；没有导入其实现。

IVT/DCD和面板时序属于原板硬件配置数据，出处在对应数据文件中；不能认定适用于其他DDR、供电或面板。**上述频率是代码配置目标，尚非仪器实测结果。**

## 上下文、错误与生命周期

状态在 `base.h` 中区分INVALID、TIMEOUT、NACK、ARBITRATION、DEVICE、OVERFLOW、IO_ERROR和NO_DATA。数据解码及设备读取仅在全部成功后提交结果；底层总线缓冲可能部分更新，失败不得消费。

单核、无IRQ嵌套。GIC初始化和注册要求全局IRQ关闭；注册与使能分开，IRQ处理只清源、计数、屏蔽或填FIFO，主循环负责总线、消抖、打印和绘图。共享读改写使用保存/恢复IRQ状态的临界区，`volatile`不替代同步。W1C只写本源掩码；清源与EOI之间执行DSB，伪中断不写EOI。没有启用FPU，因此IRQ不保存浮点上下文。

硬件等待在GPT启动前有次数上限，GPT之后使用无符号时间差并保留次数兜底。一次区间小于2^31微秒；GPT停摆时只能保证有限轮询，不能保证物理超时精度。UART用户输入可无限等候，超长行丢弃到行尾；CR/LF和退格单独处理。

驱动返回错误，不直接永久循环。演示层登记成功初始化资源的清理函数，错误停止时关闭IRQ并清理活动源/总线/LCD/PWM，关闭已初始化蜂鸣器，LED常亮并尝试输出英文错误。UART/GPT未就绪时错误输出可能不可用。32–45支持UART q退出（39是一行q）；26–31以复位或断电停止。异常向量直接停止，未提供异常转储或完整故障恢复。

## 行为边界与验证限制

39使用本组有限格式，非完整printf/scanf；40使用自绘3x5字模放大为6x10，不复制原字体；41每次启动重设示例日期；43七路定点值依次对应AX/AY/AZ/T/GX/GY/GZ；44只探测出厂触摸配置，不烧写Flash，无新数据不修改输出，坏帧清ready后报错。图形矩形/文字裁剪，直线要求端点在画布内，拒绝越界端点。

详细结果与可复现用例见[验证报告](docs/verification.md)。宿主测试使用UBSan和固定边界断言，MMIO模型只验证所建模的顺序与异常路径，不能验证真实寄存器、电气、传感器一致快照、LCD/PWM波形或Boot ROM启动。本次没有执行真实设备写入和上板实验。
