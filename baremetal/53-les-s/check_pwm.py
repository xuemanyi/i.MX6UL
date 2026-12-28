"""从 QEMU MMIO 跟踪中校验两个完整的 PWM 心跳周期。"""

import subprocess
import sys

cmd = [
    "timeout", "10s", "qemu-system-arm", "-M", "mcimx6ul-evk", "-m", "512M",
    "-display", "none", "-serial", "none", "-monitor", "none",
    "-device", "loader,file=led.bin,addr=0x87800000,cpu-num=0",
    "-icount", "shift=10", "-trace", "memory_region_ops_*",
]


def gpio_writes(lines):
    start = None
    for line in lines:
        if line.startswith("memory_region_ops_read") and "addr 0x2098024 " in line:
            now = int(line.split()[8], 16)
            if start is None:
                start = now
        elif line.startswith("memory_region_ops_write") and "addr 0x209c000 " in line:
            if start is not None:
                yield (now - start) & 0xffffffff, int(line.split()[8], 16) & 8
        elif not line.startswith("memory_region_ops_"):
            print(line.strip(), file=sys.stderr)


def expected_writes():
    for frame in range(257):
        tick = frame * 128
        on = 128 - 2 * abs(frame % 128 - 64)
        if on:
            yield tick, 0
        if on < 128:
            yield tick + on, 8


with subprocess.Popen(cmd, stderr=subprocess.PIPE, text=True) as proc:
    try:
        writes = gpio_writes(proc.stderr)
        for expected in expected_writes():
            actual = next(writes, None)
            if actual is None:
                sys.exit("ERROR: incomplete QEMU trace")
            if actual != expected:
                sys.exit(f"FAIL: expected {expected}, got {actual}")
    finally:
        proc.terminate()
        proc.communicate()

print("PASS: two 16384-tick cycles, 256 PWM frames")
