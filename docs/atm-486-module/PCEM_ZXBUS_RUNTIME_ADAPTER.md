# PCem ZXBus runtime adapter

The PCem ISA-facing device now delegates register and aperture operations to
the same portable C++ model used by the host-side tests:

- `BridgeMemory` owns the 1 MiB byte array, validates address translation and
  bank boundaries, and serializes access.
- `IsaBridgeDevice` provides the ISA register contract, bank selector, ID
  registers and mailbox register access.
- `zxbus::Mailbox` implements the control/status/FIFO state machine instead
  of the earlier ad-hoc register byte array in the PCem C callback.

The PCem device remains a thin C adapter because PCem's ISA callbacks are C
functions. `project131_bridge_runtime.cpp` provides a small C ABI wrapper
around the portable C++ classes. The version-checked patcher stages the
canonical `i486/` sources and headers into the pinned PCem source tree and
adds those C++ files to the PCem executable.

## Runtime behavior

The configured ISA I/O window forwards offsets 0–8 to the mailbox, offset 9
to the PC bank selector, offsets 10–12 to the `ZXB` identifier and offset 13
to hardware-model version 1. The 64 KiB memory aperture is translated by
`BridgeMemory` into one of sixteen 64 KiB banks in the 1 MiB bridge store.
Multi-byte accesses are validated as a whole; an access crossing the aperture
boundary is rejected rather than partially applied.

The mailbox starts in reset. DOS or other guest software must write
`CONTROL_RELEASE_RESET` before expecting `STATUS_READY`. The existing
`BRGTEST.COM` performs this handshake before testing the banks.

## What this stage proves

The portable PC-side model and the PCem adapter now share the same memory,
banking and mailbox implementation. The host test runner additionally builds
and exercises the C ABI wrapper, including identifier, reset/release, memory
read/write, bank isolation and aperture-boundary checks.

A successful PCem build proves that the adapter and portable C++ sources link
into the pinned emulator. Running `BRGTEST.COM` in DOS verifies that guest
I/O and memory callbacks reach this runtime.

## Current boundary

The PCem runtime accepts the ATM3 emulator as its Spectrum-side named-pipe
client. The ATM3 adapter exposes mailbox registers at Z80 ports 0x40–0x4D,
publishes Spectrum HELLO, confirms the negotiated role/generation, and routes
BLOCK_READ/BLOCK_WRITE only after SESSION_READY. The PC ISA mailbox and the
Spectrum Z80 port adapter access the same 1 MiB store. The host integration
tests cover bidirectional transfers plus endpoint disconnect/reconnect; the
new BASIC diagnostic checks the live ATM3-to-PCem path.

The named pipe remains the software transport between two emulator processes;
this does not yet model physical ZXBus electrical cycles or a physical
Spectrum memory aperture. Transfer-pool descriptor ownership and fair
arbitration remain outstanding.
