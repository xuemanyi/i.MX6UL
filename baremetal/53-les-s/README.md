# 53-les-s 纯汇编 PWM 心跳灯

在 i.MX6UL Cortex-A7 上用 GPT1 轮询计时，软件翻转低电平有效的
GPIO1_IO03。心跳采用三角形亮度包络，每 500 ms 从灭到全亮再回到灭。

| 参数 | 设定 |
| --- | --- |
| GPT1 | CKIL 32768 Hz，无分频，自由运行 |
| PWM 载波 | 128 个计数一帧，256 Hz |
| 低电平时间 | 每帧增减 2 个计数，范围 0 至 128 |
| 心跳周期 | 渐亮、渐暗各 64 帧，共 16384 个计数 |

## 构建与验证

在本目录使用 GNU Make 和 arm-linux-gnueabihf-binutils 构建。
模拟测试还需 Python 3、GNU timeout 和支持 mcimx6ul-evk 的 qemu-system-arm，
无需 root 权限。

```sh
make
make test
```

`led.s` 是全部板端代码。Makefile 生成 led.elf、led.bin 和 led.dis。
`check_pwm.py` 仅在宿主机运行，按每次 GPIO 写入前最近一次 GPT1 读数和
GPIO 电平，检查两个周期内的写入序列及下一周期起点。预期输出
`PASS: two 16384-tick cycles, 256 PWM frames`。写入不符或跟踪不完整时
测试以非零状态退出。模拟结果不包含实际引脚延迟和板上时钟误差。

参见 [check_pwm.py 测试原理与判定示例](docs/check_pwm.md)，了解脚本如何解析
QEMU 日志、计算各帧占空比并定位首条不匹配的写入记录。

## 上板

在 DDR 已初始化、中断已屏蔽、物理地址可直接访问的裸机环境中，
用调试器将 led.bin 加载到 0x87800000 并从该地址以 ARM 状态运行。
预期每秒亮两次。可用逻辑分析仪测量 GPIO1_IO03，相邻亮度峰值相隔约
500 ms，半亮时每帧约 3.906 ms，其中低电平约 1.953 ms。

程序沿用 01-led-s 的全时钟门控配置，独占 GPT1，要求 CKIL 为 32768 Hz。
软件 PWM 持续占用 CPU，轮询会引入边沿抖动。GPIO1_DR 的其他位沿用初始化
快照，运行期间不能由其他代码并发修改。复位板卡结束实验，`make clean`
清理构建产物。
