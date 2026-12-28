# 54-uart 裸机 UART1 回显

第一次搭建裸机串口工程，可先读[从 13-uart 到 54、55 的重构与搭建指南](docs/UART_Refactoring_Guide.md)。
查找模块职责、接口约束、启动条件和验证范围，请看[软件架构设计](docs/Software_Architecture_Design.md)。

本例保留 `../13-uart/project/main.c` 的交互流程。板端只用 ARM 汇编、
C 和编译器提供的 `stdint.h`、`stdbool.h`，直接访问寄存器。无需厂商 SDK、
启动库、glibc 或 libgcc。构建不引用其他实验目录。

## 构建和测试

在本目录使用 GNU Make 和 arm-linux-gnueabihf GCC、Binutils。测试另需
Python 3、GNU timeout 和支持 mcimx6ul-evk 的 qemu-system-arm。无需 root 权限。

```sh
make
make test
```

| 命令 | 产物及用途 |
| --- | --- |
| `make` | 默认按 13-uart 的 i.MX6ULL 引脚布局生成 uart.bin、uart.elf 和 uart.dis |
| `make uart-ul.bin` | 为 i.MX6UL 单独生成 uart-ul.bin，TAMPER1 位于主 IOMUXC |
| `make test` | 构建两份镜像，运行 check_uart.py，在 QEMU 上执行 uart-ul.bin |
| `make clean` | 删除本目录的构建产物 |

QEMU 的 UL 机型不提供 ULL 专用的 SNVS 引脚地址。两份镜像共用启动、
主程序和 UART 目标文件，板级初始化按芯片区分蜂鸣器复用寄存器和时钟门控。
测试逐个发送 0x00 至 0xff，每次比对两次回显、换行和下一条提示，
另核对时钟、UART 配置写入、RX 选路和 LED 电平序列。
预期输出 `PASS: UART1 echoed all 256 byte values and LED writes matched`。
回显或寄存器不匹配、输出不完整时返回非零，模拟进程限时 10 秒。
模拟结果不覆盖 ULL 专用地址、物理线速、引脚电气状态或连续满速接收。

## 上板运行

1. 确认板卡使用 UART1_TX_DATA、UART1_RX_DATA，GPIO1_IO03 接低电平
   有效的 LED，GPIO5_IO01 接低电平有效的蜂鸣器。选择与芯片匹配的镜像。
2. 前级须已初始化 DDR，允许访问外设物理地址，MMU 和数据缓存关闭。
   用调试器加载裸二进制到 `0x87800000`，以 ARM 特权态从该地址执行。
   `start.s` 屏蔽 IRQ/FIQ，设置 SVC 栈顶为 `0x80200000`。
3. 串口设为 **115200 8N1**，关闭硬件流控和本地回显。发送单字节 `A`，
   无需回车，预期终端显示如下。

```text
Please input one character:A
You input:A

Please input one character:
```

每个字节都会触发一次交互，回车和换行也分别处理。蜂鸣器默认关闭。
沿用原例的 LED 状态，启动时亮，收到首字节后仍亮，第二字节后灭，
随后交替。复位开发板结束实验。

## 代码与约束

- `board.c` 配置时钟门控、引脚、LED 和蜂鸣器。UART 共用时钟源切换到
  24 MHz 振荡器，分频为 1。其他 UART 也会受影响，运行时应保持空闲。
  本例不重设 ARM PLL、总线时钟或系统中断控制器。
- `mmio.h` 定义 32 位 volatile 寄存器访问。`uart.c` 使用 UART1 基址
  `0x02020000`，UFCR 的 RFDIV 编码 5 对应不分频。波特率为
  `24000000 × (47 + 1) / (16 × (624 + 1)) = 115200`。
- `uart.h` 提供初始化、阻塞读写字节和字符串发送接口。软复位轮询
  100000 次仍未完成时返回 -1，`main.c` 熄灭 LED 并停留在循环中。
  正常收发无限等待 RDR 或 TXDC，按原例只取接收数据低 8 位。
  未实现中断缓冲、错误帧处理或运行时波特率切换，适合逐字节交互。
- `imx6ul.lds` 固定入口并拒绝非空 BSS，当前启动代码无需清零静态存储区。
