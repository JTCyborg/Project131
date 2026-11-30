# ESXDOS 0.9.0 startup on ATM Turbo 2+ — diagnostic findings

## Scope

This note records what is established from the current DivMMC implementation and
`divmmc_console.txt` (3696 lines; blob
`e24e6f1950a6415fbe68763ae456fa728bca1b35`). It deliberately separates
observations from hypotheses. It is not a claim that ATM incompatibility has
already been proven.

## Confirmed observations

- The configured DivMMC ROM is the known 8 KiB ESXDOS 0.9.0 DivMMC image.
- The DivMMC SRAM read/write path is active; the trace shows the ROM executing
  from the DivMMC overlay and accessing its SRAM window.
- The last repeated opcode fetch is `PC=3AC1 OP=76`. Opcode `76` is Z80
  `HALT`; the CPU core keeps the PC at the HALT instruction while halted.
- The captured trace contains no SD SPI transactions (`OUT E7`, `OUT EB`,
  `IN EB`) and no SD initialization commands. Therefore the failure occurs
  before the first observed SD-card initialization transaction.
- The current log does not establish whether the HALT is an intentional
  interrupt wait or an unintended stop. It also does not establish that the
  ATM memory map is the cause.

## Relevant implementation points

- `divmmc_mem_read/write()` provide an overlay for addresses below `0x4000`
  only while CONMEM or automapping is active.
- `z80_main.inl` calls the DivMMC M1 pre/post hooks around opcode fetches.
- `divmmc_m1_pre_fetch()` handles the ESXDOS automap trigger addresses and
  the `0x1FF8–0x1FFF` unmap window.
- ATM Turbo 2+ has its own bank mapping. The DivMMC overlay must coexist with
  that mapping and must not permanently replace the ATM bank pointers.

## Next diagnostic requirement

Before changing ROM behavior or the automap trigger table, capture the CPU
interrupt state at the first HALT at `0x3AC1`: IFF1/IFF2, IM, pending INT/NMI,
HALT state, and the ATM interrupt-gate state. Also trace the preceding
instructions and the first interrupt acknowledge (if any).

Interpretation:

- If an enabled interrupt is pending but not accepted, investigate the Z80
  interrupt path and ATM interrupt gating in the emulator.
- If no interrupt is pending/enabled, inspect the ESXDOS routine that writes
  the HALT opcode and determine what event it is waiting for.
- Only after that should the ATM memory/ROM overlay be changed. The present
  evidence is insufficient to justify a speculative mapping patch.

## Important distinction

A Spectrum-compatible DivMMC working on a standard Spectrum does not by itself
prove that every ATM-specific interaction is correct. Conversely, a failure
under ATM emulation does not prove ESXDOS is incompatible with ATM: the
emulator's DivMMC hardware model, ATM paging integration, and interrupt
behavior all remain candidates.
