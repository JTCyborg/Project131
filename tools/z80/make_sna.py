#!/usr/bin/env python3
"""Wrap a raw Z80 program at 0x8000 in the emulator's 48K SNA format."""
import argparse
from pathlib import Path
import struct

HEADER_SIZE = 27
RAM_SIZE = 48 * 1024
LOAD_ADDRESS = 0x8000
RAM_BASE = 0x4000
STACK_ADDRESS = 0xBFFE
ENTRY_ADDRESS = 0x8000

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    code = args.binary.read_bytes()
    if not code:
        raise SystemExit("Z80 binary is empty")
    if len(code) > 0xC000 - LOAD_ADDRESS:
        raise SystemExit("Z80 binary does not fit in the 8000h-BFFFh snapshot area")

    header = bytearray(HEADER_SIZE)
    header[19] = 0
    header[20] = 0
    struct.pack_into("<H", header, 17, 0x5C3A)  # ROM system-variable base for RST 10h printing
    struct.pack_into("<H", header, 23, STACK_ADDRESS)
    header[25] = 1
    header[26] = 0

    ram = bytearray(RAM_SIZE)
    code_offset = LOAD_ADDRESS - RAM_BASE
    ram[code_offset:code_offset + len(code)] = code
    struct.pack_into("<H", ram, STACK_ADDRESS - RAM_BASE, ENTRY_ADDRESS)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(header + ram)
    size = args.output.stat().st_size
    if size != 49179:
        raise SystemExit(f"Invalid SNA size: {size}, expected 49179")
    print(f"[OK] {args.output} ({size} bytes), entry={ENTRY_ADDRESS:04X}h")

if __name__ == "__main__":
    main()
