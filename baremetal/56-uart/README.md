# 56-uart 输入即时可见，回车提交整行

本例使用 55 的 UART1 轮询驱动和板级初始化。串口参数为 115200 8N1，无流控。
输入 `hello world` 并按回车，预期看到以下内容。

```text
Please input a line:hello world
You input:hello world
Please input a line:
```

## 回车前不发送任何输入字节

使用 Linux 主机上的 [terminal.py](terminal.py)，只依赖 Python 3 标准库。
先启动板端程序，确保它正在等待新行。关闭占用同一串口的其他终端，
将示例设备名改为实际串口，当前用户需有该设备的读写权限。

```sh
python3 terminal.py /dev/ttyUSB0
```

本机终端负责显示和编辑。按回车后脚本才发送 UTF-8 正文及一个 CR，
过滤板端重复的逐字节回显，只显示核对过的 `You input:` 回复。
支持空行和最多 256 字节的可打印文本。超长或包含控制字符时本地提示并拒发。
连续 3 秒收不到回复数据会报错退出。用 Ctrl+C 或空行处 Ctrl+D 退出，
脚本恢复原串口设置。输入提示由本地显示，不能仅凭提示判断板卡已经连接。

## 直接使用普通串口终端

选择逐键发送、关闭本地回显，回车可配置为 CR、LF 或 CRLF。
板端 [main.c](main.c) 收到字符立即回传以便显示。行尾到达时才发送
`You input:` 和完整正文，翻转 LED，再输出空行和下一条提示。
这种方式在输入期间有串口流量。如果终端也开启本地回显，每个字符会看到两次。

- BS 或 DEL 在非空行删除一个字节，板端发出退格、空格、退格来擦除一列。
  适用于普通单列字符。编辑中文或跨行文本时建议使用主机脚本。
- CRLF 只提交一次。空行也会提交。最多缓存 256 字节，超限时丢弃到行尾，
  提示 `Line too long.` 并保持 LED 状态。等待新提示后再发送下一行。
- 轮询收发无法保证连续高速粘贴时不丢字节。终端应与另一端共地并交叉连接 TX/RX。

## 构建、上板和测试

在本目录使用 GNU Make、arm-linux-gnueabihf GCC 和 Binutils。无需厂商 SDK。
默认 `uart.bin` 适配 i.MX6ULL，`uart-ul.bin` 适配 i.MX6UL。
板级差别在 TAMPER1 的复用和门控。前级需初始化 DDR，关闭 MMU、数据缓存。
用调试器将对应的 BIN 加载到 `0x87800000` 并从该地址以 ARM 特权态运行。
UART1 使用 24 MHz 共享时钟，其他 UART 应空闲。GPIO1_IO03 接 LED，
GPIO5_IO01 接蜂鸣器，均为低电平有效。复位开发板结束实验。

```sh
make
make uart-ul.bin
make test
```

`make test` 需 Python 3、GNU timeout 和支持 mcimx6ul-evk 的 qemu-system-arm。
[check_uart.py](check_uart.py) 在 UL 镜像上逐字节核对回显和擦除序列，
行尾前检查 50 ms 内没有额外回复，再核对提交结果、超长恢复、LED 和串口配置。
预期输出 PASS，失败时返回非零。此目标不运行主机交互脚本，也不验证实板线速。
执行 `make clean` 清理本目录构建产物。
