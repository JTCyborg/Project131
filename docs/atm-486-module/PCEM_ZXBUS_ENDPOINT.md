# PCem ↔ Project131 ZXBus endpoint

Status: integration architecture, implementation pending.

## Why the PCem machine remains a separate process

Project131 is a Windows desktop emulator built with its existing MSVC/Intel
toolchain. The pinned PCem build is produced with the MSYS2 MinGW-w64 UCRT64
GCC toolchain and its SDL/wxWidgets runtime. These are not a safe direct-link
boundary for embedding PCem objects into the Project131 executable.

The supported first integration therefore keeps the full PCem machine in its
own process. Project131 talks to that process through a local Windows named
pipe. This is an IPC transport for the emulator integration; it does not
change the logical ZXBus command protocol and it does not pretend that the
standalone PCem GUI is itself a physical ZXBus device.

Pipe name:

`\\.\pipe\Project131.PCem.ZXBus.v1`

## Thread ownership

PCem executes guest instructions in its SDL emulation thread
(`mainthread()` in `src/sdl2/sdl2-emu.c`), calling `runpc()` repeatedly.
PCem's memory and I/O functions (`readmembl/readmemwl/readmemll`,
`writemembl/writememwl/writememll`, `inb/inw/inl`, `outb/outw/outl`)
operate on global machine state.

Consequently:

- The named-pipe worker may perform blocking pipe I/O only.
- It must enqueue a bounded request and wait for its completion.
- The PCem emulation thread dequeues and executes requests between guest
  `runpc()` slices.
- No worker thread may call PCem memory, CPU, or device functions directly.
- Shutdown must stop accepting pipe requests and wake any blocked worker.

This keeps diagnostics serialized with guest execution and avoids racing the
CPU, memory mapper, PCI/ISA devices, or I/O handlers.

## IPC frame format

All multi-byte integers are little-endian. Each frame has a 9-byte header.

Request:
- bytes 0..2: ASCII `ZBX`
- byte 3: protocol version (`1`)
- byte 4: command opcode (same value as the logical mailbox command)
- byte 5: transaction sequence
- bytes 6..7: payload length (u16 LE)
- bytes 8..: payload (0..256 bytes)

Response:
- bytes 0..2: ASCII `ZBR`
- byte 3: protocol version (`1`)
- byte 4: result code (logical ZXBus result code)
- byte 5: echoed transaction sequence
- bytes 6..7: payload length (u16 LE)
- bytes 8..: payload (0..256 bytes)

The server must read/write exact frame lengths, reject bad magic/version,
reject payloads over 256 bytes, and echo the request sequence. One request is
in flight per pipe connection; the client waits for the matching response
before sending another request. A disconnected client must not leave a stale
request in the emulation queue.

## Initial command support

The first PCem endpoint exposes only:

- `PING (0x01)`: protocol version 1.0 and capability flags.
- `GET_INFO (0x02)`: values read from the active PCem machine configuration
  and CPU state (CPU family/model, configured RAM bytes, motherboard ID).

The endpoint must not return hard-coded values that disagree with the running
PCem configuration. No guest memory or guest I/O diagnostic command is
enabled in this first transport milestone.

## Later milestones

1. Implement and test the named-pipe framing independently of PCem.
2. Add the PCem-side worker/queue and service PING/GET_INFO on the emulation
   thread.
3. Add the Project131 client and verify sequence/error/disconnect handling.
4. Connect the client to the emulator's ZXBus device abstraction.
5. Only after the real ZXBus decode is confirmed, connect Z80 I/O or memory
   cycles to the mailbox register window. Never invent physical port numbers
   or pin assignments.
6. Enable bounded PC memory and I/O diagnostics only after validating their
   address ranges and PCem thread ownership.

The logical mailbox remains the source of truth for command semantics.
IPC framing is only the process boundary between Project131 and PCem.
