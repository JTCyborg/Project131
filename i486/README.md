# ATM ZXBus 486 expansion module

The 486 expansion is a standalone IBM PC-compatible computer. It owns its CPU,
RAM, motherboard BIOS, chipset, buses, peripherals and primary video adapter.
The ATM/Spectrum computer is separate; Trident TVGA8900D belongs only to
Spectrum.

## Stage 1 — standalone PC

The full upstream PCem source is pinned as the third_party/pcem-full
submodule. It provides the 486 CPU, PC/AT machine framework, SiS 496/497
motherboard, ISA/PCI, memory, interrupt/timer, storage and VGA implementations.
The earlier third_party/pcem/ directory is a small verbatim CPU-source
snapshot for provenance, not a complete PCem build.

Build and launch the independent 486 PC:

```powershell
.\tools\build_486_pcem.ps1
.\tools\run_486_pcem.ps1
```

The fixed machine profile is i486/pcem_486.cfg: Award SiS 496/497,
Intel i486DX2/66, 16 MiB RAM, S3 ViRGE primary VGA and 3DFX Voodoo Graphics
as a separate 3D accelerator. ROM requirements and locations are documented
in docs/atm-486-module/PCEM_MACHINE_PROFILE.md. PCem does not include
copyrighted ROM images. Supply the motherboard and S3 video ROMs; the
Spectrum Trident BIOS.BIN is not a PC BIOS.

The PCem build requires CMake, SDL2, OpenAL and OpenGL development packages.
On Windows use MinGW-w64 GCC/G++ and Ninja; the build script checks for them.
The launcher currently runs PCem as a separate process. This provides the
standalone Stage 1 machine implementation; it is not yet an in-process PC
device inside Project131. The old i486/i486.cpp shell is not a substitute
for the PCem machine.

## Stage 2 — ZXBus bridge and integration

The bridge owns 1 MiB of physical RAM. Spectrum and 486 each have a separate
address window translated to offsets in that same RAM. The address windows
are independent; neither CPU's address map is copied into the other's space.
The logical memory map, translation rules, buffer ownership and symmetric
session/role negotiation are documented in
[BRIDGE_MEMORY_MAP.md](../docs/atm-486-module/BRIDGE_MEMORY_MAP.md).

The PC side will use its own 16-bit MS-DOS character device driver, BRIDGE.SYS.
The DOS driver API, INIT/IOCTL interface, banked memory aperture, session
startup and planned utilities are specified in
[ DOS_BRIDGE_DRIVER.md ](../docs/atm-486-module/DOS_BRIDGE_DRIVER.md).

The portable PC-side ISA register/aperture model is implemented in
`i486/isa_bridge_device.h` and `i486/isa_bridge_device.cpp`. Its logical
registers, bank selector and shared-memory behavior are documented in
[ISA_BRIDGE_DEVICE.md](../docs/atm-486-module/ISA_BRIDGE_DEVICE.md).

The portable 1 MiB bridge RAM model is implemented in `i486/bridge_memory.h`
and `i486/bridge_memory.cpp`. The symmetric session state machine is in
`i486/bridge_session.h` and `i486/bridge_session.cpp`; it handles HELLO from
either side, HOST/TARGET and PEER/PEER role agreement, conflict detection,
mutual confirmation and stale-session generation changes. It provides independent Spectrum and PC
address windows over the same physical RAM, configurable aperture mapping,
and per-endpoint bank selection. `tools/test_bridge_memory.cpp` verifies
window aliasing, independent local addresses, bank switching and boundary
rejection. `tools/test_bridge_session.cpp` verifies both startup orders,
peer mode, role conflict, mutual confirmation and disconnect invalidation.
Run all mailbox, memory and session tests with
`tools/test_zxbus_protocol.bat`.

The logical command contract is documented in
[ZXBUS_PROTOCOL.md](../docs/atm-486-module/ZXBUS_PROTOCOL.md).
A first PCem ISA adapter is provided in
`tools/pcem-patches/project131_zxbus.c` and applied by the version-checked
`tools/apply_486_pcem_zxbus_patch.ps1` during the PCem build. It attaches to
the SiS 496/497 machine. The PCem Configuration Manager exposes it under
**Port Devices → Project131 ZXBus bridge**; its settings dialog provides an
enable/disable switch, I/O base and 64 KiB memory-aperture base. The PCem callbacks now forward through a C ABI wrapper to the canonical
`BridgeMemory`, `IsaBridgeDevice` and `zxbus::Mailbox` implementations.
The 1 MiB backing store is shared by the PC ISA aperture and the logical
Spectrum IPC endpoint inside the PCem process. See
[PCEM_ZXBUS_CONFIGURATION_UI.md](../docs/atm-486-module/PCEM_ZXBUS_CONFIGURATION_UI.md)
and [PCEM_ZXBUS_RUNTIME_ADAPTER.md](../docs/atm-486-module/PCEM_ZXBUS_RUNTIME_ADAPTER.md).

