# 55-uart 回车后整行回显

行缓冲、退格、CRLF 和溢出恢复的逐字节示例见[重构与搭建指南第 7 节](../54-uart/docs/UART_Refactoring_Guide.md)。

UART1 使用 115200 8N1。关闭串口终端的本地回显和硬件流控。
看到提示后输入 `hello world`。输入期间板端保持静默，按回车后回显一次整行。

```text
Please input a line:
You input:hello world

Please input a line:
```

## 输入规则

- CR、LF 都能结束一行。CR 立即提交，紧跟的 LF 会被跳过，避免 CRLF 提交两次。
- 支持空行。BS 和 DEL 删除末尾一个字节，空行上忽略。UTF-8 字符可能占多个字节，
  退格按字节处理。其他字节原样保留，包括空格和 NUL。
- 最多缓存 256 字节。超过上限后丢弃整行，直到行尾才提示 `Line too long.`，
  随后可输入新行。LED 初始亮，每成功回显一行翻转一次，超长行不翻转。
- 使用阻塞轮询。回显期间不读取下一行，连续粘贴多行可能导致接收 FIFO 溢出。
  等看到下一条提示再发下一行。

## 构建和测试

在本目录使用 GNU Make、arm-linux-gnueabihf GCC 和 Binutils，无需厂商 SDK。
模拟测试还需 Python 3、GNU timeout 和支持 mcimx6ul-evk 的 qemu-system-arm。
无需 root 权限。

```sh
make
make test
```

默认 `uart.bin` 使用 i.MX6ULL 的 SNVS 引脚布局。运行 `make uart-ul.bin`
生成 i.MX6UL 镜像。`make test` 构建两者，在 QEMU 上执行 UL 镜像。
`check_uart.py` 每次发送行内容后观察 50 ms，确认无输出，再发送行结束符，
核对完整回复、下一条提示、UART 配置和 LED 写入。覆盖空行、退格、二进制字节、
满行、超长行和恢复。预期以 PASS 结束，失败时返回非零。模拟不验证实板线速和接线。

## 代码与上板

`main.c` 管理行缓冲和回显。其余板端模块沿用 54-uart，工程可独立构建。
`uart.c` 负责轮询收发，`board.c` 将 UART 共用时钟切换至 24 MHz，
配置 UART1_TX_DATA、UART1_RX_DATA、GPIO1_IO03 的 LED 和 GPIO5_IO01 的蜂鸣器。
运行期间其他 UART 应保持空闲。蜂鸣器默认关闭，UART 复位超时则熄灯停机。

前级需初始化 DDR，关闭 MMU 和数据缓存。用调试器将匹配芯片的镜像加载至
`0x87800000`，以 ARM 特权态从该地址启动。`start.s` 屏蔽 IRQ/FIQ，
设置 SVC 栈顶为 `0x80200000`。复位开发板结束实验，`make clean` 清理构建产物。
