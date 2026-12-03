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


## Checkpoint — root-directory data-read trace refined

**Commit:** `e565b8c938a43ab27eb3f937b71c5f1c33edf43f` (`divmmc.cpp`).

The latest run confirms the first root-directory entry begins with `ESXMMC` and has attribute byte `0x08` (volume-label entry). However, the previous `ROOTDIR-FIELD-READ` trace also captured opcode fetches from code executing in the same address range; those fetches exhausted the 256-record cap before the directory scan could be observed. The trace now excludes opcode fetches when `cpu.pc == address`, records data-read CPU registers, and allows up to 512 samples. This is diagnostic-only; no SD/FAT behavior is changed.

**Next run:** rebuild from `e565b8c938a43ab27eb3f937b71c5f1c33edf43f` and repeat with the same ESXDOS 0.8.9 ROM and unchanged card image. Inspect `ROOTDIR-DATA-READ` records to determine whether the ROM advances beyond the volume-label entry and what it reads from subsequent 32-byte directory entries. No functional fix or successful build/run is claimed.


## Checkpoint — root-directory trace filtered by SRAM page

**Commit:** `7d4f35a5839710238f127473cd90b8165422061c` (`divmmc.cpp`).

The latest log shows that root-directory data is read from SRAM page 1, while the misleading sequential reads at `#2686–#26E9` come from page 0, where executable code occupies the same CPU address range. The prior `cpu.pc != address` heuristic did not exclude these opcode fetches. The trace now records only page-1 reads in `#2600–#27FF`; this isolates the directory buffer. Diagnostic-only change; no emulated SD/FAT behavior changed.

**Next run:** rebuild from `7d4f35a5839710238f127473cd90b8165422061c` and rerun the same ESXDOS 0.8.9 ROM and unchanged card image. Inspect `ROOTDIR-DATA-READ` for the first entry and subsequent 32-byte entries. No functional fix or build/run claim is made.


## Checkpoint — FAT32 root volume label found

**Run evidence:** the latest split log (part 2) contains the CMD17 read for LBA 8320 and page-1 reads from the root-directory buffer at `#2600`. The first directory entry has the short name `ESXMMC     ` and attribute `08h` (volume label).

**ROM source correlation:** in `0/ESXMMC.asm`, `sub_1030` at `#1030` explicitly searches for the volume label: it sets the filename mask to `*`, sets the attribute selector to `08h`, and calls `sub_1486`. The directory scanner at `#14C0–#14D1` reads the first entry name and attribute; the attribute is `08h`, so this entry matches. On return, `sub_1030` passes the entry name to `COPYFN` at `#104D`, which reads `ESXMMC` from the directory buffer. The observed reads at `#2600–#2607` are consistent with copying the six visible characters and detecting the trailing space.

**Conclusion:** the absence of reads at `#2620` and later entries is expected in this phase. This routine is finding the volume label, not enumerating ordinary files. The latest evidence confirms that the root-directory sector is read, the first volume-label entry is recognized, and the label is copied. It does not yet prove ordinary file lookup/open, file data reads, or complete ESXDOS startup. No functional emulator defect is established by this trace.

**Next stage:** trace the code immediately after `sub_1030` in the FAT32 initialization path, including root-directory initialization and the first subsequent ordinary directory/file lookup. For that lookup, capture the requested 8.3 mask, attribute filter, all 32-byte entries actually examined, branch/return state, and any subsequent FAT/data-sector requests. Keep the existing page-1 filter; do not infer a directory-scan failure from the current volume-label-only trace.

## Diagnostic instrumentation — post-root FAT32 initialization

Commit `e601e3fe` adds read-only tracing in `divmmc.cpp`. After CMD17 reads root-directory sector LBA 8320, the trace records CPU memory reads while the ESXDOS ROM PC is in `#0E87–#16FF`, covering the remaining FAT32 volume setup, volume-label handling, and early path/directory lookup routines. Each record includes CPU address, SRAM page/offset, value, PC, registers and stack pointer; output is capped at 1024 records. Existing `ROOTDIR-DATA-READ` remains page-1-only.

This is diagnostic instrumentation only: it does not alter ROM execution, SD protocol, sector contents, or filesystem state. Build the emulator and repeat the same ESXDOS 0.8.9 startup. Inspect `FS-INIT-MEM-READ` in chronological order together with subsequent `SD CMD17-DATA` records. The goal is to identify the first branch/return after the volume-label lookup and any first FAT/data-sector request. This trace has not yet been built or run by the assistant.


## Checkpoint — volume-label lookup completed; ROM return path is next

**Run evidence (2026-12-01):** the latest split console log shows CMD17 for root-directory LBA 8320 completing with the full 517-byte response consumed. The root-directory buffer is read from SRAM page 1. ESXDOS reads the first entry name `ESXMMC`, then its attribute byte `08h`. The ROM source confirms that `sub_1030` searches specifically for a volume-label entry (attribute `08h`), and `COPYFN` at `#104D` copies the label. This lookup succeeds; absence of reads from later directory entries is expected for this volume-label search.

**ROM control flow:** the caller at `#0E6D` calls FAT32/BPB initialization `sub_E87`; its success path at `#0F87–#0F94` performs cluster/FSInfo setup, initializes the current directory (`sub_1074`), finds/copies the volume label (`sub_1030`), clears carry with `OR A`, and returns. The caller then resumes at `#0E70`. The existing `FS-INIT-MEM-READ` trace records SRAM reads but does not record instruction fetches from the DivMMC ROM, so it cannot by itself prove the exact instruction/return path or the later automap exit.

