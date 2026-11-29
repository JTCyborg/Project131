# PCem ↔ Project131 ZXBus endpoint

Status: PING/GET_INFO verified by the user; bounded physical bridge-RAM
BLOCK_READ/BLOCK_WRITE implementation added, pending runtime build and smoke test.

## Process boundary

The full PCem machine remains in its own process. Project131 communicates with
it through the local Windows named pipe:

`\\.\pipe\Project131.PCem.ZXBus.v1`

This is a process transport. It does not assign physical ZXBus pins, Z80 I/O
ports, or Spectrum memory addresses.

## Thread ownership

PCem executes guest instructions in its SDL emulation thread
(`mainthread()` in `src/sdl2/sdl2-emu.c`), calling `runpc()` repeatedly.
The Project131 IPC worker performs blocking named-pipe reads and writes only.
It places at most one bounded request in a shared queue and waits for
completion. The emulation thread calls `p131_ipc_service()` between guest
`runpc()` slices and executes the command there.

The worker never calls PCem CPU, memory, or device functions. PING and GET_INFO
are therefore serialized with guest execution. A disconnected client request
that has not yet been claimed by the emulation thread is removed from the
queue; a request already being serviced is allowed to finish before its
stack-backed request record is released.

The endpoint is started with the PCem emulation session and stopped after the
emulation thread exits. The service hook is also called while guest execution
is paused, so the endpoint can still answer identification requests.

## Frame format

All multi-byte integers are little-endian. The fixed header is **8 bytes**
(the earlier 9-byte description was incorrect).

Request:
- bytes 0..2: ASCII `ZBX`
- byte 3: protocol version (`1`)
- byte 4: command opcode
- byte 5: transaction sequence
- bytes 6..7: payload length (u16 LE)
- bytes 8..: payload (0..256 bytes)

Response:
- bytes 0..2: ASCII `ZBR`
- byte 3: protocol version (`1`)
- byte 4: result code
- byte 5: echoed transaction sequence
- bytes 6..7: payload length (u16 LE)
- bytes 8..: payload (0..256 bytes)

The server reads and writes exact byte counts, rejects bad magic/version and
payloads over 256 bytes, and echoes the sequence. One request is in flight per
connection. A client must wait for the matching response before sending the
next request.

## Implemented commands

- `PING (0x01)`: request payload must be empty. Response payload is six bytes:
  protocol major (1), minor (0), and a 32-bit capability mask. Bits 0..3
  advertise PING, GET_INFO, BLOCK_READ, and BLOCK_WRITE.
- `GET_INFO (0x02)`: request payload must be empty. Response payload matches
  the portable `MachineInfo` layout (8 bytes): PCem internal CPU type value, low byte of
  PCem CPUID model, configured RAM size in bytes (u32), and active PCem ROM-set
  machine identifier (u16). These fields are read from live PCem globals on
  the emulation thread; RAM size is sourced from PCem's `mem_size` value in
  KiB, not a hard-coded profile.
- `BLOCK_READ (0x20)`: request is `offset:u32 LE, length:u16 LE`; length
  must be 1..250. The response payload is exactly the requested bytes.
- `BLOCK_WRITE (0x21)`: request is `offset:u32 LE, length:u16 LE, data[length]`;
  length must be 1..250 and match the remaining request payload. The response
  is the transferred length as `u16 LE`.
- Both commands address physical offsets in the one 1 MiB bridge RAM, not the
  PC ISA aperture. The complete range is checked before any access; a request
  crossing the 1 MiB boundary returns `RANGE` (result 0x03). Missing device
  returns `NO_DEVICE` (0x04). Unknown opcodes return `BAD_OPCODE` (0x01);
  malformed payloads return `BAD_LENGTH` (0x02).
- The pipe worker only copies request bytes into the bounded queue. Physical
  bridge RAM is accessed by the PCem emulation thread through the runtime
  callback, so ISA aperture and IPC operations are serialized with guest
  execution. The RAM itself is protected by the portable `BridgeMemory`
  mutex.

## Build and smoke test

The version-checked Project131 patcher stages `project131_ipc.cpp/.h` into
the pinned PCem source and hooks start/stop/service into the SDL emulation
lifecycle. The helper client tests PING, GET_INFO, a 16-byte BLOCK_WRITE/BLOCK_READ round trip
at diagnostic offset `0x0FD000` in transfer pool B, and rejection of an
out-of-range read. The diagnostic write must only be run while no Spectrum peer
is connected and no other owner is using that scratch range.

The helper client is built with:

```powershell
tools\build_pcem_ipc_client.bat
```

With the PCem emulation running, execute:

```powershell
.\build\PCEM_IPC_TEST.exe
```

Expected output includes a successful PING, a GET_INFO record matching the
configured guest CPU and RAM, and:

`[PASS] PCem named-pipe PING, GET_INFO and bridge RAM transfers completed.`

## Current boundary

The PCem process now exposes bounded block transfers to its bridge-owned
1 MiB RAM. The memory is local to the PCem process; it is not yet a physically
shared-memory mapping with a separate Spectrum process, and no real ZXBus
cycles are connected. The next step is to verify the block-transfer smoke test,
then add a Spectrum-side process endpoint using the same frame contract.
