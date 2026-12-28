"""在 QEMU 的 i.MX6UL 机型上检查 UART1 回显和 LED 写入。"""

import re
import subprocess
import tempfile

prompt = b"Please input one character:"
# QEMU 将串口接到标准输入输出。10 秒是宿主机的总时限，与 UART 波特率无关。
cmd = [
    "timeout", "10s", "qemu-system-arm", "-M", "mcimx6ul-evk", "-m", "512M",
    "-display", "none", "-monitor", "none", "-serial", "stdio",
    "-device", "loader,file=uart-ul.bin,addr=0x87800000,cpu-num=0",
    "-trace", "memory_region_ops_write",
]


# 按原始字节比较，保留 NUL、非 ASCII 字节以及回车和换行的先后次序。
def expect(stream, expected):
    actual = stream.read(len(expected))
    if len(actual) != len(expected):
        raise SystemExit(f"ERROR: incomplete UART output: {actual!r}")
    if actual != expected:
        raise SystemExit(f"FAIL: expected {expected!r}, got {actual!r}")


# 单独保存 MMIO 跟踪，避免 stderr 管道写满后阻塞串口。
with tempfile.TemporaryFile() as trace:
    with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=trace) as proc:
        try:
            expect(proc.stdout, prompt)
            # 每次等下一条提示完整到达后再发送，逐一覆盖全部单字节取值。
            for value in range(256):
                byte = bytes([value])
                proc.stdin.write(byte)
                proc.stdin.flush()
                expect(proc.stdout, byte + b"\r\nYou input:" + byte + b"\r\n\r\n" + prompt)
        finally:
            proc.terminate()
            proc.wait()

    trace.seek(0)
    writes = [(int(addr, 16), int(value, 16)) for addr, value in re.findall(
        rb"addr (0x[0-9a-f]+) value (0x[0-9a-f]+) ", trace.read())]
    # 同一地址可能被多次配置。字典只取最终写值，LED 则需要保留完整写入顺序。
    regs = dict(writes)
    # 模拟串口不依靠真实线速传输，单独核对时钟、分频、帧格式和 RX 选路。
    for addr, mask, expected in [
        (0x020c4024, 0x7f, 0x40), (0x020e0624, 0xff, 3),
        (0x02020080, 1, 1), (0x02020084, 0xffff, 0x4027),
        (0x02020088, 4, 4), (0x02020090, 0x380, 0x280),
        (0x020200a4, 0xffff, 47), (0x020200a8, 0xffff, 624),
    ]:
        if addr not in regs or regs[addr] & mask != expected:
            raise SystemExit(f"FAIL: register {addr:#x}, got {regs.get(addr)}")
    # 提取 GPIO1_DR 的 bit3，0 表示亮、8 表示灭，忽略同组其他引脚。
    led = [value & 8 for addr, value in writes if addr == 0x0209c000]
    # 初始化写低，首字节后再次写低，之后每两个字节形成一个亮灭周期。
    if led != [0] + [0, 8] * 128:
        raise SystemExit(f"FAIL: unexpected LED sequence ({len(led)} writes)")

print("PASS: UART1 echoed all 256 byte values and LED writes matched")
