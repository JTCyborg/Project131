#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>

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
                     uint8_t *response, uint16_t *response_length,
                     uint8_t *result) {
    const uint8_t request[8] = {
        'Z', 'B', 'X', 1, opcode, sequence, 0, 0
    };
    uint8_t header[8];
    if (!transfer_exact(pipe, const_cast<uint8_t *>(request), sizeof(request), true) ||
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

    if (!transact(pipe, 0x01, 0x41, response, &length, &result)) {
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
    if ((capabilities & 0x03U) != 0x03U) {
        printf("[ERROR] PING did not advertise PING and GET_INFO (capabilities=%08lX).\n",
               static_cast<unsigned long>(capabilities));
        CloseHandle(pipe);
        return 1;
    }
    printf("[OK] PING: protocol %u.%u capabilities=%08lX\n",
           response[0], response[1], static_cast<unsigned long>(capabilities));

    if (!transact(pipe, 0x02, 0x42, response, &length, &result)) {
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

    CloseHandle(pipe);
    puts("[PASS] PCem named-pipe IPC PING and GET_INFO completed.");
    return 0;
}
