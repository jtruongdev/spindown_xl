"""Drive the board over serial: tap the screen and take screenshots, without touching it.

    python tools/devctl.py COM6 shot home.png
    python tools/devctl.py COM6 tap 400 240 wait 300 shot menu.png
    python tools/devctl.py COM6 hold 200 120 1500 shot held.png

Commands run in order: tap X Y | hold X Y MS | wait MS | shot FILE.png | mem | perf | who X Y | reset
                        | bat | batfake MV C | boot | off
Needs pyserial (PlatformIO's Python has it). Close any serial monitor first.
"""
import struct
import sys
import time
import zlib

import serial

BAUD = 921600


def open_port(port):
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, BAUD, 2
    s.dtr = s.rts = False  # don't reset the board
    s.open()
    time.sleep(0.1)
    s.reset_input_buffer()
    return s


def expect_ok(s):
    deadline = time.time() + 3
    while time.time() < deadline:
        line = s.readline().decode(errors="replace").strip()
        if line.startswith("OK"):
            return line
    raise RuntimeError("no reply from the board")


def save_png(path, w, h, rgb565):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            v = rgb565[y * w + x]
            r, g, b = (v >> 11) & 0x1F, (v >> 5) & 0x3F, v & 0x1F
            raw += bytes(((r * 527 + 23) >> 6, (g * 259 + 33) >> 6, (b * 527 + 23) >> 6))

    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def shot(s, path):
    s.reset_input_buffer()
    s.write(b"shot\n")
    while True:
        line = s.readline()
        if not line:
            raise RuntimeError("no screenshot header")
        if line.startswith(b"SHOT "):
            break
    w, h = map(int, line.split()[1:3])
    pixels = []
    s.timeout = 10
    while len(pixels) < w * h:
        pair = s.read(4)
        if len(pair) < 4:
            raise RuntimeError(f"screenshot cut short at {len(pixels)} pixels")
        count, value = struct.unpack("<HH", pair)
        pixels.extend([value] * count)
    s.timeout = 2
    save_png(path, w, h, pixels[: w * h])
    print(f"saved {path}")


def main():
    port, args = sys.argv[1], sys.argv[2:]
    s = open_port(port)
    i = 0
    while i < len(args):
        cmd = args[i]
        if cmd == "tap":
            s.write(f"tap {args[i + 1]} {args[i + 2]}\n".encode())
            expect_ok(s)
            time.sleep(0.25)
            i += 3
        elif cmd == "hold":
            s.write(f"hold {args[i + 1]} {args[i + 2]} {args[i + 3]}\n".encode())
            expect_ok(s)
            time.sleep(int(args[i + 3]) / 1000 + 0.2)
            i += 4
        elif cmd == "wait":
            time.sleep(int(args[i + 1]) / 1000)
            i += 2
        elif cmd == "shot":
            time.sleep(0.15)
            shot(s, args[i + 1])
            i += 2
        elif cmd == "reset":  # restart the board, back to the home page
            s.rts = True
            time.sleep(0.1)
            s.rts = False
            time.sleep(3.5)
            s.reset_input_buffer()
            i += 1
        elif cmd == "who":
            s.write(f"who {args[i + 1]} {args[i + 2]}\n".encode())
            print(expect_ok(s))
            i += 3
        elif cmd == "batfake":  # pretend the battery reads MV millivolts; charging if C is 1
            s.write(f"batfake {args[i + 1]} {args[i + 2]}\n".encode())
            print(expect_ok(s))
            i += 3
        elif cmd in ("mem", "perf", "bat", "boot", "off"):
            s.write(f"{cmd}\n".encode())
            print(expect_ok(s))
            i += 1
        else:
            raise SystemExit(f"unknown command {cmd}")


if __name__ == "__main__":
    main()
