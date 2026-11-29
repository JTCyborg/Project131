#!/usr/bin/env python3
"""Create a Sinclair SCL image containing the Project131 ZXBus test."""
import argparse
import pathlib
import struct

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("binary")
    parser.add_argument("output", nargs="?", default="ZXBUS_XFER.SCL")
    args = parser.parse_args()

    code = pathlib.Path(args.binary).read_bytes()
    if not code:
        raise SystemExit("ERROR: empty Z80 binary")
    if len(code) > 0xFFFF:
        raise SystemExit("ERROR: code is too large for a TR-DOS file")
    sectors = (len(code) + 255) // 256
    if sectors > 255:
        raise SystemExit("ERROR: file needs more than 255 sectors")

    # 14-byte TR-DOS directory record: name[8], type, start, length, sectors.
    entry = b"ZXBUS_XF" + b"C" + struct.pack("<HHB", 0x8000, len(code), sectors)
    image = b"SINCLAIR" + bytes((1,)) + entry
    image += code + bytes(sectors * 256 - len(code))
    pathlib.Path(args.output).write_bytes(image)

    print("SCL:", args.output)
    print("Contained file: ZXBUS_XF.C")
    print("Load address: 8000h")
    print("Code length:", len(code), "bytes;", sectors, "sectors")
    print("Image length:", len(image), "bytes")

if __name__ == "__main__":
    main()
