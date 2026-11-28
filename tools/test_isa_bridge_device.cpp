#include <stdio.h>
#include <stdint.h>
#include "isa_bridge_device.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

int main() {
    using namespace i486::bridge;
    BridgeMemory memory;
    WindowConfig spectrum;
    spectrum.local_base = 0x4000;
    spectrum.aperture_size = BRIDGE_RAM_SIZE;
    spectrum.bridge_offset = 0;
    CHECK(memory.configure_window(ENDPOINT_SPECTRUM, spectrum));

    IsaBridgeDevice isa(memory, 0xD0000);
    CHECK(isa.configured());
    CHECK(isa.aperture_size() == 65536U);
    CHECK(isa.bank_count() == 16U);
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID0) == 'Z');
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID1) == 'X');
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID2) == 'B');
    CHECK(isa.read_io(ISA_BRIDGE_REG_VERSION) == 1);

    // Mailbox registers are exposed through the ISA register window.
    isa.write_io(i486::zxbus::REG_CONTROL,
                 i486::zxbus::CONTROL_RELEASE_RESET);
    CHECK((isa.read_io(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_READY) != 0);

    const uint8_t pc_value = 0xA5;
    uint8_t observed = 0;
    CHECK(isa.write_memory(0xD0123, &pc_value, 1));
    CHECK(memory.read(ENDPOINT_SPECTRUM, 0x4123, &observed, 1));
    CHECK(observed == pc_value);

    // Bank 3 is a distinct 64 KiB slice of the same physical bridge RAM.
    isa.write_io(ISA_BRIDGE_REG_BANK, 3);
    CHECK(isa.read_io(ISA_BRIDGE_REG_BANK) == 3);
    const uint8_t bank3_value = 0x5A;
    CHECK(isa.write_memory(0xD0123, &bank3_value, 1));
    CHECK(memory.read(ENDPOINT_SPECTRUM, 0x30123, &observed, 1));
    CHECK(observed == bank3_value);

    // Invalid bank selection must not change the currently selected bank.
    isa.write_io(ISA_BRIDGE_REG_BANK, 16);
    CHECK(isa.read_io(ISA_BRIDGE_REG_BANK) == 3);
    CHECK(!isa.read_memory(0xDFFFF, &observed, 2));

    if (failures) {
        printf("ISA bridge device tests: %d failure(s)\n", failures);
        return 1;
    }
    puts("ISA bridge device tests: PASS");
    return 0;
}
