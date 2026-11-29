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

    // Bulk transfers are unavailable until both endpoints confirm the session.
    uint8_t block_response[256] = {};
    uint16_t block_response_length = 99;
    const uint8_t block_read[6] = {0x00, 0x10, 0x00, 0x00, 0x04, 0x00};
    CHECK(p131_bridge_runtime_ipc_command(0x20, block_read, sizeof(block_read),
                                          block_response, &block_response_length) == 0x06);
    CHECK(block_response_length == 0);

    // Symmetric session: Spectrum HELLO + its confirmation is not enough;
    // PC must independently confirm the negotiated role through ISA mailbox.
    const uint8_t spectrum_hello[9] = {
        0x50, 0x53, 1, 0, 0x0F, 0, 0, 0, 3
    }; // ID=SP, protocol 1.0, capabilities 0x0F, ROLE_PEER
    uint8_t session_status[256] = {};
    const uint8_t empty_request[1] = {0};
    uint16_t session_status_length = 0;

    // The PC endpoint must announce itself through its own guest mailbox;
    // runtime construction alone must not mark it present.
    const uint8_t pc_hello[9] = {
        0x43, 0x50, 1, 0, 0x0F, 0, 0, 0, 3
    }; // ID=PC, protocol 1.0, capabilities 0x0F, ROLE_PEER
    p131_bridge_runtime_write_io(runtime, 5, sizeof(pc_hello));
    p131_bridge_runtime_write_io(runtime, 6, 0);
    for (unsigned int i = 0; i < sizeof(pc_hello); ++i)
        p131_bridge_runtime_write_io(runtime, 7, pc_hello[i]);
    p131_bridge_runtime_write_io(runtime, 4, 0x40);
    p131_bridge_runtime_write_io(runtime, 2, 0x30);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status_length == 12 && session_status[0] == 1);
    CHECK((session_status[11] & 0x02) != 0);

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

    // Spectrum writes; the PC endpoint reads the same physical bridge bytes
    // through its guest-visible mailbox command path.
    const uint8_t spectrum_write[10] = {
        0x00, 0x30, 0x00, 0x00, 0x04, 0x00,
        0xDE, 0xAD, 0xBE, 0xEF
    };
    block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x21, spectrum_write,
          sizeof(spectrum_write), block_response, &block_response_length) == 0);
    CHECK(block_response_length == 2 && block_response[0] == 4 &&
          block_response[1] == 0);

    // PC endpoint issues BLOCK_READ (0x20) via ISA mailbox.
    p131_bridge_runtime_write_io(runtime, 5, 6);
    p131_bridge_runtime_write_io(runtime, 6, 0);
    const uint8_t pc_read_request[6] = {0x00,0x30,0x00,0x00,0x04,0x00};
    for (unsigned int i = 0; i < sizeof(pc_read_request); ++i)
        p131_bridge_runtime_write_io(runtime, 7, pc_read_request[i]);
    p131_bridge_runtime_write_io(runtime, 4, 0x51);
    p131_bridge_runtime_write_io(runtime, 2, 0x20);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    CHECK(p131_bridge_runtime_read_io(runtime, 5) == 4);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 0xDE);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 0xAD);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 0xBE);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 0xEF);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);

    // PC endpoint writes a different range; Spectrum reads it over IPC.
    const uint8_t pc_write_request[10] = {
        0x00,0x40,0x00,0x00,0x04,0x00,0x11,0x22,0x33,0x44
    };
    p131_bridge_runtime_write_io(runtime, 5, sizeof(pc_write_request));
    p131_bridge_runtime_write_io(runtime, 6, 0);
    for (unsigned int i = 0; i < sizeof(pc_write_request); ++i)
        p131_bridge_runtime_write_io(runtime, 7, pc_write_request[i]);
    p131_bridge_runtime_write_io(runtime, 4, 0x52);
    p131_bridge_runtime_write_io(runtime, 2, 0x21);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    CHECK(p131_bridge_runtime_read_io(runtime, 5) == 2);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 4);
    CHECK(p131_bridge_runtime_read_io(runtime, 7) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);

    const uint8_t spectrum_read[6] = {0x00,0x40,0x00,0x00,0x04,0x00};
    block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x20, spectrum_read,
          sizeof(spectrum_read), block_response, &block_response_length) == 0);
    CHECK(block_response_length == 4 && block_response[0] == 0x11 &&
          block_response[1] == 0x22 && block_response[2] == 0x33 &&
          block_response[3] == 0x44);

    const uint8_t invalid_read[6] = {0xFF, 0xFF, 0x0F, 0x00, 0x02, 0x00};
    block_response_length = 99;
    CHECK(p131_bridge_runtime_ipc_command(0x20, invalid_read, sizeof(invalid_read),
                                          block_response, &block_response_length) == 0x04);
    CHECK(block_response_length == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x20, spectrum_read, 5,
                                          block_response, &block_response_length) == 0x02);

    // Spectrum disconnect invalidates the generation and blocks transfers.
    CHECK(p131_bridge_runtime_ipc_command(0x33, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 1); // WAIT_PEER
    const uint32_t stale_generation = generation;
    uint8_t stale_confirm[5] = {
        (uint8_t)stale_generation, (uint8_t)(stale_generation >> 8),
        (uint8_t)(stale_generation >> 16), (uint8_t)(stale_generation >> 24), 3
    };
    CHECK(p131_bridge_runtime_ipc_command(0x31, stale_confirm,
          sizeof(stale_confirm), session_status, &session_status_length) == 0x0A);
    CHECK(p131_bridge_runtime_ipc_command(0x20, spectrum_read,
          sizeof(spectrum_read), block_response, &block_response_length) == 0x06);

    // Spectrum reconnects with a new HELLO; both endpoints must confirm again.
    CHECK(p131_bridge_runtime_ipc_command(0x30, spectrum_hello,
          sizeof(spectrum_hello), session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 2);
    uint32_t reconnect_generation = (uint32_t)session_status[1] |
        ((uint32_t)session_status[2] << 8) |
        ((uint32_t)session_status[3] << 16) |
        ((uint32_t)session_status[4] << 24);
    p131_bridge_runtime_write_io(runtime, 5, 5);
    p131_bridge_runtime_write_io(runtime, 6, 0);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)reconnect_generation);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 8));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 16));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 24));
    p131_bridge_runtime_write_io(runtime, 7, 3);
    p131_bridge_runtime_write_io(runtime, 4, 0x61);
    p131_bridge_runtime_write_io(runtime, 2, 0x31);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);
    uint8_t reconnect_confirm[5] = {
        (uint8_t)reconnect_generation, (uint8_t)(reconnect_generation >> 8),
        (uint8_t)(reconnect_generation >> 16), (uint8_t)(reconnect_generation >> 24), 3
    };
    CHECK(p131_bridge_runtime_ipc_command(0x31, reconnect_confirm,
          sizeof(reconnect_confirm), session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 3);

    // Resetting the PC mailbox disconnects only PC and invalidates the session.
    p131_bridge_runtime_write_io(runtime, 0, 0x01);
    CHECK((p131_bridge_runtime_read_io(runtime, 1) & 0x01) == 0);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_ipc_command(0x32, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 1); // Spectrum remains present

    // PC guest software can initialize again after releasing mailbox reset.
    p131_bridge_runtime_write_io(runtime, 0, 0x02);
    p131_bridge_runtime_write_io(runtime, 5, sizeof(pc_hello));
    p131_bridge_runtime_write_io(runtime, 6, 0);
    for (unsigned int i = 0; i < sizeof(pc_hello); ++i)
        p131_bridge_runtime_write_io(runtime, 7, pc_hello[i]);
    p131_bridge_runtime_write_io(runtime, 4, 0x62);
    p131_bridge_runtime_write_io(runtime, 2, 0x30);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 2);
    reconnect_generation = (uint32_t)session_status[1] |
        ((uint32_t)session_status[2] << 8) |
        ((uint32_t)session_status[3] << 16) |
        ((uint32_t)session_status[4] << 24);
    p131_bridge_runtime_write_io(runtime, 5, 5);
    p131_bridge_runtime_write_io(runtime, 6, 0);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)reconnect_generation);
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 8));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 16));
    p131_bridge_runtime_write_io(runtime, 7, (uint8_t)(reconnect_generation >> 24));
    p131_bridge_runtime_write_io(runtime, 7, 3);
    p131_bridge_runtime_write_io(runtime, 4, 0x63);
    p131_bridge_runtime_write_io(runtime, 2, 0x31);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_read_io(runtime, 3) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x04);
    reconnect_confirm[0] = (uint8_t)reconnect_generation;
    reconnect_confirm[1] = (uint8_t)(reconnect_generation >> 8);
    reconnect_confirm[2] = (uint8_t)(reconnect_generation >> 16);
    reconnect_confirm[3] = (uint8_t)(reconnect_generation >> 24);
    CHECK(p131_bridge_runtime_ipc_command(0x31, reconnect_confirm,
          sizeof(reconnect_confirm), session_status, &session_status_length) == 0);
    CHECK(p131_bridge_runtime_ipc_command(0x32, 0, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 3);

    // Final disconnect of both endpoints returns the bridge to DETACHED.
    CHECK(p131_bridge_runtime_ipc_command(0x33, empty_request, 0,
          session_status, &session_status_length) == 0);
    p131_bridge_runtime_write_io(runtime, 0, 0x01);
    p131_bridge_runtime_service();
    CHECK(p131_bridge_runtime_ipc_command(0x32, empty_request, 0,
          session_status, &session_status_length) == 0);
    CHECK(session_status[0] == 0);
    p131_bridge_runtime_destroy(runtime);
    block_response_length = 0;
    CHECK(p131_bridge_runtime_ipc_command(0x20, block_read, sizeof(block_read),
                                          block_response, &block_response_length) == 0x08);

    if (failures) {
        printf("PCem bridge runtime tests: %d failure(s)\n", failures);
        return 1;
    }
    puts("PCem bridge runtime tests: PASS");
    return 0;
}
