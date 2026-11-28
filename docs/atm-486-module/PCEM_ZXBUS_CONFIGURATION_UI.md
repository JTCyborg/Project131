# PCem Configuration Manager — Project131 ZXBus bridge

The Project131 build overlay extends the pinned PCem wxWidgets Configuration
Manager. The bridge is listed on the existing **Port Devices** page, below the
LPT device controls, as **Project131 ZXBus bridge**. Select the gear button on
that row to open the standard PCem device configuration dialog.

The device configuration contains:

- **Enable Project131 ZXBus bridge** — enables or disables initialization of
  the ISA adapter for the SiS 496/497 machine.
- **ISA I/O base** — default `0x300`.
- **ISA memory aperture base** — default `0xD0000`; the aperture is 64 KiB.

The configuration dialog writes settings using PCem's normal device
configuration mechanism. The enable flag is checked by the device initializer;
when disabled, no I/O handler or memory mapping is installed.

## Build integration

`tools/apply_486_pcem_zxbus_patch.ps1` applies a version-checked overlay to
PCem revision `b3d6ab4cd5016e459832a066e1bea5dd78605715`. In addition to
registering the device source and attaching it to the SiS 496/497 model, the
overlay adds the Port Devices row and its configuration-dialog action to
`src/wx-ui/wx-config.xrc` and `src/wx-ui/wx-config.cc`.

The patcher is idempotent and fails closed if the expected source anchors or
pinned revision differ. It does not change the PCem submodule commit. Rebuild
Project131 with `tools/build_486_pcem.bat` after pulling the branch; the build
script applies the overlay before CMake configuration.

## Current limitations

This UI makes the existing adapter discoverable and configurable; it does not
complete the Spectrum connection. The adapter still allocates a private 1 MiB
RAM block inside PCem. It has not yet been connected to the portable shared
bridge-memory model, the named-pipe endpoint, the DOS driver, or physical
ZXBus cycles. The default I/O and memory bases are emulator defaults and are
not claims about real ZXBus hardware addresses.
