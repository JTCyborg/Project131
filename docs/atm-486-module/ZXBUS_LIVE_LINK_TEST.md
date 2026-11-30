# Project131 continuous ATM710 <-> PCem link test

## Programs

- ZXBUS_LINKTEST.SNA: Z80 program for the ATM710 emulator. The 48K SNA snapshot starts at 8000h automatically; no BASIC or TR-DOS command entry is required.
- build\ZXBLINK.COM: DOS guest program inside the emulated PC. It publishes the PC HELLO, confirms the PC role, and continuously checks the reverse transfer through the ISA aperture.

The programs use the existing Project131 port/register and IPC protocol. They do not use PCEM_IPC_TEST.exe as a second named-pipe client; the ATM emulator already owns that single-client pipe connection.

## Build

From the Project131 root in PowerShell:

    .\tools\build_zxbus_linktest.ps1
    .\tools\dos\build_zxbus_linktest.bat

Outputs:
- ZXBUS_LINKTEST.SNA in the repository root.
- build\ZXBLINK.COM.

The ATM build uses the installed SjASMPlus and Python 3. The DOS guest build uses NASM.

## Run

1. Keep the ATM emulator profile configured as HIMEM=ATM710, RAMSize=1024, ROMSET=ATM2.
2. Start the PCem machine and boot its DOS guest.
3. Run ZXBLINK.COM in the DOS guest. It verifies the ISA bridge, publishes PC HELLO, and waits for SESSION_READY.
4. Load ZXBUS_LINKTEST.SNA in the ATM emulator. The snapshot starts the Z80 program immediately.
5. The PC DOS screen prints a dot for every verified cycle. The ATM screen prints a dot for every cycle that passed its PC-to-ATM check and ATM-to-PC write.
6. Press ESC in the DOS guest to stop the PC-side loop.

## Exchange protocol

For each nonzero 8-bit sequence:
1. PC writes 16 bytes at bridge offset 5000h.
2. PC publishes READY(sequence) at 4FF0h after the payload is written.
3. ATM polls 4FF0h, reads and verifies the 16-byte PC pattern.
4. ATM writes 16 reverse-direction bytes at 6000h.
5. ATM publishes ACK(sequence) at 4FF1h.
6. PC checks ACK and verifies the 16 reverse-direction bytes.

The PC and ATM patterns are deliberately different and sequence-dependent. This catches stale data, wrong offsets, missed writes and incorrect ordering. Sequence zero is reserved as not-acknowledged.

## Important

- Run both programs together. ZXBLINK.COM waits for the ATM SNA; the ATM SNA waits for the PC marker.
- Do not run PCEM_IPC_TEST.exe at the same time: it is a separate Windows pipe client, while the ATM emulator is already connected to the single-client PCem pipe.
- Existing BRGSESS.COM, BRGXFER.COM and ZXBUS_XFER.TRD remain unchanged as one-shot diagnostics.
- This is an emulator/software bridge test, not physical ZXBus connector or electrical timing validation.