The pinned PCem plugin API does not expose ISA I/O or memory mapping to
external plugins. The selected integration route is a Project131-owned,
version-checked source adapter compiled into the PCem executable; see
[PCEM_ISA_INTEGRATION.md](../docs/atm-486-module/PCEM_ISA_INTEGRATION.md).
This keeps the upstream submodule revision pinned and avoids claiming that a
public plugin can register ISA handlers.

The PCem process exposes a bounded Windows named-pipe endpoint at
`\\.\pipe\Project131.PCem.ZXBus.v1`. PING, GET_INFO, SESSION_STATUS,
BLOCK_READ and BLOCK_WRITE are dispatched through the runtime. The ATM3
Spectrum emulator now has a Z80-side adapter on ports 0x40–0x4D; it connects
to this endpoint, performs Spectrum HELLO/role confirmation and forwards
mailbox block transfers to the same bridge RAM. `tools/z80/ZXBUS_XFER.bas`
checks both directions against DOS `BRGXFER.COM`. The IPC client built by
`tools/build_pcem_ipc_client.bat` retains `--simulate-spectrum` and
`--transfer-test` as isolated runtime diagnostics; do not run it concurrently
with the ATM3 emulator's persistent named-pipe connection. See
[PCEM_ZXBUS_ENDPOINT.md](../docs/atm-486-module/PCEM_ZXBUS_ENDPOINT.md) and
[DOS_BRIDGE_DIAGNOSTIC.md](../docs/atm-486-module/DOS_BRIDGE_DIAGNOSTIC.md).

The mailbox state machine is in i486/zxbus.h and i486/zxbus.cpp. The safe
identification command processor is in i486/zxbus_commands.h and
i486/zxbus_commands.cpp; it implements PING and GET_INFO only, using machine
information supplied by its caller. It does not call into PCem or expose
guest memory/I/O. The host-side test runner tools/test_zxbus_protocol.bat
compiles both modules and checks FIFO behaviour, sequence matching, IRQ
acknowledgement, command response encoding and error cases. Run it from the
repository root.

A DOS-side hardware diagnostic is provided as `tools/dos/brgtest.asm`; build it with `tools/dos/build_brgtest.bat` (NASM required). It checks the ID/version, READY status, bank selector and every byte in all sixteen 64 KiB banks. See [DOS_BRIDGE_DIAGNOSTIC.md](../docs/atm-486-module/DOS_BRIDGE_DIAGNOSTIC.md). This utility tests only PCem-local bridge RAM; it is not the resident `BRIDGE.SYS` driver and does not test the physical Spectrum link. A separate `tools/dos/brgsess.asm` diagnostic, built with `tools/dos/build_brgsess.bat`, publishes the PC endpoint HELLO through the guest ISA mailbox, reads SESSION_STATUS and confirms the negotiated PC role when a peer is present, without touching bridge RAM. The optional host-side `PCEM_IPC_TEST.exe --simulate-spectrum` mode exercises the Spectrum logical endpoint over IPC for software-only handshake testing; it is not a real Spectrum adapter.

The PCem ISA adapter uses the portable bridge RAM, bank translation and
mailbox implementation through a narrow C ABI wrapper. The DOS diagnostic
BRGTEST.COM has passed in the guest, verifying the ISA ID, READY handshake and
all sixteen 64 KiB banks. The portable runtime test covers bidirectional
BLOCK_READ/BLOCK_WRITE through the PC ISA mailbox and Spectrum IPC paths,
range validation, malformed requests, and disconnect/reconnect generation
changes. A separate live diagnostic (`BRGXFER.COM` plus
`PCEM_IPC_TEST.exe --transfer-test`) checks both directions through the running
PCem ISA aperture and named-pipe endpoint.

The remaining boundary is physical integration: the 1 MiB store remains local
to the PCem process, and no real Z80/ZXBus cycles are connected. The
Spectrum-side adapter will be connected only after its ZXBus decoding is
verified against the actual hardware specification. The two CPUs and their
internal device buses remain independent; Trident and ATM RAM are never mapped
into the PC address space.
