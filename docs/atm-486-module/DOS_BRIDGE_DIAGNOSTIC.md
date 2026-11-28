# Project131 DOS bridge diagnostic

`BRGTEST.COM` is a read/write diagnostic for the first PCem ISA bridge adapter. It is a standalone 16-bit DOS `.COM` program, not the resident `BRIDGE.SYS` driver.

## Build

From the repository root run `tools\dos\build_brgtest.bat`. The script uses NASM from PATH or `C:\msys64\ucrt64\bin\nasm.exe`. Output: `build\BRGTEST.COM`. Copy it to the DOS guest disk and run it.

## Current hardware defaults

- ISA I/O base: `0x300`
- ID/version: `0x30A–0x30D` (ASCII `ZXB`, version 1)
- bank selector: `0x309`
- memory aperture: PC physical address `0xD0000`, segment `D000h`
- aperture size: 64 KiB; 16 banks cover the adapter's 1 MiB local RAM.

If the bridge configuration is changed, update `IO_BASE` and `MEM_SEGMENT` in `tools/dos/brgtest.asm` and rebuild.

## Test sequence

1. Verify the four-byte device ID/version.
2. Send CONTROL_RELEASE and verify STATUS_READY.
3. Select banks 0 through 15 and read the selector back.
4. Write a deterministic pattern to all 65536 bytes in each bank.
5. Read back and verify all 65536 bytes.
6. Return the bank selector to zero.

A successful run prints PASS. A mismatch exits with DOS errorlevel 1. The utility writes the entire 1 MiB bridge-local test RAM; do not run it while another bridge client owns or uses that memory.

## Scope

This verifies only PCem's local ISA I/O and memory aperture. It does not prove sharing with Spectrum, exercise physical ZXBus signals, or replace the future resident DOS driver. The adapter has no bus-conflict detector; choose non-conflicting I/O and memory ranges in PCem configuration.
