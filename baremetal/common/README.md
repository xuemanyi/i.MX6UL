# i.MX6UL 裸机实验公共目录

`common/` 为 04～20 号实验提供共享源码和构建规则。各实验将 `main.c` 和 Makefile 直接放在实验根目录，通过 `include ../common/mk/rules.mk` 引入公共规则。单独复制实验时，请将 `common/` 一起复制到实验目录的同级位置。

| 路径 | 用途 |
| --- | --- |
| `soc/` | 芯片寄存器定义、SDK 头文件和 Cortex-A7 内核接口 |
| `startup/start.S` | 设置栈、进入 `main`，按阶段选择 BSS 清零或 IRQ 启动流程 |
| `ld/imx6ul.lds` | 定义镜像起始地址、段布局和 BSS 边界 |
| `bsp/` | 时钟、GPIO、定时器、串口、LCD 等板级驱动 |
| `stdio/` | 裸机环境下的格式化输出、字符串处理等函数 |
| `mk/` | 配置交叉工具链、选择模块并执行编译和链接 |

05～20 的教学文档与对应源码放在同一目录。例如 LED 文档位于 [bsp/led/](bsp/led/)，启动和链接文档分别见 [start.S.md](startup/start.S.md) 和 [imx6ul.lds.md](ld/imx6ul.lds.md)。

## 构建示例

在 `baremetal/` 下执行以下命令。构建产物保存在对应实验目录中。05～20 的对象和依赖文件集中在一层 `obj/` 下，04 的 `start.o`、`main.o` 仍在实验根目录。

```bash
make -C 05-led-bsp -j4
make -C 05-led-bsp clean
```

`make clean` 会清除当前实验根目录下的 `*.elf`、`*.dis` 和 `load.imx`，包括旧目标名留下的文件。需要保留的文件请先移出实验目录。
清理时会删除 `obj/` 下的 `*.o`、`*.d` 和生成的 `imx6ul.lds`，随后移除空的 `obj/`。若目录中还有其他文件，则保留目录和这些文件。

04～12 使用 PATH 中的 `arm-linux-gnueabihf-` 工具链。13～20 默认使用 Linaro GCC 4.9.4，安装路径见 [toolchain.mk](mk/toolchain.mk)。

## 实验配置

在各实验的 Makefile 中，`MODULES` 按链接顺序列出相对于 [common/bsp/](bsp/) 的模块目录。实验目录下无需创建 `bsp/`。例如 [05-led-bsp](../05-led-bsp/Makefile) 选择 `clk/basic led delay/basic`，其中延时驱动来自 [common/bsp/delay/basic/](bsp/delay/basic/)。12～20 使用 [delay/extended/](bsp/delay/extended/)。

`STARTUP_STAGE` 同时控制启动汇编和链接脚本。04 取 `4`，05～08 取 `5`，09～20 取 `9`。阶段 `9` 需要在 `MODULES` 中加入 `int`，由它提供 IRQ 分发函数 `system_irqhandler`。

更多细节见[目录整合方案与验证记录](../docs/question_001_baremetal_common.md)。
