"""检查逐字节显示、退格擦除、仅在行尾提交、超长恢复及 LED 状态。"""

import re
import select
import subprocess
import tempfile

prompt = b"Please input a line:"
# 每项依次为输入、行结束符、预期正文。None 表示整行拒收，空字节串表示有效空行。
cases = [
    (b"hello world", b"\r", b"hello world"),
    (b"second", b"\r\n", b"second"),
    (b"", b"\n", b""),
    (b"\babc\bD\x7f!", b"\n", b"ab!"),
    (b"a\x00\xff", b"\r", b"a\x00\xff"),
    (b"x" * 256, b"\r", b"x" * 256),
    (b"x" * 257 + b"tail", b"\r\n", None),
    (b"ok", b"\r", b"ok"),
    (b"", b"\r", b""),
]
# QEMU 将串口接到标准输入输出。10 秒是宿主机的总时限，与 UART 波特率无关。
cmd = [
    "timeout", "10s", "qemu-system-arm", "-M", "mcimx6ul-evk", "-m", "512M",
    "-display", "none", "-monitor", "none", "-serial", "stdio",
    "-device", "loader,file=uart-ul.bin,addr=0x87800000,cpu-num=0",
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
            for data, ending, result in cases:
                # 每发一个字节就检查编辑区，能发现等到行尾才显示的回归。
                length = 0
                for byte in data:
                    proc.stdin.write(bytes([byte]))
                    if length > 256:
                        continue
                    if byte in (8, 127):
                        if length:
                            expect(proc.stdout, b"\b \b")
                            length -= 1
                    else:
                        length += 1
                        if length <= 256:
                            expect(proc.stdout, bytes([byte]))
                # 行结束前不允许出现整行回复或新的提示符。
                if select.select([proc.stdout], [], [], 0.05)[0]:
                    raise SystemExit("FAIL: unexpected output before line ending")
                proc.stdin.write(ending)
                reply = b"Line too long." if result is None else b"You input:" + result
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
    # 只计算成功提交的行，另外还需计入板级初始化的一次点亮写入。
    valid = sum(result is not None for _, _, result in cases)
    if led != [8 * (i % 2) for i in range(valid + 1)]:
        raise SystemExit(f"FAIL: unexpected LED sequence ({len(led)} writes)")

print("PASS: live echo, editing, line submission, overflow recovery and LED sequence")
