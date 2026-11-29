# 486 ZXBus module — staged implementation

## Stage 1: independent 486 PC

The standalone machine profile is pinned to PCem revision
`b3d6ab4cd5016e459832a066e1bea5dd78605715`: Award SiS 496/497, Intel
i486DX2/66, 16 MiB RAM, S3 ViRGE primary VGA and 3DFX Voodoo Graphics
as a separate 3D accelerator.

Build and launch with `tools/build_486_pcem.ps1` and
`tools/run_486_pcem.ps1`. The launcher loads `i486/pcem_486.cfg`.
PCem ROM images are not included; the motherboard BIOS and S3 ViRGE Option
ROM must be supplied in the portable ROM directory described in
`PCEM_MACHINE_PROFILE.md`.

Stage 1 currently uses PCem as a separate process. It establishes a standalone
PC baseline before ZXBus coupling; it is not yet an in-process 486 device
inside Project131.

## Stage 2: ZXBus interconnect

The logical bridge RAM, symmetric session negotiation, PCem ISA endpoint and
ATM3 Spectrum-side Z80 I/O adapter are implemented. The ATM3 emulator reserves
ports 0x40–0x4D for the Spectrum controller; its host adapter connects to the
PCem named-pipe runtime, publishes HELLO, confirms the negotiated role and
routes BLOCK_READ/BLOCK_WRITE through the shared bridge RAM. The BASIC transfer
diagnostic is `tools/z80/ZXBUS_XFER.bas`.

Still pending: build/runtime validation of this new ATM3 integration, buffer
descriptor ownership and fair arbitration, interrupt delivery, and the
physical ZXBus connector/pin-level adapter. Do not share the machines' private
RAM or conflate their video devices.

## Validation boundary

The PCem submodule is pinned to the upstream revision. Project131's native
application build and a BIOS POST have not yet been verified in this change.
