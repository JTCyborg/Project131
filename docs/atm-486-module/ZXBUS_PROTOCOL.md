# ZXBus protocol contract for the 486 expansion

Status: logical protocol version 1. This document defines the software contract between the Spectrum-side driver and the 486-module controller. The ATM3 emulator's logical Z80 I/O map is specified in the Spectrum-side adapter section below. Physical ZXBus connector pins, external bus decode and electrical timing remain separate hardware work.

## Ownership and isolation

- Spectrum owns its Z80, RAM, ROM and Trident VGA.
- The expansion owns its 486 CPU, 16 MiB RAM, BIOS, chipset, PCI/ISA devices, S3 VGA, storage and optional Voodoo accelerator.
- The bridge owns a separate 1 MiB physical RAM.
- Spectrum and 486 have independent address windows that translate to offsets in the same bridge RAM. They do not need matching CPU addresses and neither side's RAM is aliased into the other's address space.
- The Spectrum Trident remains independent of the PC's S3/Voodoo video devices.
- The bridge is symmetric during initialization: neither Spectrum nor 486 is permanently assigned master or slave.

The memory layout and translation contract are defined in BRIDGE_MEMORY_MAP.md.

## Logical register window

The transport adapter presents these logical registers. Their physical addresses are intentionally unspecified until the ZXBus electrical and address-decoding specification is available.

| Register | Access | Meaning |
|---|---|---|
| CONTROL | W | bit 0: request endpoint reset; bit 1: release reset; bit 2: clear IRQ |
| STATUS | R | bit 0: module ready; bit 1: command busy; bit 2: response ready; bit 3: error; bit 4: IRQ asserted |
| COMMAND | W | command opcode; accepted only when BUSY is clear |
| RESULT | R | completion/result code for the last command |
| SEQUENCE | R/W | 8-bit transaction sequence, echoed in completion |
| LENGTH_LO/HI | R/W | payload length, little-endian; maximum 256 bytes |
| DATA | R/W | sequential payload FIFO; auto-advances within the transaction |
| IRQ_MASK | R/W | enables module-to-endpoint interrupt sources |

A command is submitted by writing SEQUENCE, LENGTH and payload DATA bytes, then COMMAND. STATUS.BUSY is asserted while it is processed. Completion publishes RESULT and the same SEQUENCE, sets RESPONSE_READY, and optionally asserts IRQ. The endpoint acknowledges by reading the response and clearing the response/IRQ state through CONTROL. The implementation must reject a new command while BUSY or RESPONSE_READY is set.

## Symmetric initialization and role negotiation

Both drivers initialize independently and publish HELLO. Each HELLO includes protocol version, endpoint identity, capabilities and requested role. The bridge records both HELLO records; arrival order does not determine roles.

The role negotiation procedure supports HOST, TARGET and PEER. If both endpoints request incompatible exclusive roles, the session enters ROLE_CONFLICT rather than silently preferring the first initializer. Both endpoints must confirm the same session generation and role map before SESSION_READY is published. In PEER mode, either endpoint may initiate commands. Sequence numbers are scoped by endpoint and session generation.

The bridge RAM remains available through each endpoint's independent translated window. Buffer descriptors define producer, offset, length, sequence and ownership state. A consumer must not overwrite a buffer until the producer/consumer handshake returns it to FREE.

## Version 1 command set

| Opcode | Direction | Request payload | Response payload |
|---|---|---|---|
| 0x01 PING | either endpoint → bridge | empty | major (u8), minor (u8), capability flags (u32 LE); 6 bytes |
| 0x02 GET_INFO | either endpoint → bridge | empty | CPU family (u8), CPU model (u8), RAM bytes (u32 LE), machine ID (u16 LE); 8 bytes |
| 0x03 RESET | either endpoint → bridge | reset kind | empty |
| 0x10 MEM_READ | authorized endpoint → 486 | address (u32), count (u16) | count bytes |
| 0x11 MEM_WRITE | authorized endpoint → 486 | address (u32), count (u16), data | empty |
| 0x12 IO_READ | authorized endpoint → 486 | port (u16), width (u8: 1/2/4) | value (u32 LE) |
| 0x13 IO_WRITE | authorized endpoint → 486 | port (u16), width (u8: 1/2/4), value (u32 LE) | empty |
| 0x20 BLOCK_READ | either endpoint → bridge | bridge-local offset (u32), count (u16) | count bytes |
| 0x21 BLOCK_WRITE | either endpoint → bridge | bridge-local offset (u32), count (u16), data | empty |
| 0x30 HELLO | either endpoint → bridge | endpoint identity, version, capabilities, requested role | peer/session information |
| 0x31 ROLE_CONFIRM | either endpoint → bridge | session generation, assigned role | empty |
| 0x32 SESSION_STATUS | either endpoint → bridge | empty | 12-byte session snapshot: state (u8), generation (u32 LE), Spectrum role (u8), PC role (u8), capabilities (u32 LE), flags (u8) |
| 0x33 DISCONNECT | Spectrum IPC endpoint → bridge | empty | empty; removes Spectrum presence and advances generation |

Memory and I/O commands are diagnostic/control accessors, not a way to make the Spectrum CPU execute x86 code. They must be disabled unless the session has explicitly enabled the corresponding capability. MEM_READ/WRITE must validate the entire range against the 486 module's own physical address map; I/O accesses must go only to the 486 PC device bus.

