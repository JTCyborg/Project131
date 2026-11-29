#include <stdio.h>
#include <stdint.h>

#include "project131_bridge_runtime.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

int main() {
    void *runtime = p131_bridge_runtime_create(0xD0000);
    CHECK(runtime != 0);
    if (!runtime)
        return 1;

    CHECK(p131_bridge_runtime_read_io(runtime, 10) == 'Z');
    CHECK(p131_bridge_runtime_read_io(runtime, 11) == 'X');
    CHECK(p131_bridge_runtime_read_io(runtime, 12) == 'B');
    CHECK(p131_bridge_runtime_read_io(runtime, 13) == 1);

    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x02);
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) != 0);

    p131_bridge_runtime_write_memory32(runtime, 0xD0000, 0x12345678U);
    CHECK(p131_bridge_runtime_read_memory32(runtime, 0xD0000) == 0x12345678U);

    p131_bridge_runtime_write_io(runtime, 9, 15);
    CHECK(p131_bridge_runtime_read_io(runtime, 9) == 15);
    p131_bridge_runtime_write_memory16(runtime, 0xD0100, 0xA55AU);
    CHECK(p131_bridge_runtime_read_memory16(runtime, 0xD0100) == 0xA55AU);

    // Bank 15 must not alias bank 0.
    p131_bridge_runtime_write_io(runtime, 9, 0);
    CHECK(p131_bridge_runtime_read_memory32(runtime, 0xD0000) == 0x12345678U);
    CHECK(p131_bridge_runtime_read_memory16(runtime, 0xD0100) == 0);
    p131_bridge_runtime_write_io(runtime, 9, 16);
    CHECK(p131_bridge_runtime_read_io(runtime, 9) == 0);

    // A multi-byte access crossing the 64 KiB aperture is rejected atomically.
    CHECK(p131_bridge_runtime_read_memory16(runtime, 0xDFFFF) == 0xFFFFU);

    p131_bridge_runtime_write_io(runtime, 0, 0x01);
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) == 0);
    p131_bridge_runtime_destroy(runtime);

    if (failures) {
        printf("PCem bridge runtime tests: %d failure(s)\n", failures);
        return 1;
    }
    puts("PCem bridge runtime tests: PASS");
    return 0;
}
