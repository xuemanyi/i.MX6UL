#!/usr/bin/env python3
"""CLI镜像集成测试只使用临时普通文件；无设备写入。"""
from pathlib import Path
import struct
import subprocess
import tempfile

TOOL = Path(__file__).resolve().parents[2] / "25-download/build/imxdownload"


def run(*args, success=True):
    result = subprocess.run([str(TOOL), *map(str, args)], capture_output=True, text=True)
    assert (result.returncode == 0) == success, (args, result.stdout, result.stderr)
    return result


with tempfile.TemporaryDirectory(prefix="imx25-cli-") as name:
    root = Path(name)
    source, image, target = (root / x for x in ("payload", "image", "target"))
    payload = bytes(range(256)) * 33 + b"END"
    source.write_bytes(payload)
    run(source, image)
    data = image.read_bytes()
    assert len(data) == 3072 + len(payload) and data[3072:] == payload
    words = struct.unpack("<10I", data[:40])
    assert words == (0x402000d1, 0x87800000, 0, 0x877ff42c, 0x877ff420, 0x877ff400, 0, 0, 0x877ff000, len(payload) + 4096)
    assert data[1024:3072] == bytes(2048)
    run(source, image, success=False)
    assert image.read_bytes() == data
    target.write_bytes(b"S" * (len(data) + 4096))
    run("--write", image, target)
    assert target.read_bytes() == b"S" * 1024 + data + b"S" * 3072
    before = target.read_bytes()
    for offset in (0, 36, 64, 1023, 2000):
        bad = bytearray(data)
        bad[offset] ^= 1
        image.write_bytes(bad)
        run("--write", image, target, success=False)
        assert target.read_bytes() == before
    image.write_bytes(data[:-1])
    run("--write", image, target, success=False)
    image.write_bytes(data)
    target.write_bytes(bytes(1024))
    run("--write", image, target, success=False)
    alias = root / "alias"
    alias.hardlink_to(image)
    run("--write", image, alias, success=False)
    alias.unlink()
    alias.symlink_to(image)
    run(source, alias, success=False)
    run("--write", image, alias, success=False)
    image.unlink()
    source.write_bytes(b"")
    run(source, image, success=False)
    source.write_bytes(bytes(0x1ff000 + 1))
    run(source, image, success=False)
    source.write_bytes(bytes(0x1ff000))
    run(source, image)
    target.write_bytes(bytes(0x200000))
    run("--write", image, target)
    assert target.read_bytes()[1024:] == image.read_bytes()
    assert run(success=False).returncode == 2
print("PASS CLI images: layout, padding, payload, boundaries, aliases, corruption and target offset")
