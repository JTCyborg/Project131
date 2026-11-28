# PC ISA bridge device model

Status: portable ISA-facing device model implemented; PCem bus adapter pending.

## Purpose

This layer defines the behavior expected from the 486-side ISA card without
assigning a physical ISA I/O base or memory base. It is intentionally separate
from the PCem plugin loader and from the physical Spectrum ZXBus adapter.

Implementation:
- `i486/isa_bridge_device.h/.cpp`
- `tools/test_isa_bridge_device.cpp`

## Register window

The model exposes a 16-byte logical register block. The PCem adapter will map
this block to a configurable I/O base after the ISA integration mechanism is
settled.

| Offset | Access | Meaning |
|---|---|---|
| 0x00–0x08 | R/W | ZXBus mailbox registers CONTROL through IRQ_MASK |
| 0x09 | R/W | PC-side bridge RAM bank selector |
| 0x0A | R | ASCII 'Z' |
| 0x0B | R | ASCII 'X' |
| 0x0C | R | ASCII 'B' |
| 0x0D | R | Device interface version (1) |
| 0x0E–0x0F | R | Reserved, returns 0xFF |

The bank selector is independent of Spectrum's selected bank. The default PC
aperture is 64 KiB, giving 16 banks over the bridge's 1 MiB physical RAM.
Invalid bank writes are rejected by the shared BridgeMemory model and leave
the previous bank selected.

## Memory aperture

The model accepts a configurable local base, aperture size and physical
bridge offset. Reads and writes go through BridgeMemory, so the Spectrum and
PC windows alias the same physical bytes. Every access is range-checked,
including accesses that cross the aperture boundary.

No ISA port address, memory aperture base, IRQ, DMA channel, or electrical
decode is hard-coded here. Those belong to the eventual PCem ISA adapter and
must be configurable and verified.

## PCem integration constraint

The pinned PCem revision has a plugin API that can register a generic
`device_t`, but its public plugin headers do not expose ISA I/O-handler or
memory-handler registration. The `io_sethandler()` declarations are in
PCem's private `includes/private/io.h`, not the public plugin SDK.

Therefore this portable device model is not yet a live ISA card inside PCem.
A separate adapter route is still required: either an explicitly maintained
Project131 PCem integration patch/fork, or an upstream-supported public bus
extension API. Do not claim the card is visible to guest DOS until that adapter
exists and is tested in the running PCem machine.

## Tests

`tools/test_zxbus_protocol.bat` now additionally builds and runs
`test_isa_bridge_device.cpp`. It checks device ID/version, mailbox register
access, independent bank selection, shared RAM aliasing with Spectrum,
invalid bank handling and aperture-boundary rejection.
