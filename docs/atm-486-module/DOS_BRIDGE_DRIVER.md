# DOS driver for the 486-side bridge interface

Status: driver design; implementation pending.

## Goal

The 486 PC gets its own DOS driver, independent of the Spectrum-side driver.
The first target is MS-DOS real mode on the PCem i486 machine. No Windows
service, protected-mode host component, or third-party DOS library is required
at runtime.

The driver is a 16-bit DOS character device named BRIDGE$. It is loaded from
CONFIG.SYS, for example:

    DEVICE=C:\\BRIDGE\\BRIDGE.SYS

The exact build toolchain and DOS version compatibility will be fixed when
the implementation starts. Keep the resident portion small and avoid
allocating the bridge's 1 MiB RAM in conventional DOS memory.

## PC-side memory window

The bridge has 1 MiB of physical RAM, but the DOS driver must not assume that
all 1 MiB can be mapped as one contiguous conventional-memory range. The
initial ISA implementation should expose a smaller PC-side memory aperture
with a bank selector. The DOS API presents a linear 20-bit bridge offset
(0x00000..0xFFFFF); the driver selects the corresponding bank and transfers
data through the aperture.

This is still an independent PC address window into the same bridge RAM
accessed by the Spectrum-side window. It is not a copy of the memory and does
not map Spectrum RAM into the PC.

The aperture size, ISA memory base, I/O register base, IRQ line and bank
register encoding remain configuration values until the PCem ISA device
resource decode is implemented. Do not hard-code guessed hardware addresses.
The driver should probe a documented signature/version register and fail
cleanly if the device is absent or incompatible.

## DOS driver interface

Implement the standard DOS character-device driver entry points:

- Strategy routine: save the request-header pointer.
- Interrupt routine: dispatch the request and return status in the request
  header.
- INIT: probe the bridge, perform the PC-side HELLO, obtain bridge capacity
  and protocol version, and install the resident driver only on success.
- OPEN/CLOSE: track open state without changing the session role.
- IOCTL input/output: provide the structured bridge API.
- READ/WRITE: sequential transfer access for tools that prefer a file-like
  interface; never expose raw host pointers to the Spectrum side.

Initial IOCTL operations:

| Operation | Purpose |
|---|---|
| GET_VERSION | Driver and bridge protocol versions |
| GET_INFO | Bridge ID, RAM size, aperture size, capabilities |
| HELLO | Publish PC endpoint identity and capabilities |
| GET_SESSION | Read session state, generation and negotiated roles |
| CONFIRM_ROLE | Confirm the role assignment for this session |
| READ_MEMORY | Copy bytes from a bridge RAM offset to a DOS buffer |
| WRITE_MEMORY | Copy bytes from a DOS buffer to a bridge RAM offset |
| SUBMIT | Submit a mailbox command |
| POLL | Poll command completion and status |
| RESET_ENDPOINT | Reset the PC endpoint interface, not the bridge RAM |

Define IOCTL request structures using fixed-width fields and explicit
little-endian encoding. Do not expose compiler-dependent packed structures as
the wire format. Validate DOS far pointers, transfer lengths, bridge offsets,
bank boundaries and request-header lengths before touching hardware.

For READ_MEMORY/WRITE_MEMORY, split transfers at aperture-bank boundaries
and at a conservative DOS transfer limit. A single DOS request must never
wrap a 16-bit offset or cross the 1 MiB bridge-RAM boundary.

## Session and role handling

The PC driver initializes independently of the Spectrum driver. Its INIT
routine may publish HELLO even if the Spectrum endpoint is not yet present.
It must not wait forever during DOS boot.

The driver reports states such as DETACHED, LOCAL_READY, WAIT_PEER,
NEGOTIATING, SESSION_READY, ROLE_CONFLICT and ERROR. A later DOS utility or
application can inspect status and complete role confirmation after the
Spectrum endpoint appears.

Neither endpoint is permanently master or slave. Role assignment and
session-generation rules are defined in BRIDGE_MEMORY_MAP.md. A stale
session must be rejected; reconnect must not silently reuse old descriptors.

## DOS utilities

Provide small command-line utilities after the driver API is stable:

- BRGSTAT: show device detection, protocol, memory size and session/role state.
- BRGTEST: non-destructive RAM-window tests using a reserved scratch region
  only when the session grants exclusive test ownership.
- BRGCOPY: copy a file to/from an explicitly allocated bridge transfer buffer.

No diagnostic utility may overwrite live Spectrum or 486 data buffers.

## Implementation order

1. Finalize the PCem ISA device register and banked-aperture contract.
2. Implement a portable driver protocol header and host-side mock device.
3. Build the 16-bit DOS character driver and test INIT/error paths in DOS.
4. Implement GET_INFO, HELLO, GET_SESSION and role confirmation.
5. Implement banked READ_MEMORY/WRITE_MEMORY with boundary tests.
6. Add BRGSTAT and a safe bidirectional transfer utility.
7. Test both startup orders: DOS first and Spectrum first; also test delayed
   peer startup, role conflict, endpoint reset and reconnect.

The DOS driver is the only supported PC-side software interface initially.
Later protected-mode or PCI-specific APIs must preserve the same logical
commands and bridge-memory semantics.
