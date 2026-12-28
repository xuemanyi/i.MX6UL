# 52-led-asm 内联汇编点亮 LED

在 i.MX6UL Cortex-A7 上复现 `../01-led-s` 的常亮实验。全部运行代码位于
`main.c`，无需独立的汇编文件。链接脚本 `imx6ul.lds` 将入口放在 0x87800000。

## 内联汇编

- `_start` 是 GCC 裸函数。栈建立前仅使用基本汇编，切换到 SVC 模式，
  将 SP 设为 0x80200000，再跳到 `main`。
- `clk_enable` 循环写入 CCGR0 至 CCGR6，随后执行 `dsb sy`。
  `+&r` 表示读写寄存器且提前改写，避免覆盖循环仍需读取的输入。
  `cc` 声明 `subs` 会改变条件码。
- `write32` 使用 `str %0, [%1]`。两个 `"r"` 输入依次传入数据和地址。
  `"memory"` 告知编译器汇编会访问内存，硬件同步由前面的 DSB 完成。
- `led_init` 配置复用、PAD 和方向，`led_on` 输出低电平，最后原地循环。
  实验会打开全部时钟门控，整字写入 GPIO1_GDIR 和 GPIO1_DR，其他 GPIO1
  引脚会设为输入且输出锁存位清零。仅在允许这些操作的独立裸机环境使用。

## 构建和运行

在本目录使用 GNU Make 和 ARM GCC 交叉工具链，无需 root 权限。

```sh
make
arm-linux-gnueabihf-objdump -d led.elf
```

生成 led.bin、led.elf 和 led.dis。可用 QEMU 查看 32 位寄存器写入记录。

```sh
qemu-system-arm -M mcimx6ul-evk -m 512M -display none -serial none -monitor none \
  -device loader,file=led.bin,addr=0x87800000,cpu-num=0 -trace memory_region_ops_write
```

预期依次看到 7 次时钟写入（均为 0xFFFFFFFF）、MUX 取值 5、PAD 取值
0x10B0、GPIO1_GDIR 取值 8、GPIO1_DR 取值 0。按 Ctrl+C 退出模拟。

上板前由前级初始化 DDR，确保栈可用、IRQ/FIQ 已屏蔽且按物理地址访问。
用调试器加载 led.bin 到 0x87800000，从该地址以 ARM 特权态执行。
预期 GPIO1_IO03 上低电平有效的 LED 常亮。复位结束实验，`make clean` 清理构建产物。
