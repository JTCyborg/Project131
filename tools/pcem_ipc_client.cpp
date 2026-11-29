#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char PIPE_NAME[] = "\\\\.\\pipe\\Project131.PCem.ZXBus.v1";

static bool transfer_exact(HANDLE pipe, void *buffer, DWORD length, bool write_mode) {
    uint8_t *bytes = static_cast<uint8_t *>(buffer);
    DWORD done = 0;
    while (done < length) {
        DWORD count = 0;
        BOOL ok = write_mode
            ? WriteFile(pipe, bytes + done, length - done, &count, NULL)
            : ReadFile(pipe, bytes + done, length - done, &count, NULL);
        if (!ok || count == 0)
            return false;
        done += count;
    }
    return true;
}

static bool transact(HANDLE pipe, uint8_t opcode, uint8_t sequence,
                     const uint8_t *payload, uint16_t payload_length,
                     uint8_t *response, uint16_t *response_length,
                     uint8_t *result) {
    if (payload_length > 256)
        return false;
    uint8_t request[8] = {
        'Z', 'B', 'X', 1, opcode, sequence,
        static_cast<uint8_t>(payload_length & 0xff),
        static_cast<uint8_t>(payload_length >> 8)
    };
    uint8_t header[8];
    if (!transfer_exact(pipe, request, sizeof(request), true) ||
        (payload_length && !transfer_exact(pipe, const_cast<uint8_t *>(payload),
                                            payload_length, true)) ||
        !transfer_exact(pipe, header, sizeof(header), false))
        return false;
    if (header[0] != 'Z' || header[1] != 'B' || header[2] != 'R' ||
        header[3] != 1 || header[5] != sequence)
        return false;

    const uint16_t length = static_cast<uint16_t>(header[6] | (header[7] << 8));
    if (length > 256)
        return false;
    if (length && !transfer_exact(pipe, response, length, false))
        return false;
    *response_length = length;
    *result = header[4];
    return true;
}

