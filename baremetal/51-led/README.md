# 51-led 裸机常亮实验

在 i.MX6UL Cortex-A7 上复现 `../01-led-s/led.s` 的常亮效果。
板载 LED 应接在 GPIO1_IO03，低电平有效。

## 调用流程

1. `start.s` 的 `_start` 切换到 SVC 模式，将 SP 设为 `0x80200000`，跳入 `main.c`。
2. `main` 调用 `led.c` 的 `led_init`。其中 `clk_enable` 将 CCGR0 至 CCGR6
   全部写为 `0xFFFFFFFF`，再从 C 调用 `start.s` 的 `data_sync_barrier`。
   汇编执行 `dsb sy` 后通过 `bx lr` 返回 C。
3. C 将 MUX 设为 `5`、PAD 设为 `0x10B0`、GPIO1_GDIR 设为 `8`。
   `main` 再调用 `led_on` 将 GPIO1_DR 清零，随后进入无限循环。

本实验沿用原汇编的整字写入，会打开全部时钟门控，将 GPIO1 其余引脚设为输入，
并清零其输出锁存值。仅在允许这些操作的独立裸机环境中运行。

## 构建与验证

在本目录使用 GNU Make 和 ARM 交叉工具链，无需 root 权限。

```sh
make
arm-linux-gnueabihf-objdump -d led.elf
```

生成 `led.elf`、`led.bin` 和 `led.dis`。检查入口为 `0x87800000`，
并在反汇编中确认 C 代码通过 `bl` 调用 `data_sync_barrier`。
优化后 `clk_enable` 可能内联到 `led_init`。

上板时先由前级初始化 DDR，确保栈区可用、IRQ/FIQ 已屏蔽、地址按物理地址访问。
用调试器将裸二进制 `led.bin` 加载到 `0x87800000`，从该地址以 ARM 特权态执行。
预期 LED 持续点亮，GPIO1_GDIR 和 GPIO1_DR 分别为 `0x00000008` 和 `0x00000000`。
本程序没有中断向量或 BSS 清零代码，链接脚本会拒绝非空 BSS。

复位开发板结束实验，执行 `make clean` 清理本目录构建产物。