**Diagnostic code:** commit `8e17d0efbfff9d6a0ddd314444964477101c0b7d` adds `FS-INIT-ROM-READ` records in the ROM-read path for addresses `#0D80–#0F94`, armed by the root-directory LBA-8320 read and capped at 768 records. Each record includes fetched ROM byte, address, PC, registers, selected SRAM bank, CONMEM and automap state. This complements (and does not replace) the existing SRAM data trace. A follow-up commit fixes the log newline escape.

**Next run:** rebuild the emulator from the latest branch commit and repeat with the same ESXDOS 0.8.9 ROM and unchanged image. Send the split console log. Inspect `FS-INIT-ROM-READ` chronologically around `#0F8D–#0F94`, the caller return at `#0E70–#0E73`, and the subsequent ROM/API activity and automap transition. This is diagnostic instrumentation only; no SD/FAT behavior is changed. No successful build/run is claimed.


## Checkpoint — FAT32 init returns successfully; trace the caller to automap exit

**Run evidence (2026-12-01, latest split log):**

- The ROM fetches `#0F93=B7` (`OR A`) and `#0F94=C9` (`RET`). The caller then fetches `#0E70=FD`, `#0E71=7E`, `#0E72=01`, `#0E73=C9`, i.e. `LD A,(IY+1)` followed by `RET`.
- At the `#0E73` fetch, `A=#81` and `F=#44`; Carry is clear. The FAT32 initialization routine therefore returns through its success path, and the caller returns the descriptor status byte `#81`.
- Execution continues after that return. The log shows subsequent DivMMC ROM code at `#0E31–#0E5C`, calls to the `RST 30h` service, descriptor/SRAM writes, and repeated bank-control writes. The log later records automap exits at `#1FFA` followed by re-entry at `#3D82`; the final exit is followed by Pentagon ROM switches back to the system ROM.
- Thus the failure is **not** at BPB validation, volume-label lookup, `sub_E87`'s return, or the `#0E70` success-status load. The precise caller/ESXDOS path that eventually reaches the automap exit is not yet isolated. No functional emulator defect is established.

**Diagnostic correction:** the previous `FS-INIT-ROM-READ` trace mixed instruction-stream fetches with indirect ROM data reads and its 768-record cap was consumed before the exit path. Commit `84a32006d4d4391b7c9f91395049cff38b5bce20` changes this to `FS-INIT-ROM-FETCH`: it records only reads where the Z80 PC has advanced to `address+1`, across the DivMMC ROM window, with a 2048-record cap. Commit `cb860efa62a256117cd571e1de07ebf3b007cc38` fixes the trace line-ending escape.

**Next run:** rebuild the emulator from the latest branch commit, repeat with ESXDOS 0.8.9 and the unchanged `ESXMMC.MMC`, then upload the split log. Inspect the final `FS-INIT-ROM-FETCH` records before each `AUTOMAP-CLEAR ... EXIT=1FFA`, together with the preceding `RST 30h` calls, SRAM writes, and bank-control events. This remains diagnostic-only; no SD/FAT behavior was changed, and no build/run success is claimed.


## Checkpoint — bank switching and repeated automap transitions decoded

**Latest run evidence (2026-12-01):**

- The ROM fetch trace continues beyond FAT32 initialization into the descriptor/device-registration path at `#0E31–#0E5C`.
- The repeated `CONTROL value=00/01` writes are explained by the ROM source, not evidence of an emulator fault:
  - `#0633–#0654` is `PAGECOPY3`. It reads the current memory-page registers at `#3DF8`, maps the source page through port `#00E3`, copies one byte, maps the destination page, and repeats.
  - `#066D–#067F` is the related 127-byte copy routine (`RCOPY127A`), which likewise switches source/destination pages using port `#00E3`.
- Thus the observed bank 0/1 toggles are expected for these copy routines.
- `#0E53–#0E5C` and nearby code call the `RST 30h` service interface. The repeated `AUTOMAP-CLEAR EXIT=1FFA` / `AUTOMAP-SET TRIGGER=3D82` pairs occur around those service returns. They are not, by themselves, proof of an unexpected automap loss.
- The run ends with Pentagon ROM transitions `SOS → 128 → SOS`, then an automap clear at `#1FFB`. The current trace does not yet identify which higher-level caller requested this handoff or whether it is the intended ESXDOS exit path.

**Current conclusion:** SD/SPI, MBR, FAT32 BPB/root-sector processing and volume-label initialization have passed the observed stages. The bank toggles are explained by the ROM's page-copy routines. No DivMMC functional defect is proven by this log.

**Diagnostic extension:** commit `84a32006d4d4391b7c9f91395049cff38b5bce20` introduced instruction-fetch-only tracing; commit `cb860efa62a256117cd571e1de07ebf3b007cc38` fixed its newline. The trace limit is now raised from 2048 to 8192 fetches so the next run can retain the ROM instruction stream through the final system-ROM handoff.

**Next run:** rebuild from the latest branch commit, repeat with ESXDOS 0.8.9 and the unchanged `ESXMMC.MMC`, then upload the split log. Inspect the instruction fetches and `RST 30h` service sequence immediately before the final `PENTAGON-ROM-SWITCH` events and `AUTOMAP-CLEAR EXIT=1FFB`. No functional SD/FAT or paging behavior was changed; no build/run success is claimed.


## Checkpoint — BOOT_ERR entry identified: BOOT_SKIP path

**Run evidence (2026-12-01, latest uploaded split log, divmmc_console.part003.txt):**

