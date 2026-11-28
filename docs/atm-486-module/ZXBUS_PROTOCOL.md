# ZXBus protocol contract for the 486 expansion

Status: logical protocol draft, version 1. This document defines the software
contract between the ATM-side host driver and the 486-module controller. It
does **not** assign physical ZXBus pin numbers, Z80 I/O ports, memory addresses,
or electrical timing. Those must be taken from the actual ZXBus hardware
specification before a physical adapter is implemented.

## Ownership and isolation

- ATM remains the bus master and retains its own Z80, RAM, ROM and Trident VGA.
- The expansion owns its 486 CPU, 16 MiB RAM, BIOS, chipset, PCI/ISA devices,
  S3 VGA, storage and optional Voodoo accelerator.
- The bridge exposes messages and bounded data windows only. It never aliases
  ATM RAM into x86 physical memory or maps the Spectrum Trident into the PC.
- The PCem machine remains the reference implementation. A transport adapter
  will connect this protocol to PCem's host-side device interface; the
  standalone PCem GUI/process is not itself the ZXBus endpoint.

## Logical register window

The transport adapter presents these logical registers. Their physical
addresses are intentionally unspecified until the ZXBus electrical and
address-decoding specification is available.

| Register | Access | Meaning |
|---|---|---|
| CONTROL | W | bit 0: request module reset; bit 1: release reset; bit 2: clear IRQ |
| STATUS | R | bit 0: module ready; bit 1: command busy; bit 2: response ready; bit 3: error; bit 4: IRQ asserted |
| COMMAND | W | command opcode; accepted only when BUSY is clear |
| RESULT | R | completion/result code for the last command |
| SEQUENCE | R/W | 8-bit transaction sequence, echoed in completion |
| LENGTH_LO/HI | R/W | payload length, little-endian; maximum 256 bytes |
| DATA | R/W | sequential payload FIFO; auto-advances within the transaction |
| IRQ_MASK | R/W | enables module-to-host interrupt sources |

A command is submitted by writing SEQUENCE, LENGTH and payload DATA bytes,
then COMMAND. STATUS.BUSY is asserted while it is processed. Completion
publishes RESULT and the same SEQUENCE, sets RESPONSE_READY, and optionally
asserts IRQ. The host acknowledges by reading the response and clearing the
response/IRQ state through CONTROL. The implementation must reject a new
command while BUSY or RESPONSE_READY is set.

## Version 1 command set

| Opcode | Direction | Request payload | Response payload |
|---|---|---|---|
| 0x01 PING | ATM → 486 | empty | major (u8), minor (u8), capability flags (u32 LE); 6 bytes |
| 0x02 GET_INFO | ATM → 486 | empty | CPU family (u8), CPU model (u8), RAM bytes (u32 LE), machine ID (u16 LE); 8 bytes |
| 0x03 RESET | ATM → 486 | reset kind | empty |
| 0x10 MEM_READ | ATM → 486 | address (u32), count (u16) | count bytes |
| 0x11 MEM_WRITE | ATM → 486 | address (u32), count (u16), data | empty |
| 0x12 IO_READ | ATM → 486 | port (u16), width (u8: 1/2/4) | value (u32 LE) |
| 0x13 IO_WRITE | ATM → 486 | port (u16), width (u8: 1/2/4), value (u32 LE) | empty |\n| 0x20 BLOCK_READ | ATM → 486 | module-local address (u32), count (u16) | count bytes |\n| 0x21 BLOCK_WRITE | ATM → 486 | module-local address (u32), count (u16), data | empty |

Memory and I/O commands are diagnostic/control accessors, not a way to make
the ATM CPU execute x86 code. They must be disabled unless the module has
explicitly enabled the corresponding debug capability. MEM_READ/WRITE must
validate the entire range against the 486 module's own physical address map;
I/O accesses must go only to the 486 PC device bus. BLOCK_READ/WRITE are the
normal bulk-transfer primitive: each transaction transfers one contiguous
chunk of at most 250 data bytes (the remaining six request bytes carry the
address and count). Larger transfers are split into sequenced chunks. They
must use a dedicated module-owned shared buffer or controller copy path and
must never expose ATM RAM as x86 RAM. A future hardware DMA engine may move
these chunks without changing the command semantics.

### Identification command encoding

The current command processor implements only PING and GET_INFO. Both require
an empty request payload. PING returns protocol version 1.0 and a 32-bit
capability mask; bit 0 means PING is implemented and bit 1 means GET_INFO is
implemented. GET_INFO is encoded as exactly eight bytes:
CPU family, CPU model, RAM size in bytes (u32 little-endian), then machine ID
(u16 little-endian). The values are supplied by the machine integration layer;
the processor does not infer hardware details or access PCem state itself.
Unknown opcodes complete with BAD_OPCODE. A non-empty PING/GET_INFO request
completes with BAD_LENGTH.

No reset, memory, I/O or block-transfer command is enabled by this initial
processor. Those commands remain reserved until a real PCem-owned machine
instance and validated access paths are connected.

## Error results

| Result | Meaning |
|---|---|
| 0x00 OK | completed |
| 0x01 BAD_OPCODE | unsupported command |
| 0x02 BAD_LENGTH | payload size is invalid |
| 0x03 BUSY | command cannot be accepted |
| 0x04 BAD_ADDRESS | address/range is not mapped or crosses a region |
| 0x05 BAD_WIDTH | I/O width is not 1, 2 or 4 |
| 0x06 NOT_READY | module has not completed initialization |
| 0x07 DENIED | optional diagnostic capability is disabled |
| 0x08 INTERNAL | controller/device failure |

## Required invariants

1. Reset must be deterministic and must not clear the module's RAM unless a
   power-on reset is requested.
2. Every accepted command produces exactly one completion with its sequence.
3. Invalid length, address or width must not partially modify guest state.
4. FIFO overrun/underrun must set ERROR and terminate the transaction.
5. Interrupt assertion must remain independent of ATM video and Trident IRQs.
6. No host callback may be invoked while holding a lock that PCem callbacks
   can re-enter.
7. The physical transport must define byte order, wait states, bus turnaround,
   reset polarity, interrupt line and arbitration before hardware bring-up.

## Bring-up order

1. Implement and test the register/FIFO state machine with a memory-backed
   transport simulator.
2. Add the ATM-side host adapter using verified ZXBus address decoding.
3. Add the 486-side endpoint and connect command execution to a PCem-owned
   machine instance.
4. Verify PING/GET_INFO and reset/IRQ behaviour before enabling diagnostic
   memory or I/O commands.
5. Run BIOS POST and DOS while exchanging nonintrusive status messages.

No physical port numbers or pin assignments may be guessed in code.