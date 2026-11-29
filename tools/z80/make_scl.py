#!/usr/bin/env python3
"""Build a bootable SCL image using the same TR-DOS BOOT.B flow as Project137."""
import argparse
import pathlib
import struct


def basic_line(number, body):
    """Encode a tokenized Spectrum BASIC line (body must include final CR)."""
    if not body.endswith(b"\r"):
        body += b"\r"
    return bytes((number >> 8, number & 0xFF)) + struct.pack("<H", len(body)) + body


def make_boot_basic():
    # Project137's proven TR-DOS startup sequence, adapted for ZXBUS_XF.C:
    # 10 OUT 239,1 : CLEAR 32767
    # 20 RANDOMIZE USR 15619: REM: LOAD "ZXBUS_XF" CODE 32768
    # 30 RANDOMIZE USR 32768
    line10 = (
        bytes((0xDF,)) + b"239" + bytes((0x0E, 0, 0, 0xEF, 0, 0))
        + b",1" + bytes((0x0E, 0, 0, 1, 0, 0))
        + b":" + bytes((0xFD,)) + b"32767"
        + bytes((0x0E, 0, 0, 0x7F, 0xFF, 0, 0x0D))
    )
    line20 = (
        bytes((0xF9, 0xC0)) + b"15619" + bytes((0x0E, 0, 0))
        + struct.pack("<H", 15619)
        + bytes((0, 0x3A, 0xEA, 0x3A))
        + b'LOAD "ZXBUS_XF" CODE 32768' + bytes((0x0D,))
    )
    line30 = (
        bytes((0xF9, 0xC0)) + b"32768" + bytes((0x0E, 0, 0))
        + struct.pack("<H", 32768) + bytes((0x0D,))
    )
    return basic_line(10, line10) + basic_line(20, line20) + basic_line(30, line30) + bytes((0x80,))


def directory_entry(name, file_type, start, data):
    if len(name) != 8:
        raise ValueError("TR-DOS filename must be exactly 8 bytes")
    sectors = (len(data) + 255) // 256
    if not 0 < sectors <= 255:
        raise ValueError(f"{name!r}: invalid sector count {sectors}")
    if not 0 <= len(data) <= 0xFFFF:
        raise ValueError(f"{name!r}: file length is outside TR-DOS range")
    return name + file_type + struct.pack("<HHB", start, len(data), sectors), sectors


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", help="assembled ZXBUS_XF code binary")
    parser.add_argument("output", nargs="?", default="ZXBUS_XFER.SCL")
    args = parser.parse_args()

    code = pathlib.Path(args.binary).read_bytes()
    if not code:
        raise SystemExit("ERROR: empty Z80 binary")

    boot = make_boot_basic()
    boot_entry, boot_sectors = directory_entry(b"boot    ", b"B", 10, boot)
    code_entry, code_sectors = directory_entry(b"ZXBUS_XF", b"C", 0x8000, code)

    # SCL: signature, file count, 14-byte entries, then sector-padded data.
    image = b"SINCLAIR" + bytes((2,)) + boot_entry + code_entry
    image += boot + bytes(boot_sectors * 256 - len(boot))
    image += code + bytes(code_sectors * 256 - len(code))
    pathlib.Path(args.output).write_bytes(image)

    print("SCL:", args.output)
    print("Contained files: BOOT.B, ZXBUS_XF.C")
    print("BOOT.B: TR-DOS BASIC autostart, loads ZXBUS_XF.C at 8000h and runs it")
    print("BOOT.B length:", len(boot), "bytes;", boot_sectors, "sectors")
    print("ZXBUS_XF.C: 8000h,", len(code), "bytes;", code_sectors, "sectors")
    print("Image length:", len(image), "bytes")


if __name__ == "__main__":
    main()
