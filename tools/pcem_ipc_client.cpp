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

    uint16_t length = static_cast<uint16_t>(header[6] | (header[7] << 8));
    if (length > 256)
        return false;
    if (length && !transfer_exact(pipe, response, length, false))
        return false;
    *response_length = length;
    *result = header[4];
    return true;
}

static void put_u32(uint8_t *p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v);
    p[1] = static_cast<uint8_t>(v >> 8);
    p[2] = static_cast<uint8_t>(v >> 16);
    p[3] = static_cast<uint8_t>(v >> 24);
}

int main() {
    HANDLE pipe = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 30; ++attempt) {
        pipe = CreateFileA(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, 0, NULL);
        if (pipe != INVALID_HANDLE_VALUE)
            break;
        DWORD error = GetLastError();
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
    uint32_t capabilities = static_cast<uint32_t>(response[2]) |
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

    uint32_t ram_bytes = static_cast<uint32_t>(response[2]) |
                         (static_cast<uint32_t>(response[3]) << 8) |
                         (static_cast<uint32_t>(response[4]) << 16) |
                         (static_cast<uint32_t>(response[5]) << 24);
    uint16_t machine_id = static_cast<uint16_t>(response[6] | (response[7] << 8));
    printf("[OK] GET_INFO: cpu_family=%u cpu_model=%02X RAM=%lu bytes (%lu MiB) machine_id=%04X\n",
           response[0], response[1],
           static_cast<unsigned long>(ram_bytes),
           static_cast<unsigned long>(ram_bytes / (1024U * 1024U)),
           machine_id);

    // Diagnostic scratch in transfer pool B. Run only with no Spectrum peer connected.
    const uint32_t scratch_offset = 0x000fd000U;
    const uint8_t pattern[16] = {
        0x50, 0x31, 0x33, 0x31, 0x5a, 0x58, 0x42, 0x55,
        0x53, 0xa5, 0x5a, 0x00, 0xff, 0x11, 0x22, 0x33
    };
    uint8_t write_request[6 + sizeof(pattern)];
    put_u32(write_request, scratch_offset);
    write_request[4] = static_cast<uint8_t>(sizeof(pattern));
    write_request[5] = 0;
    memcpy(write_request + 6, pattern, sizeof(pattern));
    if (!transact(pipe, 0x21, 0x43, write_request, sizeof(write_request),
                  response, &length, &result) ||
        result != 0 || length != 2 || response[0] != sizeof(pattern) || response[1] != 0) {
        printf("[ERROR] BLOCK_WRITE failed: result=%02X length=%u\n", result, length);
        CloseHandle(pipe);
        return 1;
    }
    puts("[OK] BLOCK_WRITE: 16 bytes written to bridge RAM.");

    uint8_t read_request[6];
    put_u32(read_request, scratch_offset);
    read_request[4] = static_cast<uint8_t>(sizeof(pattern));
    read_request[5] = 0;
    if (!transact(pipe, 0x20, 0x44, read_request, sizeof(read_request),
                  response, &length, &result) ||
        result != 0 || length != sizeof(pattern) ||
        memcmp(response, pattern, sizeof(pattern)) != 0) {
        printf("[ERROR] BLOCK_READ verification failed: result=%02X length=%u\n", result, length);
        CloseHandle(pipe);
        return 1;
    }
    puts("[OK] BLOCK_READ: 16 bytes verified.");

    uint8_t invalid_request[6];
    put_u32(invalid_request, 0x000fffffU);
    invalid_request[4] = 2;
    invalid_request[5] = 0;
    if (!transact(pipe, 0x20, 0x45, invalid_request, sizeof(invalid_request),
                  response, &length, &result) || result != 0x03 || length != 0) {
        printf("[ERROR] Out-of-range BLOCK_READ was not rejected: result=%02X length=%u\n",
               result, length);
        CloseHandle(pipe);
        return 1;
    }
    puts("[OK] BLOCK_READ: out-of-range request rejected.");

    CloseHandle(pipe);
    puts("[PASS] PCem named-pipe PING, GET_INFO and bridge RAM transfers completed.");
    return 0;
}
