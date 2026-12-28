# 57-printf 裸机串口格式化输出

在 UART1 输入两个十进制整数，输入时同步显示，回车后打印算式。基于
[14-printf 的主循环](../14-printf/project/main.c) 和 56-uart 的寄存器驱动重构。
工程独立构建，无厂商 SDK、glibc、libgcc 或其他实验目录的链接依赖。

## 构建与板端验收

在本目录使用 GNU Make 和 arm-linux-gnueabihf GCC、Binutils。

```sh
make
make uart-ul.bin
make test
```

| 芯片 | 使用镜像 | 说明 |
| --- | --- | --- |
| i.MX6ULL | `printf.bin` | 默认，沿用前几个 UART 实验的 SNVS 引脚布局 |
| i.MX6UL | `printf-ul.bin` | 使用主 IOMUXC 中的 TAMPER1，适合 QEMU 的 UL 机型 |

1. 选择对应芯片的镜像。BIN 是裸二进制，不含启动头。若使用调试器，
   前级应已初始化 DDR、关闭 MMU 和数据缓存。将镜像装载到 `0x87800000`，
   从该地址以 ARM 特权态启动。SVC 栈顶为 `0x80200000`，向下增长。
2. UART1 设为 **115200 8N1、无硬件流控、关闭本地回显**，使用普通串口终端。
   56 的 terminal.py 校验固定的回显协议，不能用于本例的算式提示。
3. 依次输入下表内容并按回车。每轮结束都应重新出现输入提示。
   可用 BS 或 DEL 删除一个字节，CR、LF 和 CRLF 均可提交。

```text
Input two integers separated by space:12 30
12 + 30 = 42

Input two integers separated by space:
```

| 验收输入 | 预期输出 |
| --- | --- |
| `12 30` | `12 + 30 = 42` |
| `-7 +2` | `-7 + 2 = -5` |
| `1`、`1 2 3`、`2147483648 0` | `Invalid input.` |
| `2147483647 1` | `Sum overflow.` |
| `-2147483648 0` | `-2147483648 + 0 = -2147483648` |
| 超过 1023 字节再回车 | `Line too long.` |
| 错误后再输入 `5 6` | `5 + 6 = 11` |

GPIO1_IO03 的 LED 初始亮，第一次成功后仍亮，第二次成功后灭，此后交替。
错误行不改变 LED。GPIO5_IO01 的蜂鸣器默认关闭。复位板卡结束实验。
板级代码调整 UART 共用时钟至 24 MHz，其他 UART 应保持空闲。
收发使用阻塞轮询，等待下一条提示再输入，连续高速粘贴可能丢字节。

## 从旧版迁移的取舍

- [start.s](start.s) 和 [imx6ul.lds](imx6ul.lds) 设置入口、栈和段布局。
  不使用中断或堆，链接脚本拒绝非空 BSS。新增的行缓冲在栈上占 1024 字节，
  栈还要容纳调用帧。板级资源、寄存器访问、UART 收发分别在
  [board.c](board.c)、[mmio.h](mmio.h)、[uart.c](uart.c) 中。
- [printf.c](printf.c) 用编译器的 `stdarg.h` 遍历参数，直接向 UART 输出。
  `uart_printf` 支持 `%d`、`%u`、`%x`、`%c`、`%s` 和 `%%`。
  例如 `uart_printf("%d + %d = %d\r\n", a, b, sum)`。
  整数使用 10 字节局部数组逆序取位，负数用无符号减法取得绝对值。
  不使用旧版无长度限制的 `vsprintf` 全局缓冲。未实现浮点、宽度、精度、
  长度修饰符或完整 libc 兼容接口，未知格式返回 -1，已发出的前缀无法撤回。
- [input.c](input.c) 的 `read_pair` 专门取代原例的 `scanf("%d %d", ...)`。
  两个数之间至少有一个空格或制表符，允许首尾空白与正负号。
  按十进制逐位检查乘法和加法溢出。只有整行合法才写入两个输出参数。
  超长后丢弃至行尾，避免把残留字节当作新输入。
- [main.c](main.c) 检查解析结果，再用 `__builtin_add_overflow` 判定 32 位有符号和
  是否越界。软复位轮询超时则熄灭 LED 并停机。综上，旧工程的通用格式库
  和任意格式的 scanf 接口没有移植，保留的是演示需要的输入及格式化输出行为。

## 自动验证与清理

`make test` 需要 Python 3、GNU timeout 和支持 mcimx6ul-evk 的 qemu-system-arm。
[check_printf.py](check_printf.py) 启动 UL 镜像，先比对按键回显，再发送行尾，
核对完整结果和下一条提示，并检查串口关键配置和 LED 写入序列。
预期输出 `PASS: 20 UART arithmetic cases, register and LED checks`。
断言失败、超时或输出不完整时以非零状态退出。模拟不覆盖 ULL 专用寄存器、
硬件接线、实际波特率或复位超时故障注入。

在本目录可执行 `../../linux-6.1.164/scripts/kernel-doc -Werror -none *.h *.c`
检查中文 KernelDoc。仅这项附加检查使用仓库内核脚本。`make clean` 清理构建产物。