int main(int argc, char **argv) {
    const bool simulate_spectrum = argc == 2 &&
        strcmp(argv[1], "--simulate-spectrum") == 0;
    const bool transfer_test = argc == 2 &&
        strcmp(argv[1], "--transfer-test") == 0;
    if (argc > 2 || (argc == 2 && !simulate_spectrum && !transfer_test)) {
        puts("Usage: PCEM_IPC_TEST.exe [--simulate-spectrum|--transfer-test]");
        return 2;
    }
    HANDLE pipe = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 30; ++attempt) {
        pipe = CreateFileA(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, 0, NULL);
        if (pipe != INVALID_HANDLE_VALUE)
            break;
        const DWORD error = GetLastError();
        if (error != ERROR_PIPE_BUSY && error != ERROR_FILE_NOT_FOUND) {
            printf("[ERROR] Cannot open PCem IPC pipe (error %lu).\n",
                   static_cast<unsigned long>(error));
            return 1;
        }
        WaitNamedPipeA(PIPE_NAME, 500);
    }
    if (pipe == INVALID_HANDLE_VALUE) {
        puts("[ERROR] Timed out waiting for PCem IPC endpoint.");
        return 1;
    }

    uint8_t response[256] = {};
    uint16_t length = 0;
    uint8_t result = 0xff;

    if (!transact(pipe, 0x01, 0x41, NULL, 0, response, &length, &result)) {
        puts("[ERROR] PING transport/framing failure.");
        CloseHandle(pipe);
        return 1;
    }
    if (result != 0 || length != 6 || response[0] != 1) {
        printf("[ERROR] PING rejected: result=%02X length=%u\n", result, length);
        CloseHandle(pipe);
        return 1;
    }
    const uint32_t capabilities = static_cast<uint32_t>(response[2]) |
        (static_cast<uint32_t>(response[3]) << 8) |
        (static_cast<uint32_t>(response[4]) << 16) |
        (static_cast<uint32_t>(response[5]) << 24);
    if ((capabilities & 0x0fU) != 0x0fU) {
        printf("[ERROR] PING did not advertise all bridge commands (capabilities=%08lX).\n",
               static_cast<unsigned long>(capabilities));
        CloseHandle(pipe);
        return 1;
    }
    printf("[OK] PING: protocol %u.%u capabilities=%08lX\n",
           response[0], response[1], static_cast<unsigned long>(capabilities));

    if (!transact(pipe, 0x02, 0x42, NULL, 0, response, &length, &result)) {
        puts("[ERROR] GET_INFO transport/framing failure.");
        CloseHandle(pipe);
        return 1;
    }
    if (result != 0 || length != 8) {
        printf("[ERROR] GET_INFO rejected: result=%02X length=%u\n", result, length);
        CloseHandle(pipe);
        return 1;
    }

    const uint32_t ram_bytes = static_cast<uint32_t>(response[2]) |
        (static_cast<uint32_t>(response[3]) << 8) |
        (static_cast<uint32_t>(response[4]) << 16) |
        (static_cast<uint32_t>(response[5]) << 24);
    const uint16_t machine_id = static_cast<uint16_t>(response[6] | (response[7] << 8));
    printf("[OK] GET_INFO: cpu_type=%u cpu_model=%02X RAM=%lu bytes (%lu MiB) machine_id=%04X\n",
           response[0], response[1],
           static_cast<unsigned long>(ram_bytes),
           static_cast<unsigned long>(ram_bytes / (1024U * 1024U)),
           machine_id);

    // Query session state without modifying the shared bridge RAM.
    if (!transact(pipe, 0x32, 0x43, NULL, 0, response, &length, &result) ||
        result != 0 || length != 12) {
        printf("[ERROR] SESSION_STATUS failed: result=%02X length=%u\n", result, length);
        CloseHandle(pipe);
        return 1;
    }
    const uint32_t generation = static_cast<uint32_t>(response[1]) |
        (static_cast<uint32_t>(response[2]) << 8) |
        (static_cast<uint32_t>(response[3]) << 16) |
        (static_cast<uint32_t>(response[4]) << 24);
    printf("[OK] SESSION_STATUS: state=%u generation=%lu flags=%02X\n",
           response[0], static_cast<unsigned long>(generation), response[11]);

    if (transfer_test) {
        if (response[0] != 3) {
            printf("[ERROR] BLOCK transfer requires SESSION_READY (state=%u).\\n", response[0]);
            CloseHandle(pipe);
            return 1;
        }
        // Read the pattern written by the DOS guest through its ISA aperture.
        const uint8_t read_pc[6] = {0x00,0x50,0x00,0x00,0x10,0x00};
        if (!transact(pipe, 0x20, 0x70, read_pc, sizeof(read_pc),
                      response, &length, &result) || result != 0 || length != 16) {
            printf("[ERROR] BLOCK_READ of PC pattern failed: result=%02X length=%u\\n",
                   result, length);
            CloseHandle(pipe);
            return 1;
        }
        for (unsigned int i = 0; i < 16; ++i) {
            const uint8_t expected = static_cast<uint8_t>(0x31U + i * 13U);
            if (response[i] != expected) {
                printf("[ERROR] PC pattern mismatch at byte %u: got=%02X expected=%02X\\n",
                       i, response[i], expected);
                CloseHandle(pipe);
                return 1;
            }
        }
        puts("[OK] Spectrum IPC read the 16-byte pattern written by DOS through ISA aperture.");

        // Write the reverse-direction pattern for the DOS guest to verify.
        uint8_t write_spectrum[22] = {0x00,0x60,0x00,0x00,0x10,0x00};
        for (unsigned int i = 0; i < 16; ++i)
            write_spectrum[6 + i] = static_cast<uint8_t>(0xA7U ^ (i * 7U));
        if (!transact(pipe, 0x21, 0x71, write_spectrum, sizeof(write_spectrum),
                      response, &length, &result) || result != 0 ||
            length != 2 || response[0] != 16 || response[1] != 0) {
            printf("[ERROR] BLOCK_WRITE to Spectrum test range failed: result=%02X length=%u\\n",
                   result, length);
            CloseHandle(pipe);
            return 1;
        }
        puts("[OK] Spectrum IPC wrote the 16-byte reverse pattern for DOS verification.");
        CloseHandle(pipe);
        puts("[PASS] Live PCem bidirectional bridge-memory transfer completed; DOS must verify the reverse pattern.");
        return 0;
    }

    if (simulate_spectrum) {
        // Software-side Spectrum endpoint simulation over IPC only.
        // This does not emulate Z80 cycles or a physical ZXBus adapter.
        const uint8_t spectrum_hello[9] = {
            0x50, 0x53, 1, 0, 0x0f, 0, 0, 0, 3
        };
        if (!transact(pipe, 0x30, 0x50, spectrum_hello,
                      sizeof(spectrum_hello), response, &length, &result) ||
            result != 0 || length != 0) {
            printf("[ERROR] Simulated Spectrum HELLO failed: result=%02X length=%u\n",
                   result, length);
            CloseHandle(pipe);
            return 1;
        }
        puts("[OK] SIMULATED SPECTRUM: HELLO accepted.");

        if (!transact(pipe, 0x32, 0x51, NULL, 0, response, &length, &result) ||
            result != 0 || length != 12 || response[0] != 2) {
            printf("[ERROR] Expected NEGOTIATING after Spectrum HELLO: result=%02X length=%u state=%u\n",
                   result, length, length ? response[0] : 0xff);
            CloseHandle(pipe);
            return 1;
        }
        const uint32_t session_generation =
            static_cast<uint32_t>(response[1]) |
            (static_cast<uint32_t>(response[2]) << 8) |
            (static_cast<uint32_t>(response[3]) << 16) |
            (static_cast<uint32_t>(response[4]) << 24);
        const uint8_t spectrum_role = response[5];
        const uint8_t pc_role = response[6];
        printf("[OK] NEGOTIATING: generation=%lu spectrum_role=%u pc_role=%u flags=%02X\n",
               static_cast<unsigned long>(session_generation),
               spectrum_role, pc_role, response[11]);

        uint8_t confirm[5] = {
            static_cast<uint8_t>(session_generation & 0xff),
            static_cast<uint8_t>((session_generation >> 8) & 0xff),
            static_cast<uint8_t>((session_generation >> 16) & 0xff),
            static_cast<uint8_t>((session_generation >> 24) & 0xff),
            spectrum_role
        };
        if (!transact(pipe, 0x31, 0x52, confirm, sizeof(confirm),
                      response, &length, &result) || result != 0) {
            printf("[ERROR] Simulated Spectrum ROLE_CONFIRM failed: result=%02X length=%u\n",
                   result, length);
            CloseHandle(pipe);
            return 1;
        }
        if (!transact(pipe, 0x32, 0x53, NULL, 0, response, &length, &result) ||
            result != 0 || length != 12 || response[0] != 2 ||
            (response[11] & 0x04) == 0 || (response[11] & 0x08) != 0) {
            printf("[ERROR] Spectrum confirmation state invalid: result=%02X length=%u state=%u flags=%02X\n",
                   result, length, length ? response[0] : 0xff,
                   length == 12 ? response[11] : 0);
            CloseHandle(pipe);
            return 1;
        }
        puts("[OK] SPECTRUM ROLE_CONFIRM accepted; waiting for PC guest confirmation.");
    }

    CloseHandle(pipe);
    puts("[PASS] PCem named-pipe PING, GET_INFO and SESSION_STATUS completed.");
    return 0;
}
