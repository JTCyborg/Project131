# Dual-window bridge memory architecture

Status: logical architecture approved; portable dual-window RAM model implemented. Physical ZXBus and ISA/PCI decode remain pending.

## Decision

The bridge contains exactly 1 MiB (1,048,576 bytes) of bridge-owned physical RAM. Spectrum and the 486 do not share an address number or depend on matching CPU address maps. Each side has its own independently decoded aperture:

- Spectrum sees a ZXBus-side window.
- The 486 sees an ISA/PCI-side window.
- Both windows translate accesses to the same bridge RAM offsets.

The two windows are not separate RAM copies. A write made through either window is visible through the other window after the bus transaction completes.

## Address translation

Each interface has an independent window base and aperture configuration. For a valid access:

    bridge_offset = window_offset + (local_address - window_base)

The translation must check the complete access width and reject any access that crosses the configured aperture or the 1 MiB physical RAM boundary. The logical aperture may expose all 1 MiB or a smaller programmed region. Actual Spectrum addresses, x86 physical addresses, ISA I/O ports, PCI BARs, and ZXBus decode values are deliberately not assigned here.

The first software simulator should expose each side as a byte-addressed 0..0xFFFFF window mapped to bridge offsets 0..0xFFFFF. This is a simulator convention, not a claim about the final physical bus decode.

## Suggested logical RAM layout

| Offset | Size | Purpose |
|---|---:|---|
| 0x00000–0x00FFF | 4 KiB | Control block, identity, negotiated session |
| 0x01000–0x01FFF | 4 KiB | Mailboxes, command/response descriptors |
| 0x02000–0x7FFFF | 504 KiB | Transfer pool A |
| 0x80000–0xFDFFF | 504 KiB | Transfer pool B |
| 0xFE000–0xFFFFF | 8 KiB | Reserved for bridge firmware and future use |
| **Total** | **1024 KiB** | **1 MiB** |

The layout is logical and versioned. It does not imply fixed CPU-visible addresses. Control/mailbox fields must use explicitly defined little-endian encodings and fixed-width integer fields; never place compiler-native structures directly into shared memory.

## Concurrency and ownership

The RAM is physically shared, so the bridge must provide deterministic serialization. At the software-model stage, every read/write operation is serialized by the bridge memory controller. For a future hardware model, the arbiter grants one completed transaction at a time; it must not permit undefined simultaneous writes to the same byte.

Bulk transfer pools use descriptors containing at least:
- session generation;
- buffer offset and byte length;
- producer identity;
- monotonically increasing sequence;
- state: FREE, READY, IN_PROGRESS, DONE, or ERROR.

A producer owns a buffer while it is READY or IN_PROGRESS. The consumer must not modify that buffer until it has acknowledged completion and the descriptor returns to FREE. The two pools allow opposite directions to progress without overwriting each other's in-flight data.

The control and mailbox regions are not ordinary payload buffers. Access permissions for these regions are enforced by the bridge controller, not trusted to either guest driver.

## Symmetric software initialization and role negotiation

Neither side is permanently designated master or slave.

1. Each driver independently initializes its local interface and publishes HELLO with protocol version, endpoint identity, capabilities, and desired role: HOST, TARGET, or PEER.
2. The bridge records both HELLO records. Arrival order does not determine role or grant exclusive ownership.
3. When both sides are present, the negotiation procedure selects compatible roles and capabilities. If both request incompatible exclusive roles, the session enters ROLE_CONFLICT; it must not silently choose based on which side initialized first.
4. Both drivers confirm the same session generation and negotiated role map.
5. The bridge publishes SESSION_READY only after both confirmations.

For symmetric peer operation, both endpoints may submit commands. Sequence numbers are scoped by endpoint and session generation. The bridge arbitrates requests fairly and returns completions to the originating endpoint.

Reset or disconnect invalidates the session generation and outstanding descriptors. It must not silently reinterpret stale descriptors as belonging to a new session. A warm endpoint reset does not clear the 1 MiB RAM; a power-on reset may clear it according to the bridge reset policy.

## Implementation status

The portable memory implementation is in `i486/bridge_memory.h` and
`i486/bridge_memory.cpp`. The symmetric session state machine is in
`i486/bridge_session.h` and `i486/bridge_session.cpp`; it supports independent
HELLO arrival, HOST/TARGET pairing, PEER/PEER mode, role conflict detection,
mutual confirmation and generation changes on disconnect. It allocates one 1 MiB physical RAM block and
provides independent Spectrum and PC windows, configurable local bases,
aperture sizes and bridge offsets, plus per-endpoint bank selection. All
window and physical accesses are range-checked and serialized. The host tests `tools/test_bridge_memory.cpp` and
`tools/test_bridge_session.cpp` cover aliasing, independent address bases,
banked access through a 64 KiB example aperture, invalid banks, aperture
crossings, the 1 MiB boundary, both HELLO arrival orders, peer mode, role
conflicts, mutual confirmation and stale generations. The combined runner is
`tools/test_zxbus_protocol.bat`.

This is a portable software model, not yet a PCem ISA device or a physical
ZXBus adapter. The 64 KiB aperture is a test configuration only; actual
hardware aperture and resource decode remain configurable and undecided.

## Implementation boundary

Continue in this order:

1. Control block, HELLO exchange, role negotiation and session generation.
2. Control block, HELLO exchange, role negotiation and session generation.
3. Descriptor/mailbox protocol and deterministic arbiter.
4. ZXBus adapter using only verified Spectrum bus decoding.
5. 486-side ISA device in PCem, initially exposing the PC window and control registers. PCI may be added later without changing the memory model.
6. Connect the real Spectrum driver and PCem endpoint; test both sides initiating first, simultaneous HELLO, role conflict, disconnect/reconnect, and bidirectional transfers.

The software model must not invent electrical pin assignments, wait states, Z80 port numbers, x86 memory addresses, ISA resource ranges, or PCI BARs.
