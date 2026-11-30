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
