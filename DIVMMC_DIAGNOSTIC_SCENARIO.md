# DivMMC / ESXDOS diagnostic scenario

## Checkpoint — 2026-12-01

**Project:** `JTCyborg/Project131`  
**Branch:** `feature/divmmc-divide-esxdos`  
**ROM under test:** ESXDOS 0.8.9 (`0/Esxmmc089.bin`)  
**Disk image:** `ESXMMC.MMC` (unchanged)

### Verified

1. **SD SPI transfer completes.** For the observed CMD17 reads, the emulator consumes the complete 517-byte response: 512 data bytes, two CRC bytes, plus the response framing. The final two input reads advance from `RESPONSE=516/517` to `517/517`; after the second CRC byte SPI returns to `STATE=0`, and deselect reports `remaining=0`.
2. **MBR signature is present and read correctly.** The ROM reads `#3FFE=#55` and `#3FFF=#AA`, forming the expected `#AA55` signature.
3. **The first partition entry is examined.** At MBR buffer address `#3FBE`, the boot indicator is `#80`; at `#3FC2`, the partition type is `#0C` (FAT32 LBA). The ROM copies the partition parameters into its descriptor.
4. **The ROM continues with sector reads.** The current log shows CMD17 reads for LBA 0, 128, 129 and 8320. The reads complete with all 517 response bytes consumed. Sector 128 begins `EB 58 90`; sector 129 begins `52 52 61 41`; sector 8320 begins `45 53 58 4D 4D`.

### Conclusions / boundaries

- The present evidence rules out an incomplete SPI response as the cause in these observed transfers.
- The MBR signature and active partition entry are visible to ESXDOS 0.8.9; the ROM proceeds beyond MBR parsing.
- The log does **not yet prove** that FAT32 BPB validation, volume geometry interpretation, FAT access, root-directory lookup, or subsequent ESXDOS startup succeeds.
- No new source-code defect has been established from this checkpoint. No source patch or build/run claim is made here.
- Card selection is not the current investigation target.

### Next diagnostic stage

Continue from the first post-MBR volume-initialization path in `0/ESXMMC.asm` and correlate it with the CPU trace and subsequent CMD17 requests. Record and verify, in order:

1. The complete BPB fields read from the partition boot sector (bytes/sector, sectors/cluster, reserved sectors, FAT count, FAT size, total sectors, root cluster, FSInfo/backup-sector fields).
2. The exact branch/return taken after BPB validation, including register and flag values.
3. The first FAT and root-directory sector addresses requested by the ROM, and whether their full SPI responses are consumed.
4. The first concrete divergence between the ROM's expected state and the emulator trace.

**Current stop point:** MBR signature and first active FAT32-LBA partition have been recognized; the ROM has advanced to reads inside/associated with the partition. Investigation is now at FAT32 volume/BPB initialization, not card discovery or MBR signature detection.

## Checkpoint — BPB field trace added

**Commit:** `944fcc52a43bbe64eafa5d2fba2f481e64e14926`  
**File changed:** `divmmc.cpp` only.

Added a narrowly scoped diagnostic trace for CPU reads of the FAT32 BPB field area in the sector-128 buffer (`#2D0B–#2D59`). The trace is armed only after CMD17 for LBA 128 and emits `[DIVMMC] BPB-FIELD-READ` records with buffer address, BPB offset, physical SRAM page, byte value, bank, and PC. It is capped at 96 records per sector-128 read. This is instrumentation, not a behavioral fix; no SD protocol, card selection, ROM, or disk-image behavior was changed.

**Next run:** rebuild the emulator, boot with the same ESXDOS 0.8.9 ROM and unchanged image, then upload the new console log. The BPB trace will show which BPB offsets the ROM actually reads and their values. Do not treat this commit as a confirmed fix or claim a successful build/run until verified.


## Checkpoint — BPB trace compile/logging correction

**Commit:** `962cecf2c2ecdc63470b70c7dfa46efc6de55456` (`divmmc.cpp`).

Review of the newly uploaded run found no `BPB-FIELD-READ` records. Source inspection then found that the prior instrumentation referenced `divmmc_bpb_trace_active` and `divmmc_bpb_trace_reads` without declaring them, so that source revision could not compile as written. The trace variables are now declared in the file-local state, and the BPB log format string now uses a real newline escape rather than a literal backslash-n. This is a diagnostic instrumentation correction, not a functional SD/FAT fix. Rebuild from this commit before the next run; no successful build or runtime result is claimed.


## Checkpoint — FAT32 BPB validated; root-directory read reached

**Run evidence:** the latest split console log contains 28 `BPB-FIELD-READ` records. ESXDOS reads 512 bytes/sector, 8 sectors/cluster, 6164 reserved sectors, 2 FAT copies, 1,046,400 total sectors, 1014 sectors/FAT, root cluster 2, and FSInfo sector 1. The ROM then requests LBA 129 (partition start 128 + FSInfo sector 1) and LBA 8320. The latter is exactly the first data sector: 128 + 6164 + 2×1014 = 8320, matching root cluster 2. All observed CMD17 transfers consume all 517 response bytes, including CRC.

The log shows no CMD17 requests for the FAT starts (LBA 6292 or 7306); that is not itself an error because the root directory begins in data cluster 2 and its first cluster can be read directly. The log reaches the root-directory sector read but does not yet show which directory entries ESXDOS examines or why subsequent execution returns to the Spectrum ROM. No functional DivMMC defect is established from this run.

**Next diagnostic commit:** `e093232fffe93779494f9dd3d6d0d3d3d7e18f83` adds `[DIVMMC] ROOTDIR-FIELD-READ` for CPU reads in `#2600–#27FF`, armed only for CMD17 LBA 8320 and capped at 256 records. Rebuild and run the same ROM/image; upload the next split log. This is diagnostic instrumentation only, not a functional fix. Build/run success is not claimed.
