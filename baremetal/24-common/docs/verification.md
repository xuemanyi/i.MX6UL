# 25–45 首版验证记录

日期：2026-12-25。范围为本组新增源码、构建、测试和文档。原 `00–20`、`50–70`、`100–120` 的实现未修改。详细运行摘要见 [verification_run.txt](verification_run.txt)；硬件用例均为 NOT RUN。

## 环境与命令

宿主Linux x86-64，GCC及 `arm-linux-gnueabihf-gcc` 13.3.0；ARM目标Cortex-A7、ARM状态、soft-float。板端使用工具链标准类型头文件及本组有限格式化/内存实现，不链接依赖Linux的libc，不使用厂商/CMSIS代码。宿主测试使用正常libc和UBSan（禁止在UB发生后继续）。

从 `baremetal/` 执行：

```sh
make -C 24-common check CROSS_COMPILE=arm-linux-gnueabihf- HOSTCC=cc -j4
make -C 24-common test HOSTCC=cc
```

LED多模式编译，从 `27-led-c/` 对模式0、1、2分别执行：

```sh
make clean
make CROSS_COMPILE=arm-linux-gnueabihf- LED_MODE=0
# 模式1、2各自先clean，再替换LED_MODE参数构建。
```

执行这些检查不需要root，不访问真实块设备。测试临时目录使用 `/tmp/imx25-*`，正常成功路径由测试清理；失败时保留现场可定位。`make clean`只删除本组build，不停止硬件程序。

## 实测用例

| ID | 观察对象与实际断言 | 结果 |
| --- | --- | --- |
| TC-01 | 21工程构建；20个ARM ELF入口、BIN/栈范围、非RWE段、无未解析/动态加载依赖；`.d`、map、实际链接参数来源；宿主libc动态依赖可解析 | PASS |
| TC-02 | 27三种LED_MODE独立清理后构建，警告即错误；恢复默认模式构建 | PASS |
| TC-03 | format与宿主snprintf的整数结果比较，各容量的截断、NUL、边界哨兵、INT_MIN、非法格式；整行解析及求和溢出；按键抖动、长按、释放和时间回绕 | PASS |
| TC-04 | 自1970起49,711天逐日编码/解码与libc UTC日期对照；UINT32_MAX epoch=2106-02-07 06:28:15、再加1秒、2100非闰年和2000闰年 | PASS |
| TC-05 | 图形负坐标/大尺寸/边界哨兵；AP3216/ICM符号及单位；GT/FT点数、重复ID、边界、FT释放；自写内存操作长度0..128、返回指针、低字节转换和哨兵 | PASS |
| TC-06 | MMIO模型：时钟前提失败无写入、保留PLL2/PFD；I2C末字节NACK/STOP先后、NACK/仲裁丢失/超时；SPI失败释放CS；GIC伪中断不EOI；PWM满度/FIFO/停止；EPIT启停、GPT回绕/停摆、RTC不稳定快照、UART CRLF/退格/长行恢复 | PASS |
| TC-07 | 设备注入：Goodix无新数据、数据读取后才ack、坏帧清ready、读取失败不清ready、ack失败不提交；AP3216六处传输失败和ICM失败均不修改调用者完整输出 | PASS |
| TC-08 | 镜像API/CLI：IVT/DCD布局、填充/载荷、空/超大/最大载荷、已有输出/软链接/硬链接保护、坏字段/长度、目标容量、普通文件1KiB偏移；注入短读写/EINTR/部分写入/fsync失败 | PASS |

TC-03/04/05位于 `tests/test_logic.c`、`test_memory.c`，TC-06位于 `test_mmio.c`，TC-07位于 `test_devices.c`，TC-08位于 `test_image.c` 与 `test_images.py`。每个宿主C测试有真实assert和退出状态；未启用NDEBUG。测试不统计源码覆盖率，PASS不表示全部状态组合覆盖。

## 发现、修正与复测

首轮临时工作区构建继承了shell的 `CROSS_COMPILE=aarch64-linux-gnu-`，其编译器拒绝ARM32选项；明确传入ARM前缀后构建通过，所有文档使用显式前缀。首轮宿主测试因测试文件一处连续if缩进触发 `-Wmisleading-indentation`，拆分后重新构建和运行通过，未降低警告等级或断言。

复核补充了演示错误清理登记接口：只在相应资源成功初始化后登记，错误停止先关IRQ，再停止活动源、总线、LCD和PWM。补充IOMUX门控以及板级数据来源说明。最终检查针对修正后的实现执行；早期失败不计PASS。

## 未覆盖与板端待验

| ID | 实际未执行项与上板判定 |
| --- | --- |
| HW-01 | SD真实写入、Boot ROM/DCD启动、入口模式和DDR容量；需匹配原ALPHA板并成功进入各实验 |
| HW-02 | LED/蜂鸣器/按键电气和复位脉冲，实际抖动与长按行为 |
| HW-03 | PLL握手、供电及目标频率，GPIO/EPIT IRQ真实投递，GPT微秒精度与长时间稳定性 |
| HW-04 | UART波特率和帧错误；LCD各面板识别/时序/颜色、背光PWM频率/占空比/FIFO和停止波形 |
| HW-05 | RTC实际走时、AP3216C/ICM20608通信/采样一致性、GT9xx/FT5xx6复位/坐标方向及多点行为 |

以上均为NOT RUN，不能由宿主模型代替。没有执行设备擦写、内核模块或目标板程序。未测试其他宿主架构、其他编译器版本、裸机libc接入、掉电恢复、输入文件并发修改、close错误注入及任意寄存器故障。MMIO模型只是本组顺序/异常契约模型，并非完整SoC仿真器，也不能证明硬件寄存器配置正确。

真实介质写入、供电与硬件测试须先确认板型、设备和权限；普通宿主检查不自动扩大为设备覆盖授权。当前结论为：**首版宿主构建与上述测试通过，板端待验。**
