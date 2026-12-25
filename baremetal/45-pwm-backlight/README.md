# 45：pwm-backlight

PWM1以1kHz调节LCD背光，0到100%往返；PWM FIFO IRQ独占填样，主循环只发布占空比。

## 结构与实现

本目录的 `main.c` 是实验入口，`Makefile` 显式选择模块 `board lcd pwm format`；依赖由 [24-common](../24-common/README.md) 的 `build.mk` 展开并校验。头文件、启动、硬件控制器与设备协议由本组维护，不包含 NXP SDK、CMSIS 或厂商 HAL。

标准头文件与适用的标准库允许使用。当前板端没有可用的裸机 libc 工具链，采用本组有限格式化/内存实现，不链接 Linux libc。公共源码直接编译，各实验对象独立写入本目录 `build/`。

## 前提与构建

使用原 ALPHA i.MX6UL/ULL 板引脚和 DDR 配置，Boot ROM/DCD 已初始化 DDR、Secure SVC 入口且 D-cache 关闭；不支持从 Linux 或其他运行固件直接跳转。时钟前提不满足时亮LED停止，不继续使用未知频率。

从本目录执行：

```sh
make CROSS_COMPILE=arm-linux-gnueabihf-
```

产物：`build/pwm-backlight.elf`、`.bin`、`.dis`、`.map` 与 `.link.txt`。ARM入口为 `0x87800000`；地址、栈、帧缓冲限制见公共说明。改编译器、编译选项或LED模式前先 `make clean`，避免沿用旧对象。

## 镜像与验证

在本目录生成新的镜像文件（不会写设备）：

```sh
make -C ../25-download HOSTCC=cc
../25-download/build/imxdownload build/pwm-backlight.bin build/pwm-backlight.imx
```

镜像生成拒绝覆盖已有输出；写卡接口、覆盖范围与目标权限见 [25-download](../25-download/README.md)。

上板预期：PWM1以1kHz调节LCD背光，0到100%往返；PWM FIFO IRQ独占填样，主循环只发布占空比。

UART输入 q/Q 停止（39输入独立一行 q）。正常退出清理本实验的活动中断源、总线或显示；严重错误停止时LED常亮。

实际宿主构建、来源审计和测试记录见 [验证报告](../24-common/docs/verification.md)。**硬件启动、GPIO电气、IRQ投递和外设时序未实测**；本节现象为预期，不标为硬件PASS。

## 清理与限制

```sh
make clean
```

只删除本实验 `build/`。清理主机文件不会停止已经运行的开发板程序。LCD使用自绘有限字模；图形/装饰与旧版不同。触摸首版不写配置Flash，错误坐标整帧拒绝。