BLOCK_READ/WRITE are the normal bulk-transfer primitives. Each transaction transfers one contiguous chunk of at most 250 data bytes (the remaining six request bytes carry the offset and count). Larger transfers are split into sequenced chunks. They address bridge-owned RAM, not Spectrum RAM or 486 RAM. The current runtime accepts them only after SESSION_READY and only when both endpoints advertise both transfer capabilities. The raw block path is implemented; descriptor ownership (FREE/READY/IN_PROGRESS/DONE), per-buffer sequence tracking and fair arbitration remain the next protocol layer and must be completed before concurrent production transfers are enabled.

## Identification command encoding

The current command processor implements only PING and GET_INFO. Both require an empty request payload. PING returns protocol version 1.0 and a 32-bit capability mask; bit 0 means PING is implemented and bit 1 means GET_INFO is implemented. GET_INFO is encoded as exactly eight bytes: CPU family, CPU model, RAM size in bytes (u32 little-endian), then machine ID (u16 little-endian). The values are supplied by the machine integration layer; the processor does not infer hardware details or access PCem state itself.

Unknown opcodes complete with BAD_OPCODE. A non-empty PING/GET_INFO request completes with BAD_LENGTH. The additional opcodes above are protocol reservations and are not implemented by the current command processor.

## Error results

| Result | Meaning |
|---|---|
| 0x00 OK | completed |
| 0x01 BAD_OPCODE | unsupported command |
| 0x02 BAD_LENGTH | payload size is invalid |
| 0x03 BUSY | command cannot be accepted |
| 0x04 BAD_ADDRESS | address/range is not mapped or crosses a region |
| 0x05 BAD_WIDTH | I/O width is not 1, 2 or 4 |
| 0x06 NOT_READY | module/session has not completed initialization |
| 0x07 DENIED | optional diagnostic capability is disabled |
| 0x08 INTERNAL | controller/device failure |
| 0x09 ROLE_CONFLICT | requested endpoint roles are incompatible |
| 0x0A STALE_SESSION | request belongs to an old session generation |

## Required invariants

1. Reset must be deterministic and must not clear bridge RAM unless a power-on reset is requested.
2. Every accepted command produces exactly one completion with its endpoint-scoped sequence and session generation.
3. Invalid length, address or width must not partially modify guest or bridge state.
4. FIFO overrun/underrun must set ERROR and terminate the transaction.
5. Interrupt assertion must remain independent of Spectrum video and Trident IRQs.
6. No host callback may be invoked while holding a lock that PCem callbacks can re-enter.
7. The physical transport must define byte order, wait states, bus turnaround, reset polarity, interrupt line and arbitration before hardware bring-up.
8. Simultaneous accesses to bridge RAM must be serialized deterministically; the software model must never depend on undefined data races.
9. A reset/disconnect invalidates outstanding descriptors by advancing the session generation.

## Bring-up order

1. Implement and test the 1 MiB dual-window memory model and boundary checks.
2. Implement symmetric HELLO/role negotiation and session-generation handling.
3. Test descriptor ownership, mailbox, FIFO, IRQ and bidirectional block transfers.
4. Add the Spectrum-side host adapter using verified ZXBus address decoding.
5. Add the 486-side ISA device in PCem and expose the PC window.
6. Verify PING/GET_INFO and reset/IRQ behaviour before enabling diagnostic memory or I/O commands.

No physical connector pin numbers, external memory decode values or electrical timings may be guessed in code. The emulator's logical Z80 port map is specified explicitly below.

## ATM Spectrum-side controller adapter

The Project131 ATM3 emulator reserves Z80 I/O ports `0x40–0x4D` for the
Spectrum-side ZXBus controller. The decode uses the low byte, matching the
emulator's existing Z80 I/O model, and is enabled only for the ATM3 machine
profile. Register offsets match the PC ISA adapter:

- `40–48`: CONTROL, STATUS, COMMAND, RESULT, SEQUENCE, LENGTH_LO,
  LENGTH_HI, DATA FIFO and IRQ_MASK.
- `49`: 64 KiB bank selector (0–15).
- `4A–4C`: `ZXB` identifier.
- `4D`: interface version 1.
- `0E–0F`: not decoded by the Spectrum-side adapter.

The Spectrum endpoint is the ATM emulator process. On CONTROL.RELEASE_RESET, or when STATUS is first polled, it connects to the PCem
named-pipe transport and publishes the Spectrum
HELLO (PEER, protocol 1.0, capabilities 0x0F), and confirms its assigned role
when the PC endpoint appears. The Z80 accesses the controller through the
mailbox registers; BLOCK_READ/BLOCK_WRITE use a 16-bit offset within the
selected 64 KiB bank, while the adapter translates that request to the
protocol's 32-bit bridge offset. This provides banked access to the full 1 MiB
bridge RAM without stealing a 16 KiB ATM RAM page from the Spectrum CPU.

The `0x40–0x4D` assignment is the ATM3 emulator's Z80-side I/O map, not a
physical connector pinout. The named-pipe connection is the emulator transport for this software stage;
it is not a claim that physical ZXBus pin timing or a physical connector has
been implemented. The PCem process must be running for commands to complete.
