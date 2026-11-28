#include "bridge_memory.h"

#include <stdio.h>
#include <string.h>

using namespace i486::bridge;

static int failures = 0;

#define CHECK(expr) do { \
    if (!(expr)) { \
        printf("FAIL line %d: %s\n", __LINE__, #expr); \
        ++failures; \
    } \
} while (0)

int main()
{
    BridgeMemory memory;
    uint8_t value = 0;
    const uint8_t spectrum_value = 0x5A;
    const uint8_t pc_value = 0xA5;

    // Both full-size windows alias the same physical bridge RAM.
    CHECK(memory.write(ENDPOINT_SPECTRUM, 0x1234, &spectrum_value, 1));
    CHECK(memory.read(ENDPOINT_PC, 0x1234, &value, 1));
    CHECK(value == spectrum_value);

    CHECK(memory.write(ENDPOINT_PC, 0x1234, &pc_value, 1));
    CHECK(memory.read(ENDPOINT_SPECTRUM, 0x1234, &value, 1));
    CHECK(value == pc_value);

    // Independent local bases can map to the same physical byte.
    WindowConfig spectrum = { 0x4000, 0x10000, 0x20000 };
    WindowConfig pc = { 0xD0000, 0x10000, 0x20000 };
    CHECK(memory.configure_window(ENDPOINT_SPECTRUM, spectrum));
    CHECK(memory.configure_window(ENDPOINT_PC, pc));
    CHECK(memory.write(ENDPOINT_SPECTRUM, 0x4123, &spectrum_value, 1));
    CHECK(memory.read(ENDPOINT_PC, 0xD0123, &value, 1));
    CHECK(value == spectrum_value);

    // Banked 64 KiB aperture addresses all 1 MiB without a 1 MiB x86 mapping.
    WindowConfig banked_pc = { 0xD0000, 0x10000, 0 };
    CHECK(memory.configure_window(ENDPOINT_PC, banked_pc));
    CHECK(memory.set_bank(ENDPOINT_PC, 3));
    CHECK(memory.write(ENDPOINT_PC, 0xD0123, &pc_value, 1));
    CHECK(memory.read_physical(0x30123, &value, 1));
    CHECK(value == pc_value);

    CHECK(memory.set_bank(ENDPOINT_PC, 15));
    CHECK(memory.write(ENDPOINT_PC, 0xDFFFF, &spectrum_value, 1));
    CHECK(memory.read_physical(0xFFFFF, &value, 1));
    CHECK(value == spectrum_value);
    CHECK(!memory.set_bank(ENDPOINT_PC, 16));

    // Reject aperture crossing and physical-RAM overflow without partial writes.
    const uint8_t pair[2] = { 0x11, 0x22 };
    CHECK(!memory.write(ENDPOINT_PC, 0xDFFFF, pair, sizeof(pair)));
    CHECK(!memory.read(ENDPOINT_PC, 0xCFFFF, &value, 1));
    CHECK(!memory.write_physical(0xFFFFF, pair, sizeof(pair)));
    CHECK(!memory.read_physical(0x100000, &value, 1));

    // Rejected transfer must not alter the final valid byte.
    CHECK(memory.read_physical(0xFFFFF, &value, 1));
    CHECK(value == spectrum_value);

    // Invalid configurations are rejected.
    WindowConfig bad = { 0, 0, 0 };
    CHECK(!memory.configure_window(ENDPOINT_PC, bad));
    bad.local_base = 0xFFF00000;
    bad.aperture_size = 0x200000;
    bad.bridge_offset = 0;
    CHECK(!memory.configure_window(ENDPOINT_PC, bad));

    // Switching away from a bank and back must preserve its contents.
    CHECK(memory.set_bank(ENDPOINT_PC, 0));
    CHECK(memory.read(ENDPOINT_PC, 0xD0123, &value, 1));
    CHECK(value == 0);
    CHECK(memory.set_bank(ENDPOINT_PC, 3));
    CHECK(memory.read(ENDPOINT_PC, 0xD0123, &value, 1));
    CHECK(value == pc_value);

    // Power-on clear resets the shared physical RAM contents.
    memory.power_on_clear();
    CHECK(memory.read_physical(0x30123, &value, 1));
    CHECK(value == 0);

    if (failures)
    {
        printf("Bridge memory tests: %d failure(s)\n", failures);
        return 1;
    }

    puts("Bridge memory tests: PASS");
    return 0;
}
