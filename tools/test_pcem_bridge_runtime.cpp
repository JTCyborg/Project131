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

    // Symmetric session: Spectrum HELLO + its confirmation is not enough;
    // PC must independently confirm the negotiated role through ISA mailbox.
    const uint8_t spectrum_hello[9] = {
        0x50, 0x53, 1, 0, 0x0F, 0, 0, 0, 3
    }; // ID=SP, protocol 1.0, capabilities 0x0F, ROLE_PEER
    uint8_t session_status[256] = {};
    const uint8_t empty_request[1] = {0};
    uint16_t session_status_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x30, spectrum_hello,
          sizeof(spectrum_hello), session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status_length == 12 && session_status[0] == 2);
    const uint32_t generation = (uint32_t)session_status[1] |
        ((uint32_t)session_status[2] << 8) |
        ((uint32_t)session_status[3] << 16) |
        ((uint32_t)session_status[4] << 24);
    uint8_t spectrum_confirm[5] = {
        (uint8_t)generation, (uint8_t)(generation >> 8),
        (uint8_t)(generation >> 16), (uint8_t)(generation >> 24), 3
    };
    CHECK(p131_bridge_runtime_ipc_command(0x31, spectrum_confirm,
          sizeof(spectrum_confirm), session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 2); // still NEGOTIATING

    // PC endpoint confirms via the guest-visible ISA mailbox.
    p131_bridge_runtime_write_io(runtime, 5, 5);
    p131_bridge_runtime_write_io(runtime, 6, 0);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)generation);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(generation >> 8));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(generation >> 16));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(generation >> 24));
    p131_bridge_runtime_write_io(runtime, 7, 3);
    p131_bridge_runtime_write_io(runtime, 4, 0x44);
    p131_bridge_runtime_write_io(runtime, 2, 0x31);
    p131_bridge_runtime_service();
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x04) != 0);
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 3); // SESSION_READY only after both confirmations

    // Explicit Spectrum disconnect invalidates the negotiated generation.
    CHECK(p131_bridge_runtime_ipc_command(0x33, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 1); // WAIT_PEER

    p131_bridge_runtime_write_io(runtime, 0, 0x01);
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) == 0);
    p131_bridge_runtime_service(); // mailbox reset disconnects the PC endpoint
    CHECK(p131_bridge_runtime_ipc_command(0x32, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 0); // both endpoints detached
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
