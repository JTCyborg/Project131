# PCem ISA bridge adapter: first runtime integration

Status: adapter source and version-checked build integration added. Runtime
compilation and guest-side detection still require verification on Windows.

## Build integration

The build script invokes `tools/apply_486_pcem_zxbus_patch.ps1`. The patcher
refuses to modify any PCem revision other than the pinned
`b3d6ab4cd5016e459832a066e1bea5dd78605715`. It also checks unique source
anchors and detects partial application before writing anything.

The patcher:
- adds `tools/pcem-patches/project131_zxbus.c` as
  `src/devices/project131_zxbus.c` inside the PCem working tree;
- adds it to `src/devices/devices.cmake`;
- attaches the device to the SiS 496/497 machine in
  `src/models/model.c`.

The PCem submodule commit is not changed. The patched submodule working tree
will appear modified after the build; this is intentional and must not be
committed as a submodule revision change.

## Current emulated ISA interface

The card is attached only to the SiS 496/497 profile. PCem device configuration
exposes:
- I/O base, default `0x0300`;
- memory aperture base, default `0xD0000`.

These are emulator profile defaults, not asserted physical ZXBus addresses.
Both values can be changed in the PCem device configuration UI. The memory
aperture must be 64 KiB aligned and fit in the 32-bit physical address space;
the I/O base must leave 16 ports before the end of the I/O address space.

The register block is 16 bytes:
- `00–08`: mailbox register bank (initial basic control/status behavior);
- `09`: 64 KiB bank selector (0–15);
- `0A–0C`: `ZXB` device identifier;
- `0D`: interface version 1;
- remaining offsets: reserved.

The memory aperture exposes one 64 KiB bank of a 1 MiB PCem-local backing
buffer. Writes are immediately readable through the same aperture and bank
selection. The first adapter does not yet share those bytes with the Spectrum
process: that requires the separately specified PCem endpoint transport and
is a subsequent milestone. The current mailbox registers likewise do not yet
execute the full PING/GET_INFO command processor.

## Resource lifecycle

The device allocates its 1 MiB backing buffer during initialization, installs
the I/O handler and external memory mapping, and removes both handlers and
frees the buffer during close. Invalid base/alignment configuration aborts
device initialization instead of silently wrapping an address.

## Verification required

Run the normal Project131 build:
```powershell
git pull --ff-only
tools\build_486_pcem.bat
```

Then launch the SiS 496/497 profile and verify:
1. PCem log reports `Project131 ZXBus: ISA bridge active`.
2. Configuration UI shows the I/O and memory base options.
3. Guest DOS can read ID bytes `Z X B 01` from the configured I/O base plus
   offsets `0A–0D`.
4. Guest writes a test byte into the memory aperture, reads it back, switches
   bank, and confirms the bank contents remain independent.
5. Closing and relaunching PCem does not leave stale I/O or memory handlers.

Do not mark the adapter runtime-verified until the build and guest tests above
have been run. The PCem-local backing buffer is not yet the shared Spectrum /
486 bridge RAM.
