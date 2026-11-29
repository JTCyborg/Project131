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


## Session handshake diagnostic

`BRGSESS.COM` is a separate, non-destructive session diagnostic. Build it
from the repository root with `tools\\dos\\build_brgsess.bat`. Run it in the
DOS guest after the PCem ISA bridge is enabled:

```text
BRGSESS
```

It releases the mailbox from reset, publishes the PC endpoint HELLO
(`0x30`) through the guest ISA mailbox, then reads SESSION_STATUS
(`0x32`) through the same mailbox. It verifies that the PC-present flag is set. If a peer HELLO is already
present and the state is NEGOTIATING, it confirms the assigned PC role and
checks for SESSION_READY. It never writes bridge RAM.

Expected with no Spectrum endpoint attached: session state 1
(`WAIT_PEER`), with the PC-present flag set. This validates the PC guest
mailbox-to-runtime path, not a complete two-endpoint handshake.


## Two-endpoint software handshake test

To exercise both logical endpoints before a real Spectrum-side driver exists:

1. Start the PCem machine and run `BRGSESS.COM` once in DOS. It publishes
   the PC HELLO and should report that it is waiting for Spectrum.
2. On the Windows host, build the IPC test client with
   `tools\\build_pcem_ipc_client.bat`.
3. Run `build\\PCEM_IPC_TEST.exe --simulate-spectrum`. This publishes a
   synthetic Spectrum HELLO through the named-pipe IPC path and confirms
   only the Spectrum role. The utility must report that PC guest confirmation
   is still pending.
4. Run `BRGSESS.COM` again in the DOS guest. It reads the negotiated PC role,
   sends PC ROLE_CONFIRM through the ISA mailbox and checks for SESSION_READY.

The `--simulate-spectrum` option is strictly a software-runtime test. It
does not emulate Z80 I/O cycles, Spectrum memory mapping, Trident hardware, or
physical ZXBus signals. A successful result validates the two logical runtime
paths (host IPC and guest ISA mailbox) only.

## Live bidirectional transfer diagnostic

`BRGXFER.COM` checks the PCem ISA memory aperture against the Spectrum-side
named-pipe IPC transfer commands without overwriting the whole 1 MiB store.

Build it from the repository root:

```bat
tools\dos\build_brgxfer.bat
```

With the two-endpoint session already in `SESSION_READY`:

1. Run `BRGXFER.COM` in the DOS guest. It selects PC bank 0, writes 16
   deterministic bytes at aperture offset `0x5000`, then waits for a key.
2. On Windows run `build\PCEM_IPC_TEST.exe --transfer-test`.
   The client uses Spectrum IPC `BLOCK_READ` to verify the PC-written pattern,
   then `BLOCK_WRITE`s a second 16-byte pattern at bridge offset `0x6000`.
3. Return to DOS and press a key. `BRGXFER.COM` verifies the second pattern
   through the PC ISA aperture and prints PASS.

The host client must print that it read the DOS pattern and wrote the reverse
pattern. DOS must then print `bidirectional live bridge-aperture transfer PASS`.
If either side fails, preserve both outputs.

This validates live PCem memory-aperture access against the Spectrum IPC path
for the same in-process 1 MiB bridge store. It is not a test of a separate
Spectrum process, Z80 bus cycles, or physical ZXBus wiring. The 16-byte test
ranges at offsets `0x5000` and `0x6000` are overwritten.

## Spectrum-side Z80 diagnostic

The ATM3 emulator now exposes the Spectrum-side controller on Z80 ports
`40–4D`. The BASIC diagnostic source is
`tools/z80/ZXBUS_XFER.bas`. It reads the 16-byte pattern that DOS
`BRGXFER.COM` writes at bridge offset `0x05000`, then writes the reverse
pattern at `0x06000` for DOS to verify.

Bring-up order:

1. Start PCem with the Project131 ISA bridge enabled.
2. Start the ATM3 emulator and enter the Spectrum BASIC environment.
3. Run `OUT 64,2` to release the Spectrum mailbox; the first controller
   access publishes Spectrum HELLO to the PCem runtime.
4. In DOS, run `BRGSESS` to publish/confirm the PC endpoint. If it reports
   that Spectrum confirmation is still pending, return to BASIC and read
   `IN 65`; the Spectrum adapter completes its role confirmation when the
   session is negotiating. Run `BRGSESS` again to verify SESSION_READY.
5. In DOS, run `BRGXFER.COM` and leave it waiting after it writes the
   PC-to-Spectrum pattern.
6. In Spectrum BASIC, enter the listing from `tools/z80/ZXBUS_XFER.bas` and run it. It must report
   both Spectrum BLOCK_READ and BLOCK_WRITE PASS.
7. Return to DOS and press a key in `BRGXFER.COM`; it must report the
   reverse-direction pattern PASS.

This exercises Z80 IN/OUT dispatch in the ATM emulator, the Spectrum-side
mailbox, the named-pipe transport, PCem's emulation-thread command service,
and the same bridge RAM exposed through the PC ISA aperture. It replaces
`--simulate-spectrum` for this path. The IPC test client must not be running
at the same time because the PCem named-pipe server accepts one client.

