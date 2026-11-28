# PCem ISA adapter integration

## Finding from the pinned PCem revision

Project131 pins PCem at
`b3d6ab4cd5016e459832a066e1bea5dd78605715`.

The public plugin API exposes `device_t` registration, but does not expose
ISA I/O or memory mapping functions. The required interfaces are private:
- `includes/private/io.h`: `io_sethandler()` / `io_removehandler()`
- `includes/private/memory/mem.h`: `mem_mapping_add()` and mapping controls

The PCem build sets `PLUGIN_ENGINE=OFF`; the plugin API is then embedded into
the executable. Turning the plugin engine on does not solve the missing public
bus API: the plugin DLL still cannot safely import private, non-exported
handler functions.

## Selected integration boundary

Do not build the bridge as a standalone `.pplg` plugin against the public SDK.
The viable route for this pinned PCem revision is a Project131-owned adapter
compiled into the PCem executable as an additional source module. It can use
the private PCem ISA I/O and memory mapping APIs at compile time, while keeping
the adapter source and patch under Project131 control.

The build script should apply a version-checked patch to the initialized PCem
submodule, then configure and build. The patch must fail closed if the pinned
source context differs; it must never silently rewrite an unknown upstream
version. The PCem submodule commit itself remains pinned and unchanged.

## Adapter responsibilities

1. Register a PCem `device_t` for the SiS 496/497 machine profile only.
2. Install an I/O handler for the bridge's logical register block.
3. Install an external memory mapping for the PC-side banked aperture using
   PCem's memory mapping API.
4. Keep register decoding, bank selection, and bounds validation in the
   Project131 bridge model wherever practical.
5. On device close, remove the I/O handler and memory mapping and release all
   allocated state.
6. Keep the PCem emulation thread as the only thread allowed to access PCem
   machine state. Pipe/host transport workers must enqueue requests and let
   the emulation thread service them.

## Address configuration

No physical ZXBus addresses are inferred from this PCem adapter. PC-side ISA
I/O base and memory aperture base are emulator configuration values, not
claims about the future physical expansion card. They must be exposed as
configuration options and checked for conflicts/range overflow before the
device installs handlers. Until the values are chosen for the emulator profile,
do not silently assign a hardware address.

## Milestones

- [x] Portable ISA-facing register/aperture model and tests.
- [x] Confirm PCem public plugin API limitation against pinned source.
- [ ] Add version-checked Project131 PCem source integration patch.
- [ ] Add configurable I/O and memory decode to the SiS 496/497 profile.
- [ ] Add PCem runtime tests: guest IN/OUT ID probe, bank switching, shared
      window read/write, close/restart and invalid decode configuration.
- [ ] Connect the PCem endpoint to the bridge transport and DOS driver.

The portable model tests do not imply that the card is already visible to DOS.
That claim is valid only after the PCem runtime probe succeeds in the guest.
