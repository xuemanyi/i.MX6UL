"""检查 UART1 实时回显、整数解析、格式化算式、异常恢复和 LED。"""

import re
import subprocess
import tempfile

prompt = b"Input two integers separated by space:"
invalid = b"Invalid input."
overflow = b"Sum overflow."
# 输入、行尾、终端编辑区输出、预期回复。预期值独立于板端解析实现。
cases = [
    (b"12 30", b"\r", b"12 30", b"12 + 30 = 42"),
    (b"-7 +2", b"\r\n", b"-7 +2", b"-7 + 2 = -5"),
    (b" 0\t-0 ", b"\n", b" 0\t-0 ", b"0 + 0 = 0"),
    (b"\b91\b\x7f3 4", b"\r", b"91\b \b\b \b3 4", b"3 + 4 = 7"),
    (b"-2147483648 0", b"\r", b"-2147483648 0", b"-2147483648 + 0 = -2147483648"),
    (b"2147483646 1", b"\r", b"2147483646 1", b"2147483646 + 1 = 2147483647"),
    (b"2147483647 1", b"\r", b"2147483647 1", overflow),
    (b"-2147483648 -1", b"\r", b"-2147483648 -1", overflow),
]
for data in (b"", b"1", b"+ 3", b"1-2", b"1 2 3", b"1 2\0x",
             b"2147483648 0", b"1 -2147483649", b"99999999999999 1"):
    cases.append((data, b"\r\n", data, invalid))

full = b" " * 1020 + b"1 2"
cases.extend([
    (full, b"\r", full, b"1 + 2 = 3"),
    (full + b"0tail", b"\r\n", full, b"Line too long."),
    (b"5 6", b"\r", b"5 6", b"5 + 6 = 11"),
])

# QEMU 将串口接到标准输入输出。10 秒是宿主机的总时限，与 UART 波特率无关。
cmd = [
    "timeout", "10s", "qemu-system-arm", "-M", "mcimx6ul-evk", "-m", "512M",
    "-display", "none", "-monitor", "none", "-serial", "stdio",
    "-device", "loader,file=printf-ul.bin,addr=0x87800000,cpu-num=0",
    "-trace", "memory_region_ops_write",
]


# 按原始字节比较，保留 NUL、非 ASCII 字节以及回车和换行的先后次序。
def expect(stream, expected):
    actual = bytearray()
    # 管道一次读取可能只得到部分回复，累计到预期长度后再比较。
    while len(actual) < len(expected):
        chunk = stream.read(len(expected) - len(actual))
        if not chunk:
            raise SystemExit(f"ERROR: incomplete UART output: {actual!r}")
        actual.extend(chunk)
    if actual != expected:
        raise SystemExit(f"FAIL: expected {expected!r}, got {actual!r}")


# 单独保存 MMIO 跟踪，避免 stderr 管道写满后阻塞串口。
with tempfile.TemporaryFile() as trace:
    with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=trace, bufsize=0) as proc:
        try:
            expect(proc.stdout, prompt)
            for data, ending, echo, reply in cases:
                # 先收完编辑区回显，再发回车，防止错误的延迟回显通过测试。
                proc.stdin.write(data)
                expect(proc.stdout, echo)
                proc.stdin.write(ending)
                expect(proc.stdout, b"\r\n" + reply + b"\r\n\r\n" + prompt)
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
    # 上电和首次成功都写低电平，错误行不改变 LED。
    successes = sum(b" = " in reply for _, _, _, reply in cases)
    if led != [0] + [8 * (i % 2) for i in range(successes)]:
        raise SystemExit(f"FAIL: unexpected LED sequence: {led}")

print(f"PASS: {len(cases)} UART arithmetic cases, register and LED checks")
