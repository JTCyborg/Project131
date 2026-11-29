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

    // Named-pipe block transfer API operates on physical bridge offsets.
    uint8_t block_write[10] = {
        0x00, 0x10, 0x00, 0x00, // offset 0x1000
        0x04, 0x00,             // length 4
        0xDE, 0xAD, 0xBE, 0xEF
    };
    uint8_t block_response[256] = {};
    uint16_t block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x21, block_write, sizeof(block_write),
                                          block_response, &block_response_length) == 0);
    CHECK(block_response_length == 2);
    CHECK(block_response[0] == 4 && block_response[1] == 0);

    const uint8_t block_read[6] = {0x00, 0x10, 0x00, 0x00, 0x04, 0x00};
    block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x20, block_read, sizeof(block_read),
                                          block_response, &block_response_length) == 0);
    CHECK(block_response_length == 4);
    CHECK(block_response[0] == 0xDE && block_response[1] == 0xAD &&
          block_response[2] == 0xBE && block_response[3] == 0xEF);
    CHECK(p131_bridge_runtime_read_memory32(runtime, 0xD1000) == 0xEFBEADDEU);

    const uint8_t invalid_read[6] = {0xFF, 0xFF, 0x0F, 0x00, 0x02, 0x00};
    block_response_length = 99;
    CHECK(p131_bridge_runtime_ipc_command(0x20, invalid_read, sizeof(invalid_read),
                                          block_response, &block_response_length) == 0x03);
    CHECK(block_response_length == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x20, block_read, 5,
                                          block_response, &block_response_length) == 0x02);

    p131_bridge_runtime_write_io(runtime, 0, 0x01);
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) == 0);
    p131_bridge_runtime_destroy(runtime);
    block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x20, block_read, sizeof(block_read),
                                          block_response, &block_response_length) == 0x04);

    if (failures) {
        printf("PCem bridge runtime tests: %d failure(s)\n", failures);
        return 1;
    }
    puts("PCem bridge runtime tests: PASS");
    return 0;
}
