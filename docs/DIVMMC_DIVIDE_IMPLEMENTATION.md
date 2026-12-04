# DivMMC / DivIDE implementation plan (Project131)

Target branch: `feature/divmmc-divide-esxdos`
Base: `feature/atm-zxbus-486-expansion`

## Scope

Implement DivMMC and validate/complete the existing DivIDE implementation as independent storage interfaces. Keep the existing ATM710 + ATM2 profile and ZXBus runtime unchanged.

## Existing DivIDE baseline

The emulator already defines `IDE_DIVIDE` in `emul.h`, parses `[HDD] SCHEME=DIVIDE` in `config.cpp`, and decodes the DivIDE ATA register/data ports in both input and output paths in `io.cpp`. Those paths route through the shared `ATA_PORT` implementation in `hdd.cpp`, which already handles disk images, ATA registers, sector transfers, and LBA modes.

Therefore DivIDE work is a conformance/validation task, not a second ATA implementation:
- verify the port decode and 16-bit data-byte sequencing against the target DivIDE interface;
- verify master/slave and reset/control behavior;
- exercise IDENTIFY, READ SECTORS, WRITE SECTORS, status/error and boundary cases;
- document supported image formats and read-only handling;
- avoid changing the shared ATA engine unless a reproducible DivIDE-specific defect is found.

## DivMMC implementation

DivMMC is a separate device and must not be implemented by reusing the ATA register path.

Required components:
1. DivMMC control register at port `#E3`: CONMEM, MAPRAM and RAM bank selection.
2. 8 KiB esxDOS ROM window and 8 KiB DivMMC RAM window in the lower 16 KiB, with MAPRAM write-protect/boot-ROM semantics.
3. M1/opcode-fetch automapping and unmapping triggers required by esxDOS. Ordinary memory reads are not a substitute for M1 tracking.
4. SD/MMC SPI interface (CS and data/clock ports), command/response state machine, 512-byte sector reads/writes and image-backed media.
5. Configuration, reset/eject behavior, and diagnostic logging.
6. esxDOS ROM and FAT image provisioning documented separately from the emulator's device logic.

## ATM710 integration constraints

ATM710 uses four independently selected 16 KiB windows through `comp.pFFF7[]`; `set_banks()` currently computes the active `bankr[]`/`bankw[]` pointers. DivMMC mapping must be layered as a reversible overlay over that mapping, not by rewriting the ATM page registers or replacing the underlying bank pointers permanently. When DivMMC is disabled, the original ATM710 mapping must be restored exactly.

The implementation must preserve the configured profile:
```ini
[MISC]
HIMEM=ATM710
RAMSize=1024
[ROM]
ROMSET=ATM2
```

## Acceptance sequence

- Build x86 Debug with the existing Project131 build script.
- Re-run the established ZXBus handshake and bidirectional transfer tests unchanged.
- DivIDE: ATA IDENTIFY, sector read, sector write/readback, reset, no-media and out-of-range tests.
- DivMMC: #E3 register read/write, each RAM bank, CONMEM/MAPRAM mapping and restoration, automap triggers, SD init/read/write, image eject/reinsert.
- esxDOS: boot from the selected DivMMC or DivIDE medium and verify directory/file operations.

No claim of successful build or hardware validation is made until the local emulator is built and these tests are run.

## Implemented in the first code pass

- Added `divmmc.cpp/.h` as a standalone device module.
- Added ATM710-only enable switch: `[DIVMMC] Enabled=1`.
- Added optional esxDOS ROM path: `[DIVMMC] ROM=esxdos.rom` (exactly 8 KiB; invalid/missing ROM reads as 0xFF).
- Added optional raw SD image path: `[DIVMMC] Image=esxdos.mmc`.
- Added #E3 CONMEM/MAPRAM/bank control.
- Added a reversible memory overlay for 0000-3FFF: 8 KiB ROM or MAPRAM bank 3 at 0000-1FFF, selected 8 KiB RAM bank at 2000-3FFF.
- Added pre/post M1 hooks so automap state changes after the triggering opcode fetch, not before it. Trigger addresses: 0000, 0008, 0038, 0066, 04C6, 0562 and 3D00-3DFF; unmap addresses: 1FF8-1FFF.
- Added basic SPI handling on #E7/#EB and raw-image commands CMD0, CMD8, CMD55/ACMD41, CMD58, CMD9/CMD10, CMD13, CMD16, CMD17 and CMD24. Sector writes are bounded to the existing image size.

## Current limitations — not yet a complete esxDOS-compatible card

- Multi-block CMD18/CMD25 and several optional SD commands are not implemented.
- CRC is ignored; write busy timing is simplified.
- No local MSVC build or runtime validation has been performed yet.
- Classic DivIDE ESXDOS memory/ROM mapping is now selected by `[HDD] SCHEME=DIVIDE`; its ATA path continues to use the existing shared engine.

Suggested initial configuration for an isolated test (paths are relative to the emulator working directory unless absolute paths are supplied):

```ini
[DIVMMC]
Enabled=1
ROM=esxdos.rom
Image=esxdos.mmc
```

Keep the existing ATM profile unchanged. Do not enable this on the primary working branch until the new branch builds and the ZXBus regression tests pass.


## Classic DivIDE + esxDOS integration

When `[HDD] SCHEME=DIVIDE` is selected, Project131 now activates the classic
DivIDE memory interface independently of the DivMMC SD path:

- `[DIVIDE] ROM` selects the exact 8 KiB esxDOS DivIDE firmware image. The
  repository's `x32/esxdos-0.9.0-divide.bin` is loaded by default when the emulator runs from `x32`.
- The DivIDE memory window is the standard 8 KiB ROM at `0000-1FFF` and
  8 KiB RAM at `2000-3FFF`; the original DivIDE exposes four 8 KiB RAM banks.
- Writes to `#E3` control CONMEM, sticky MAPRAM and the two-bit RAM bank.
  The existing M1 automapper handles the standard entry, 3Dxx and off-area
  triggers.
- IDE register/data accesses continue through the existing DivIDE port decode
  and shared ATA engine. Disk images are configured only by `[HDD]` keys
  (`Image0`, `Image1`, CHS/LBA and read-only flags). No SD/MMC image is used
  for DivIDE.
- Selecting `SCHEME=DIVIDE` takes ownership of the shared 8 KiB firmware/RAM
  overlay; the DivMMC SD interface is not simultaneously activated. Other HDD
  schemes are unchanged.

Example:

```ini
[HDD]
Scheme=DIVIDE
Image0=c:\Temp\trdos\2\NewDisk.hdf
Image1=
HD0RO=0

[DIVIDE]
ROM=c:\Temp\\trdos\\131\\0\\esxdos089\\Esxide.bin
EPROM=0
```

For the current Project131 test setup, the configured files are `c:\Temp\\trdos\\2\\NewDisk.hdf` and `c:\Temp\\trdos\\131\\0\\esxdos089\\Esxide.bin`. The ROM image must be exactly 8192 bytes. Build and runtime verification are
still required on the user's Windows build; this change does not claim that an
esxDOS boot or ATA read/write test has already passed.
