#!/usr/bin/env python3
"""仅使用标准库检查本组来源、链接输入和ELF；不访问硬件。"""
import argparse
from pathlib import Path
import re
import shlex
import subprocess

ROOT = Path(__file__).resolve().parents[2]
COMMON = ROOT / "24-common"
FORBIDDEN = re.compile(r"(?:fsl_|MCIMX|cmsis|core_ca\d|arm_math|startup_MCI)", re.I)


def command(*args):
    return subprocess.check_output(args, text=True)


def inside(path, base):
    return path == base or base in path.parents


def audit(elf, prefix="arm-linux-gnueabihf-", host=False):
    elf = Path(elf).resolve()
    lab = elf.parent.parent
    for source in list(lab.glob("*.c")) + list(lab.glob("*.S")) + list(COMMON.rglob("*.c")) + list(COMMON.rglob("*.h")) + list(COMMON.rglob("*.S")):
        if source.is_symlink():
            raise AssertionError(f"symlink source: {source}")
        for include in re.findall(r"^\s*#\s*include\s+[<\"]([^>\"]+)", source.read_text(), re.M):
            assert not FORBIDDEN.search(include), (source, include)
            if "/" in include and include.startswith(".."):
                assert inside((source.parent / include).resolve(), COMMON), (source, include)
    if host:
        dependencies = command("ldd", str(elf))
        assert "not found" not in dependencies
        assert not FORBIDDEN.search(dependencies)
        print("PASS host dependencies:", lab.name)
        return
    assert not command(prefix + "nm", "-u", str(elf)).strip()
    assert "0x87800000" in command(prefix + "readelf", "-h", str(elf))
    program = command(prefix + "readelf", "-l", str(elf))
    assert "INTERP" not in program and "RWE" not in program
    assert "NEEDED" not in command(prefix + "readelf", "-d", str(elf))
    assert "VFP registers" not in command(prefix + "readelf", "-A", str(elf))
    size = elf.with_suffix(".bin").stat().st_size
    assert 0 < size <= 0x1ff000
    symbols = command(prefix + "nm", str(elf))
    top = re.search(r"^([0-9a-f]+)\s+\w\s+__svc_top$", symbols, re.M)
    assert top and int(top[1], 16) <= 0x87a00000
    deps = list(elf.parent.rglob("*.d"))
    assert deps
    for dep in deps:
        first_rule = dep.read_text().replace("\\\n", " ").split("\n", 1)[0]
        for token in shlex.split(first_rule.split(":", 1)[1]):
            path = (lab / token).resolve()
            assert path.exists() and not FORBIDDEN.search(str(path)), path
            assert inside(path, lab) or inside(path, COMMON) or inside(path, Path("/usr")), path
    mapping = elf.with_suffix(".map").read_text()
    assert not FORBIDDEN.search(mapping)
    for token in re.findall(r"^LOAD (.+)$", mapping, re.M):
        path = (lab / token).resolve()
        assert inside(path, lab) or path.name in {"libc.a", "libm.a", "libgcc.a"}, path
    assert elf.with_suffix(".link.txt").is_file()
    print(f"PASS ARM source/link/ELF: {lab.name}, {size} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", action="store_true")
    parser.add_argument("--prefix", default="arm-linux-gnueabihf-")
    parser.add_argument("elf")
    options = parser.parse_args()
    audit(options.elf, options.prefix, options.host)
