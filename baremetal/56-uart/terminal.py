"""Linux 主机行模式终端。键盘输入在本地显示，按回车后才写串口。"""

import os
import sys
import termios
import tty

PROMPT = b"Please input a line:"


def read_until(fd, suffix):
    """读取一段板端输出。超时或帧过长时停止，避免把残缺回复当成下一行。"""
    data = bytearray()
    while not data.endswith(suffix):
        chunk = os.read(fd, 1)
        if not chunk or len(data) >= 1024:
            raise SystemExit("ERROR: missing UART reply, check firmware and baud rate")
        data.extend(chunk)
    return data[:-len(suffix)]


def run(fd):
    tty.setraw(fd)
    attrs = termios.tcgetattr(fd)
    attrs[2] &= ~(termios.CRTSCTS | termios.CSTOPB)
    attrs[2] |= termios.CLOCAL | termios.CREAD
    attrs[4] = attrs[5] = termios.B115200
    attrs[6][termios.VMIN] = 0
    attrs[6][termios.VTIME] = 30  # 连续 3 秒无数据就退出等待。
    termios.tcsetattr(fd, termios.TCSANOW, attrs)

    while True:
        # input 交给本地终端处理编辑。只提交完整的 UTF-8 文本行。
        try:
            text = input(PROMPT.decode())
        except EOFError:
            return
        line = text.encode("utf-8")
        if len(line) > 256 or not all(c.isprintable() for c in text):
            print("Use printable text up to 256 UTF-8 bytes.", file=sys.stderr)
            continue

        # 首行可能还有上电提示。丢弃已在本地显示的字符，只打印板端整行结果。
        pending = line + b"\r"
        while pending:
            pending = pending[os.write(fd, pending):]
        read_until(fd, b"\r\n")
        reply = read_until(fd, b"\r\n\r\n" + PROMPT)
        if reply != b"You input:" + line:
            raise SystemExit(f"ERROR: unexpected UART reply: {reply!r}")
        print(reply.decode("utf-8"))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 terminal.py /dev/ttyUSB0")
    fd = os.open(sys.argv[1], os.O_RDWR | os.O_NOCTTY)
    try:
        original = termios.tcgetattr(fd)
        try:
            run(fd)
        except KeyboardInterrupt:
            print()
        finally:
            termios.tcsetattr(fd, termios.TCSANOW, original)
    finally:
        os.close(fd)