The ROM does **not** enter BOOT_ERR through the LOAD_ESX failure branch at $0213, and it does not fall through from BOOT_START at $0260. The trace identifies the third route:

1. At $011B–$0120, the ROM reads (#2D42)=AA. This is the boot-initialized marker written by BOOT_INIT at $016F–$0171; therefore JR NZ,BOOT_INIT at $0120 is not taken.
2. At $0122–$0126, it reads keyboard row 7Fh from port FEh. The value remains 7Fh; bit 0 (SPACE) is high. RRA therefore sets Carry.
3. At $0127, JP C,BOOT_SKIP is taken. The trace then executes $0262 (CALL loc_2686), $0265 (AND 2), and $0267 (CALL NZ,byte_24B4+1B8h), before falling through directly into BOOT_ERR at $026A.
4. At $0275–$0278, KBD_SPACE reads 7Fh again; RRA sets Carry and RET C returns immediately. The routine then executes $026D: LD HL,1, $0270: JP JUMP2ZX, and $1FFB: JP (HL), transferring control to $0001 (ZX BASIC).

**Conclusion:** the observed black-screen-to-BASIC transition is explained by the ROM's explicit BOOT_SKIP decision: marker #2D42=AA says initialization has already occurred, and the sampled SPACE key bit is high, so $0127 branches to $0262 and then into BOOT_ERR. This run does not support blaming LOAD_ESX/OPENFILE or the FAT32 mount path for this particular BOOT_ERR entry.

**Important distinction:** this identifies the immediate condition and exact branch into BOOT_ERR; it does not yet explain why execution reaches the BOOT decision sequence at $0110 again after the preceding ESXDOS/device activity. That upstream control-flow transition remains the next investigation target. In particular, correlate the earlier RST 30h service return, the $1FFA automap exit / $3D82 re-entry, and the subsequent execution at $0110. Do not change SD/FAT logic, SRAM clearing, or the boot marker based on this finding alone.

**Next diagnostic stage:** trace the control transfer that enters $0110 (including the preceding PC, stack contents at SP, and source mapping) and establish whether it is an intended return/restart or a corrupted return caused by the preceding ROM/SRAM mapping sequence. Keep the existing ROM-fetch trace and add a narrow trace of control-flow changes/stack return targets around the transition into $0110. No functional fix, build success, or runtime success is claimed.


## Temporary bypass — BOOT_ERR

Commit d346aeeea816f3cd638fc359f95ec222c112aed7 adds a one-shot emulator-side diagnostic stub in divmmc.cpp. It triggers only on the opcode fetch at ROM address $026A (BOOT_ERR entry), logs the register/stack state, consumes that fetch as NOP, and sets PC=$0215. This skips the BOOT_ERR keyboard wait and jump to ZX BASIC, resuming at the normal continuation immediately after the LOAD_ESX error branch. The stub does not patch ESXDOS ROM bytes, does not alter SD/FAT state, and does not change the earlier BOOT_SKIP decision. It is temporary and intended only to expose the next stage of execution. Expected log marker: [DIVMMC] BOOT_ERR STUB. Build/runtime behavior remains unverified until the user rebuilds and runs this commit.


## Diagnostic instrumentation — one-shot Z80 control-flow trace

**Commit:** `b7368a6787f546a82af3be3117c5eab676beeaba` (`z80_main.inl`).

Added a one-shot trace of Z80 control-transfer instructions. It arms on the first DivMMC-enabled fetch at `PC=#0010` (the ESXDOS/DivMMC entry vector) and records conditional/unconditional `JR`, `DJNZ`, `JP`, `CALL`, `RET`, `RST`, `JP (HL/IX/IY)`, `RETN/RETI`, and repeating block instructions. Each `[DIVMMC] FLOW` record contains the instruction address/opcode, actual post-instruction `NEXT` address, fetch source, pre/post registers, stack return word, and DivMMC-enabled state. The trace ends if execution reaches `PC=#0001` (ZX BASIC fallback), or after 32,768 branch records. It does not modify CPU state, paging, SD transfers, ROM contents, or execution timing beyond diagnostic output.

**Next run:** rebuild the emulator from this commit and perform one hardware reset with the same ESXDOS 0.8.9 ROM and SD image. Upload the complete console log (all split parts). The relevant records are `FLOW-BEGIN`, chronological `FLOW` lines, and `FLOW-END`. This is instrumentation only; no build or runtime success is claimed. Once the full path and failing transfer are identified, remove this temporary trace.


## Event: full execution trace identifies the SD initialization stall

**Log commit:** `dc2fc42` (8 split parts; `divmmc_console.part001.txt`–`part008.txt`).
**Confirmed source:** `0/ESXMMC.asm` (ESXDOS 0.8.9 disassembly), `divmmc.cpp`.

1. The handoff itself is working: DivMMC entry `PC=#0010` jumps to `#0856`; the RST 18 path goes through `#0018 -> #0CCD -> #1FFA`, and the return reaches the caller at `#0010`. Execution then continues in RAM at `#15F2`. This is not the point where execution breaks.
2. ESXDOS reaches SD initialization and issues **CMD58 (READ_OCR)**: `PC=#1D3D`, `A=#7A`, argument `00000000`. The command is logged for card 0, selected as the active card.
3. The command's R1 response is `#00`. ESXDOS then reads the four OCR bytes in `SD_CMD_R7` using four calls to `SD_R1` (`#1E09`, `#1E0D`, `#1E11`, `#1E15`).
4. The emulator's CMD58 response queue in `divmmc.cpp` is six bytes: NCR `FF`, R1 `00`, then OCR `80 FF 80 00` for this non-high-capacity card. The log confirms the first three OCR reads are returned as `80`, `80`, `00`; the OCR byte `FF` is skipped.
5. The reason is in the ROM helper `SD_R1` at `#1E58`: `IN A,(SPI)`; `CP #FF`; `RET NZ`; `DJNZ #1E58`; `DEC C`; `JR NZ,#1E58`. It treats every `#FF` as “no response”, even when `#FF` is a legitimate byte inside the fixed-length OCR payload. The fourth `SD_R1` call therefore waits for a fifth non-`FF` byte that does not exist in the response.
6. The flow trace reaches its 32,768-record cap while still in this loop: `PC=#1E5C`, `A=#FF`, `BC=#2403`, return address `#1E18`. This is a diagnostic output cap, not evidence that the ROM reached BASIC or reset.

**Current diagnosis:** the observed stall is caused by the interaction between the ESXDOS 0.8.9 `SD_R1` polling helper and the emulator's CMD58 OCR payload. The SD response is present; the helper consumes the legitimate `FF` OCR byte as if it were idle fill and then waits beyond the end of the response. Do not change DivMMC automapping or the `#0010` handoff on the basis of this run.

**Next fix decision:** preserve the SD protocol response and correct the ROM-side fixed-length OCR read semantics if the ROM implementation is under our control. If the ROM binary must remain bit-exact, isolate this compatibility issue before altering the emulated card's OCR bytes; changing a valid OCR byte to avoid `FF` would be a compatibility workaround, not a faithful SD-card response.


## Checkpoint — ESXDOS 0.8.9 boot-file sequence reviewed against the extracted SYS directory

**Review date:** 2026-12-02  
**ROM disassembly:** `0/ESXMMC.asm` (ESXDOS 0.8.9)  
**Card file tree:** `0/esxdos089/SYS/`

### Actual startup sequence in the ROM

The cold-start path at `#01E3–#026A` performs these operations:

1. Calls `DEV_MMC` for device IDs `80h` and `88h` (`#01E3–#01EA`).
2. Calls `GETDRVS` to enumerate and mount devices (`#01F3`).
3. Opens and loads `/SYS/ESXDOS.SYS` (`LOAD_ESX`, `#0205–#0213`):
   - page 0, destination `#2000`, requested length `#07FB` = 2043 bytes;
   - page 1, destination `#3000`, requested length `#07FF` = 2047 bytes;
   - total requested: 4090 bytes.
4. Calls `loc_26E9`, then opens `/SYS/RTC.SYS` and requests 256 bytes at `#2700` (`LOAD_RTC`, `#0218–#0227`, routine at `#0585`).
5. Opens `/SYS/NMI.SYS` and requests `#0E00` = 3584 bytes at `#2F00` (`LOAD_NMI`, `#022A–#0233`).
6. If the RAM-size conditions permit, opens `/SYS/BETADISK.SYS`, requests `#1C00` = 7168 bytes at `#2000` in SRAM page 3, and calls its initializer on successful load (`#0238–#024C`).
7. Continues to `BOOT_START` / `BOOT_SKIP` logic. The ROM can return to the ZX system ROM through `JUMP2ZX` at `#1FFB`; that transfer alone does not prove that the preceding file reads failed.

The system filename builder at `#0302–#032E` constructs names under `/SYS/`. These are system-file loads, not a general scan or automatic launch of every file on the card.

### Comparison with the checked-in SYS files

| File in `0/esxdos089/SYS` | Repository size | ROM requested size | Observation |
|---|---:|---:|---|
| `ESXDOS.SYS` | 4090 | 4090 | Exact size match |
| `RTC.SYS` | Not present in the listed SYS directory | 256 | Expected open failure unless supplied elsewhere on the actual card |
| `NMI.SYS` | 3539 | 3584 | File is 45 bytes shorter than the requested read |
| `BETADISK.SYS` | 2233 | 7168 | File is 4935 bytes shorter than the requested read |

The read API is invoked with the requested length in `BC` (`RST 08h; db 9Dh`). The disassembly does not show a comparison of the returned byte count against the requested length after these reads. Therefore the requested length must not be reported as proof that the same number of file bytes was actually read. The emulator trace should record both requested and returned `BC`, the destination page/address, and the actual bytes transferred.

The RTC open failure is not an immediate branch to `BOOT_ERR`: the caller prints the status and proceeds to the NMI stage. The NMI status is followed by a conditional branch at `#0236`; its exact runtime outcome must be established from the CPU trace and flags, not inferred from the file listing alone. BETADISK is conditional on the RAM-size checks.

### Important scope correction

`TRDBOOT.BIN` (15360 bytes in the extracted tree) is **not referenced by name in this DivMMC ROM startup sequence**. This ROM's startup list is ESXDOS.SYS, RTC.SYS, NMI.SYS, and conditionally BETADISK.SYS. A separate command, loader, or later boot stage would have to open and execute TRDBOOT.BIN; its presence in `/SYS` does not mean this ROM automatically launches it.

The extracted GitHub directory listing and file sizes do not, by themselves, map the CMD17 LBA sequence to filenames. That requires parsing the actual FAT image's directory entries and cluster chains, then correlating those LBAs with the read trace.

### Relation to the runtime logs

A successful `CMD17 / RESULT=OK` proves that the emulator's sector-read operation completed; it does not alone prove that ESXDOS opened a named file, received its full contents, or copied those bytes to the intended SRAM destination. Conversely, visible file-loading messages are evidence that the ROM reached its loading routines, but the log still needs filename/open/read-result/destination records to prove each transfer.

Do not merge the older CMD58/OCR-stall checkpoint above with later runs that show CMD41 initialization and CMD17 sector reads. They are separate run observations. For the latest run, use its own split-log evidence and establish the first failing file/API operation rather than carrying forward the older CMD58 diagnosis.

### Next diagnostic actions

1. Trace API `9Ah` (open): capture the complete UFN/path, result flags, and descriptor.
2. Trace API `9Dh` (read): capture requested `BC`, returned `BC`, destination `HL`, active SRAM page, and actual data written.
3. For each file, compare the actual read byte count with the file size and the ROM's requested count.
4. Parse the actual `ESXMMC.MMC` FAT32 image and map each logged LBA to the directory entry and cluster chain.
5. Trace the branch and flags at `#0233–#0236`, then the later boot/handoff path. Do not change SPI or FAT behavior without identifying a concrete divergence.

**Status:** source-level startup sequence and size mismatches are documented. No emulator fix, successful rebuild, or successful full boot is claimed by this checkpoint.


## Checkpoint — TBBlue FAT16 image validated; runtime sector reads correlated

**Review date:** 2026-12-03  
**Image checked locally by the user:** `tbblue.mmc` (67,108,864 bytes / 64 MiB).  
**Runtime log:** `divmmc_console.part001.txt`–`divmmc_console.part009.txt` on `feature/divmmc-clean-rewrite`.

### Image structure confirmed from the actual `tbblue.mmc`

- MBR signature: `55AA`.
- One partition: type `04`, start LBA 2048, length 129024 sectors; the other three entries are empty.
- Partition boot sector at absolute LBA 2048: jump `EB 3C 90`, OEM `mkfs.fat`, signature `55AA`.
- BPB identifies FAT16: 512 bytes/sector, 4 sectors/cluster (2048-byte clusters), 4 reserved sectors, 2 FATs, 128 sectors/FAT, 512 fixed-root entries, 129024 total sectors, volume label `TBBLUE`.
- Relative layout: reserved sectors 0–3; FAT1 4–131; FAT2 132–259; fixed root directory 260–291; data area starts at sector 292. Absolute root-directory start is LBA 2308.
- FAT1 and FAT2 compare byte-for-byte identical.
- Root directory contains BIN, DOCS, SYS, TMP, ESXIDE.BIN, ESXMMC.BIN, ESX089.NFO, ESXIDE.TAP, ESXMB03.TAP, ESXMMC.TAP, README.TXT.
- `/SYS` contains BDIR.KO, BETADISK.SYS, BFILE.KO, ERRMSG.KO, ESXDOS.SYS, NMI.SYS, NMI_HELP.SCR, TAPE.KO, TRDBOOT.BIN, TRDOS54T.KO, VDISK.KO, and CONFIG. `RTC.SYS` is absent.
- All reported non-directory SYS file FAT chains terminate correctly, have no loops/free/bad/reserved entries, and have enough clusters for the directory file size. The two FAT copies are identical.

### FAT-to-runtime LBA correlation

The runtime log records successful CMD17 sector fetches for the same FAT16 layout. The relevant absolute LBAs map as follows:

| File / structure | FAT16 location | Runtime CMD17 reads |
|---|---|---|
| MBR | LBA 0 | 0 |
| Partition boot sector | LBA 2048 | 2048 |
| FAT1 | LBA 2052 onward | 2052 |
| Fixed root directory | LBA 2308–2309 | 2308, 2309 |
| SYS directory | LBA 2600 onward | 2600 |
| ESXDOS.SYS, cluster chain 76–77 | LBA 2636–2643 | 2636–2643 |
| NMI.SYS, cluster chain 78–79 | LBA 2644–2651 | 2644–2650 |
| BETADISK.SYS, cluster chain 72–73 | LBA 2620–2627 | 2620–2624 |

The CMD17 records in parts 008–009 report `RESULT=OK IDLE=0`. The file-data read lengths visible from the requested files are consistent with their actual file sizes: ESXDOS.SYS 4090 bytes (8 sectors), NMI.SYS 3539 bytes (7 sectors), BETADISK.SYS 2233 bytes (5 sectors). This is a strong mapping between the image's FAT16 metadata and the sectors requested by the ROM.

**Limit of this evidence:** `SD-READ RESULT=OK` is emitted after the emulator's host-side `read_sector()` succeeds and the 512-byte block is queued. It does not prove that the Z80 consumed all bytes correctly or that the file API copied the expected number of bytes to the correct SRAM page/address. No API-level open/read return-count trace is present in these log parts.

### Image identity and stale auxiliary trace

The main uploaded split console log's reset line in `divmmc_console.part001.txt` reports `CS0=131072 sectors`, which is 64 MiB, but does not print the image filename. The user identifies this run as the `tbblue.mmc` run. Its sector sequence (partition at LBA 2048, root at 2308, SYS at 2600, file data at 2620/2636/2644) matches the locally inspected TBBlue FAT16 layout.

A separate auxiliary file, `divmmc_exec_trace.txt`, starts with `Image=C:\\Temp\\trdos\\131\\ESXMMC.MMC image_open=1 sectors=1048576` (512 MiB). This is a different/stale run artifact and must **not** be presented as the image identity or capacity of the current nine-part console log. Its path and capacity conflict with the current main log and TBBlue image. Keep the two artifacts separate. The main log's LBA pattern corroborates TBBlue FAT16; the exact filename is user-confirmed rather than printed in that main log. Do not request another run merely to repeat the FAT checks.

### Current boot-flow evidence

The latest split log ends with execution at `PC=#0260` (`JR BOOT_ERR`) and then `#026A`, `#026D`, `#0270`, `#1FFB`, finally jumping to `#0001` (ZX BASIC). This is the `BOOT_START` fall-through path at `#0260`, not the earlier previously documented `BOOT_SKIP` path at `#0127 -> #0262`. Do not carry the old BOOT_SKIP explanation into this run.

The ROM startup sequence still calls:
- `LOAD_ESX` at `#020B`;
- `LOAD_RTC` at `#0224` (the file is absent in this image);
- `LOAD_NMI` at `#0230`;
- conditional `LOAD_BETA` at `#0244`.

The sector log shows reads for ESXDOS.SYS, NMI.SYS and BETADISK.SYS, but no RTC.SYS data read. The log does not currently prove the exact API open/read result, returned byte count, destination page/address, or the branch flags at `#0233–#0236`. Therefore do not infer from CMD17 success alone that each file was successfully loaded or initialized.

### SPI trace coverage limitation and next investigation

The current `divmmc_rewrite.cpp` logs only the first 8192 `SPI-BYTE` events and first 512 `SPI-IO` events globally. In the uploaded run, the 8192-byte trace budget is consumed while the ROM polls at `PC=#1E5A`; consequently the actual CMD17 data payloads are not covered by the byte-level trace. The later `SD-READ` records are host-side sector-read results, not per-byte MISO delivery records.

The original MicroDRV `3256/divmmc.vhd` SPI state machine was rechecked:
- `IDLE` detects an access to port `#EB`;
- `SAMPLE` captures the CPU data bus for writes;
- `TRANSMIT` advances the 4-bit T-state counter;
- `toSDByte` shifts on odd old TState values;
- `fromSDByte` samples MISO on odd old TState values;
- at old TState 15, `toCPUByte` is latched from the seven previously sampled bits plus the final MISO bit;
- SPI clock is `TState(0)), MOSI is `toSDByte(7)`.

The current C++ model uses a similar 16-phase transfer, but the existing global trace cap prevents validating the actual data bytes against the original VHDL. No SPI fix is justified yet.

**Next diagnostic stage (no new user run required for source work):**
1. Add targeted, bounded tracing for CMD17 response/data bytes, keyed to the active sector and response offset; do not spend a global trace budget on idle/polling bytes.
2. Log the exact MISO byte returned by each completed port `#EB` read during a data block, including byte index 0–511 and final CRC/token handling. Keep trace output bounded to selected sectors (MBR, BPB, root/SYS directory, and one file sector).
3. Add API 9Ah/9Dh trace points or equivalent Z80 instrumentation for filename, open result/descriptor, requested BC, returned BC, HL destination, active SRAM page, and close result.
4. Trace flags and control flow around `#0221–#024C` and `#0258–#0270` to establish why the run takes `BOOT_START -> BOOT_ERR`.
5. Reconcile the configured image path string with the user's stated `tbblue.mmc` selection in the next manifest/log.

**Status:** the TBBlue FAT16 structure and its on-disk file chains are validated; runtime CMD17 requests correlate with the image's sectors. Actual byte-for-byte SPI delivery and ESXDOS file-API transfer results remain unverified. No emulator fix, successful full boot, or successful system-file handoff is claimed.


## Diagnostic instrumentation committed — SPI payload and ESXDOS file API

**Commits on `feature/divmmc-clean-rewrite`:**
- `1bf0f83f46ce34b7734bc00d841694e3d7463339` — targeted CMD17 payload tracing in `divmmc_rewrite.cpp`.
- `2382df10dd0c78f09091d449a9b19fef0ab21fc6` — corrected trace line endings.
- `e2892ea48413713b124dc5d91779c4f555d0ebc7` — ESXDOS file API entry/return tracing in `z80_main.inl`.
- `87d2d05b15db5677fd5181356775388b647ceca2` — clear API trace nesting state on a new DivMMC entry.

### New SPI trace

For CMD17, the emulator now tracks the queued response through the 16-phase shifter:
- data token: `SPI-DATA TOKEN`;
- payload: `SPI-DATA BYTE` for indices 0–7 and 504–511, plus every mismatch;
- CRC bytes: `SPI-DATA CRC`;
- block summary: `SPI-DATA END`, with payload byte count, mismatch count, source-sector FNV-1a hash, and hash of bytes latched for the Z80.

The source hash is calculated from the 512 bytes read from the image. The CPU hash is calculated from the byte value reconstructed by the SPI shifter at its final TState. A complete block with `BYTES=512 MISMATCH=0` and matching hashes establishes byte-for-byte agreement between the image sector and the shifter's latched data. Missing/short summaries or mismatches identify a concrete SPI transfer problem. The existing global 8192-byte idle/polling trace limit is left unchanged; this new trace is separately targeted at CMD17 data blocks.

### New ESXDOS API trace

At the DivMMC ROM API dispatcher:
- `API-IN CODE=9A` logs the filename pointer contents and input registers for file open.
- `API-OUT CODE=9A` logs the actual return registers/flags.
- `API-IN/OUT CODE=9D` logs requested and returned BC, destination HL, descriptor A, flags, and other registers for file reads.
- `API-IN/OUT CODE=9B` logs file close calls and results.

The trace is observational only; it does not change CPU registers, memory, SD responses, or file operations. It keeps a small nested API frame stack and clears it on a fresh DivMMC entry.

**Next run required:** build the current branch and run the same `tbblue.mmc` selection once. Upload the new complete split log. Inspect `API-IN/OUT` first to establish whether RTC open fails as expected, and the actual returned byte counts for ESXDOS.SYS, NMI.SYS and BETADISK.SYS. Then compare `SPI-DATA END` hashes and mismatch counts for sectors 2636–2643, 2644–2650 and 2620–2624.

**Build/runtime status:** these diagnostic source changes are committed but have not been built or executed in this environment. No compile success or runtime result is claimed.


### Correction to the older CMD58/OCR-stall checkpoint

Do not apply the 2026-12-01 OCR-stall diagnosis to the current TBBlue run. The current checked-in `0/ESXMMC.asm` has a corrected `SD_CMD_R7` at `#1E04–#1E18`: after consuming R1 it reads the four fixed-length OCR bytes with four direct `IN A,(SPI)` instructions. Its source comment explicitly states that `#FF` is valid payload data and must not be passed through the R1/NCR polling helper.

The current split console log records CMD58 with a six-byte response and then proceeds to CMD17 sector reads, including LBA 0 and the TBBlue partition/filesystem sectors. The 32,768-record `FLOW-END reason=LIMIT` at `#1E5D` is the diagnostic trace's output cap while it is recording the polling loop; it is **not** proof that the emulated machine remained stuck there. Subsequent CMD17 records prove execution continued. Keep the older OCR-stall event as historical context only, not as the active diagnosis for this run.


## Checkpoint — SPI payload and ESXDOS file API verified

**Run commit:** `0b180b3fe0c9e32fe22b1332144c1fb82897e632`  
**Image selected by user:** `tbblue.mmc` (64 MiB; reset reports `CS0=131072 sectors`)  
**Log:** `divmmc_console.part001.txt`–`part009.txt`

### SPI payload results

The new targeted CMD17 trace is present. For every inspected sector below, `SPI-DATA END` reports `BYTES=512 MISMATCH=0` and identical `SOURCE_HASH` / `CPU_HASH`:

- `ESXDOS.SYS`: absolute sectors 2636–2643 (8 sectors).
- `NMI.SYS`: absolute sectors 2644–2650 (7 sectors).
- `BETADISK.SYS`: absolute sectors 2620–2624 (5 sectors).

This proves that all 512 payload bytes from each of these image sectors match the bytes reconstructed at the SPI shifter's CPU-side latch. No SPI payload corruption is observed in these reads.

### ESXDOS file API results

The new `API-IN/OUT` trace is present and confirms:

| File | Open result | Read request(s) | Returned bytes | Close |
|---|---|---:|---:|---|
| `/SYS/ESXDOS.SYS` | success (`A=01,F=00`) | `07FB` + `07FF` | 2043 + 2047 = 4090 | success |
| `/SYS/RTC.SYS` | not found (`A=05,F=45`) | none | 0 | not applicable |
| `/SYS/NMI.SYS` | success (`A=01,F=00`) | `0E00` | `0DD3` = 3539 | success |
| `/SYS/BETADISK.SYS` | success (`A=01,F=00`) | `1C00` | `08B9` = 2233 | success |

The successful read calls return `A=00,F=44` (Carry clear). The returned `HL` values advance by the actual byte counts: ESXDOS destinations `#2000 -> #27FB` and `#3000 -> #37FF`; NMI `#2F00 -> #3CD3`; BETADISK `#2000 -> #28B9`. The two shorter files are not evidence of failed reads: the API returned their actual on-disk lengths, and the close calls succeeded. Whether the ROM expects additional padding or validates those lengths elsewhere remains a separate question.

The ROM attempts RTC, receives file-not-found, and continues to NMI and BETADISK. Therefore missing `RTC.SYS` does not abort this observed boot sequence.

### Boot-flow interpretation

The log reaches the post-load path and later executes `PC=#0260` (`JR BOOT_ERR`) followed by `#026A`, `#026D`, `#0270`, `#1FFB`, and `#0001` (ZX BASIC). This is the ROM's explicit final return-to-ZX path after `BOOT_START`; it is not evidence that the earlier ESXDOS open/read operations failed. The observed `BETADISK.SYS` API calls also establish that execution passed the conditional after NMI and entered the BETADISK load routine.

The current trace does **not** yet prove that BETADISK's initialization routine completed, nor does it capture the decisive flags/return state around `#0233–#024C` and `#0258–#0260`. Do not describe the three files as fully initialized or claim a successful handoff into ESXDOS. The proven boundary is: file open/read/close API calls succeeded (except optional RTC), and the corresponding CMD17 payloads reached the shifter without byte mismatches; execution then returned to ZX BASIC.

### Next diagnostic stage

Stop investigating MBR, FAT geometry, sector-chain integrity, CMD17 payload delivery, and basic API read success for this run; those stages are now verified. Continue at the post-load control flow:

1. Capture the CPU registers and flags immediately before/after `STATUS` at `#0233` and `#024C`, and at `#0236`, `#0248`, `#024B`, `#0258`, `#025B`, and `#025D`.
2. Trace entry, return, and side effects of `CALL_BETA` (target `#03D7`) to determine whether BETADISK initialization is actually invoked and what it returns.
3. Trace `sub_12686` at `#2686` and the conditional call target `#266C` (the `byte_24B4+1B8h` path), including flags and return values.
4. Establish whether the return to `#0001` is the intended behavior for this ROM/image configuration or the consequence of a failed post-load initialization.

**Status:** CMD17 payload integrity and ESXDOS file API read results are verified for this TBBlue run. No functional emulator defect or successful system handoff has yet been established.


### Follow-up source correlation — BETADISK initialization entry

The ROM disassembly identifies `CALL_BETA` at `#03D7`. It maps DivMMC page 3 at `#03DC–#03DE`, calls `#2000` at `#03E0` (commented as the BETADISK initialization routine), restores page 0 at `#03E3–#03E4`, and returns at `#03E6`. Therefore the next trace must cover not only entry to `#03D7`, but also the actual execution and return from `#2000` while page 3 is mapped. The external routine `sub_12686` is at `#2686` (not `#2652`); `#2652` is a separate external symbol.


## Diagnostic instrumentation committed — post-load control flow and BETADISK init

**Source commit:** \`55d85b0e73806a17abe653720d01bd14a6cb8bcc\` (\`z80_main.inl\`).

The 2026-12-03 TBBlue run has established successful sector payload delivery and successful ESXDOS open/read/close calls for ESXDOS.SYS, NMI.SYS and BETADISK.SYS. The remaining uncertainty is after file loading: whether the BETADISK initializer at \`#2000\` is entered and returns, and what \`sub_12686\` at \`#2686\` returns before the ROM takes its final \`BOOT_START -> BOOT_ERR -> ZX BASIC\` path.

Added observational instruction tracing, without changing CPU state or memory:

- \`STARTUP-INSN\`: instruction-by-instruction pre/post register, flags, stack and next-PC trace for \`#020B–#0279\`, including load calls, STATUS, BOOT_START and keyboard wait.
- \`BETA-INIT-BEGIN / BETA-INIT-INSN / BETA-INIT-END\`: detects the wrapper call at \`#03E0\`, traces the BETADISK initializer while it executes, and records whether the wrapper reaches \`#03E6\` and returns to its caller. The trace is capped at 2048 instructions.
- \`POSTLOAD-BEGIN / POSTLOAD-INSN / POSTLOAD-END\`: starts at the call to \`#2686\` from \`#0258\`, records the complete routine and any conditional call at \`#025D\`, and ends when execution reaches \`#0260\` or the 2048-instruction cap.

**Next run:** sync the branch, rebuild the debug emulator, run the same \`tbblue.mmc\`, and upload the new complete split log. Inspect the new trace records to determine whether BETADISK initialization actually runs/returns and what post-load routine result causes any conditional work before the final BASIC handoff.

**Build/runtime status:** source instrumentation is committed; it has not yet been built or executed. No compile success or functional fix is claimed.


## Results from 2026-12-03 follow-up run (log commit \`42a7bef\`)

The 10-part console log contains the new focused traces.

### File API and SPI

The API trace confirms all expected system-file operations:
- \`/SYS/ESXDOS.SYS\`: open success; two reads return 2043 and 2047 bytes (4090 total); close success.
- \`/SYS/RTC.SYS\`: open fails with \`A=05\` (file not found); boot continues.
- \`/SYS/NMI.SYS\`: open success; read returns 3539 bytes; close success.
- \`/SYS/BETADISK.SYS\`: open success; read returns 2233 bytes; close success.

The new SPI data summaries continue to show \`BYTES=512 MISMATCH=0\` with matching source/CPU hashes. This excludes SD payload shifting as the cause for these file-load outcomes.

### BETADISK initializer: important correction

The trace cap at 2048 instructions is **not** an initializer hang. It stopped printing at \`PC=009B\`, but execution continued. Later records show the wrapper at \`#03E3\` (\`XOR A\`), \`#03E4\` (restore DivMMC page 0), and \`#03E6\` (\`RET\`) executing, returning to caller \`#024B\`. Therefore the call \`#03E0 -> #2000\` did return; the earlier interpretation that it had not completed was wrong.

Within the initializer, the first observed operation is \`LDIR\` at \`#2009\`, copying \`#008C\` (140) bytes from \`#282D\` to \`#3D00\`. It then enters ROM routines around \`#063B–#064D\`, repeatedly processing data. The trace proves control-flow completion, but not by itself that the BetaDisk device was successfully mounted or that its partition procedure returned a success status.

### Post-load routine and final BASIC handoff

The \`#2686\` routine returns to \`#025B\`; \`AND 1\` yields zero, so the conditional call at \`#025D\` is skipped. The ROM then executes the unconditional \`JR BOOT_ERR\` at \`#0260\`, waits for the Space key at \`#026A\`, and jumps to ZX BASIC at \`#0270 -> #1FFB -> #0001\`.

Thus \`BOOT_ERR\` is the ROM's common exit/wait-for-Space path in this sequence; the branch alone is not evidence that a file read failed. The new log confirms the actual branch condition (zero result), but the purpose/meaning of the value returned by \`#2686\` is not fully decoded yet. The code at \`#2686\` is only partially represented by labels in the current disassembly source, so do not assign it a guessed hardware meaning.

### Current diagnosis

- MBR, FAT16 layout, file chains and sector payload delivery are not implicated by this run.
- ESXDOS, NMI and BETADISK file API calls complete with expected file lengths.
- BETADISK initializer is entered and returns; the 2048-line trace cap merely truncates its instruction log.
- The remaining unknown is the semantic result of the post-load check at \`#2686\`, and whether the BETADISK initializer's internal partition/device operations actually succeed. Next instrumentation should record the memory/status locations read or written by those routines, and the final values/flags at \`#03E6\` and \`#025B\`, rather than increasing the generic trace limit.
