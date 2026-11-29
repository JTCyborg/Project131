#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "project131_ipc.h"

#include <stdint.h>
#include <string.h>

namespace {
static const char PIPE_NAME[] = "\\\\.\\pipe\\Project131.PCem.ZXBus.v1";
static const unsigned int MAX_PAYLOAD = 256;

enum {
    CMD_PING = 0x01,
    CMD_GET_INFO = 0x02,
    RESULT_OK = 0x00,
    RESULT_BAD_OPCODE = 0x01,
    RESULT_BAD_LENGTH = 0x02,
    RESULT_INTERNAL = 0x08
};

struct Request {
    uint8_t opcode;
    uint8_t sequence;
    uint16_t payload_length;
    uint8_t payload[MAX_PAYLOAD];
    uint8_t result;
    uint16_t response_length;
    uint8_t response[MAX_PAYLOAD];
    HANDLE completed;
    volatile LONG state; // 0 queued, 1 executing, 2 complete, 3 cancelled
};

static CRITICAL_SECTION g_queue_lock;
static HANDLE g_worker = NULL;
static HANDLE g_worker_started = NULL;
static volatile LONG g_stopping = 0;
static Request *g_pending = NULL;
static p131_ipc_get_info_fn g_get_info = NULL;
static p131_ipc_command_fn g_command = NULL;
static bool g_initialized = false;

static bool read_exact(HANDLE pipe, void *buffer, DWORD length) {
    uint8_t *out = static_cast<uint8_t *>(buffer);
    DWORD done = 0;
    while (done < length) {
        DWORD count = 0;
        if (!ReadFile(pipe, out + done, length - done, &count, NULL) || count == 0)
            return false;
        done += count;
    }
    return true;
}

static bool write_exact(HANDLE pipe, const void *buffer, DWORD length) {
    const uint8_t *in = static_cast<const uint8_t *>(buffer);
    DWORD done = 0;
    while (done < length) {
        DWORD count = 0;
        if (!WriteFile(pipe, in + done, length - done, &count, NULL) || count == 0)
            return false;
        done += count;
    }
    return true;
}

static void cancel_queued_request(Request *request) {
    EnterCriticalSection(&g_queue_lock);
    if (g_pending == request && InterlockedCompareExchange(&request->state, 3, 0) == 0)
        g_pending = NULL;
    LeaveCriticalSection(&g_queue_lock);
}

static bool submit_and_wait(HANDLE pipe, Request *request) {
    request->completed = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!request->completed)
        return false;

    EnterCriticalSection(&g_queue_lock);
    if (g_pending != NULL || InterlockedCompareExchange(&g_stopping, 0, 0) != 0) {
        LeaveCriticalSection(&g_queue_lock);
        CloseHandle(request->completed);
        request->completed = NULL;
        return false;
    }
    InterlockedExchange(&request->state, 0);
    g_pending = request;
    LeaveCriticalSection(&g_queue_lock);

    bool completed = false;
    while (InterlockedCompareExchange(&g_stopping, 0, 0) == 0) {
        if (WaitForSingleObject(request->completed, 40) == WAIT_OBJECT_0) {
            completed = true;
            break;
        }

        DWORD available = 0;
        if (!PeekNamedPipe(pipe, NULL, 0, NULL, &available, NULL)) {
            cancel_queued_request(request);
            // If the emulation thread already claimed it, wait until it releases
            // the stack-backed request before returning from this function.
            if (InterlockedCompareExchange(&request->state, 0, 0) == 1)
                WaitForSingleObject(request->completed, INFINITE);
            break;
        }
    }

    if (!completed && InterlockedCompareExchange(&request->state, 0, 0) == 1)
        WaitForSingleObject(request->completed, INFINITE);

    CloseHandle(request->completed);
    request->completed = NULL;
    return InterlockedCompareExchange(&request->state, 0, 0) == 2;
}

static void process_connection(HANDLE pipe) {
    for (;;) {
        uint8_t header[8];
        if (!read_exact(pipe, header, sizeof(header)))
            return;

        if (header[0] != 'Z' || header[1] != 'B' || header[2] != 'X' || header[3] != 1)
            return;

        const uint16_t length = static_cast<uint16_t>(header[6] | (header[7] << 8));
        if (length > MAX_PAYLOAD)
            return;

        Request request;
        memset(&request, 0, sizeof(request));
        request.opcode = header[4];
        request.sequence = header[5];
        request.payload_length = length;
        if (length && !read_exact(pipe, request.payload, length))
            return;

        if (!submit_and_wait(pipe, &request))
            return;

        uint8_t response_header[8] = {
            'Z', 'B', 'R', 1, request.result, request.sequence,
            static_cast<uint8_t>(request.response_length & 0xff),
            static_cast<uint8_t>(request.response_length >> 8)
        };
        if (request.response_length > MAX_PAYLOAD)
            return;
        if (!write_exact(pipe, response_header, sizeof(response_header)))
            return;
        if (request.response_length && !write_exact(pipe, request.response, request.response_length))
            return;
    }
}

static DWORD WINAPI pipe_worker(void *) {
    SetEvent(g_worker_started);
    while (InterlockedCompareExchange(&g_stopping, 0, 0) == 0) {
        HANDLE pipe = CreateNamedPipeA(
            PIPE_NAME, PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            1, 8 + MAX_PAYLOAD, 8 + MAX_PAYLOAD, 0, NULL);
        if (pipe == INVALID_HANDLE_VALUE) {
            Sleep(250);
            continue;
        }

        BOOL connected = ConnectNamedPipe(pipe, NULL) ?
            TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        if (connected && InterlockedCompareExchange(&g_stopping, 0, 0) == 0)
            process_connection(pipe);

        DisconnectNamedPipe(pipe);
        CloseHandle(pipe);
    }
    return 0;
}
} // namespace

extern "C" {

int p131_ipc_start(p131_ipc_get_info_fn get_info, p131_ipc_command_fn command) {
    if (g_initialized)
        return 1;
    InitializeCriticalSection(&g_queue_lock);
    g_get_info = get_info;
    g_command = command;
    InterlockedExchange(&g_stopping, 0);
    g_worker_started = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!g_worker_started) {
        DeleteCriticalSection(&g_queue_lock);
        return 0;
    }
    g_worker = CreateThread(NULL, 0, pipe_worker, NULL, 0, NULL);
    if (!g_worker) {
        CloseHandle(g_worker_started);
        g_worker_started = NULL;
        DeleteCriticalSection(&g_queue_lock);
        return 0;
    }
    if (WaitForSingleObject(g_worker_started, 5000) != WAIT_OBJECT_0) {
        InterlockedExchange(&g_stopping, 1);
        CancelSynchronousIo(g_worker);
        WaitForSingleObject(g_worker, INFINITE);
        CloseHandle(g_worker);
        CloseHandle(g_worker_started);
        g_worker = g_worker_started = NULL;
        DeleteCriticalSection(&g_queue_lock);
        return 0;
    }
    CloseHandle(g_worker_started);
    g_worker_started = NULL;
    g_initialized = true;
    return 1;
}

void p131_ipc_service(void) {
    if (!g_initialized)
        return;

    Request *request = NULL;
    EnterCriticalSection(&g_queue_lock);
    if (g_pending) {
        request = g_pending;
        g_pending = NULL;
        InterlockedExchange(&request->state, 1);
    }
    LeaveCriticalSection(&g_queue_lock);
    if (!request)
        return;

    request->result = RESULT_OK;
    request->response_length = 0;

    switch (request->opcode) {
    case CMD_PING:
        if (request->payload_length != 0) {
            request->result = RESULT_BAD_LENGTH;
            break;
        }
        request->response[0] = 1; // protocol major
        request->response[1] = 0; // protocol minor
        request->response[2] = 0x0f; // PING | GET_INFO | BLOCK_READ | BLOCK_WRITE
        request->response[3] = 0;
        request->response[4] = 0;
        request->response[5] = 0;
        request->response_length = 6;
        break;

    case CMD_GET_INFO:
        if (request->payload_length != 0) {
            request->result = RESULT_BAD_LENGTH;
            break;
        }
        if (!g_get_info) {
            request->result = RESULT_INTERNAL;
            break;
        }
        request->result = static_cast<uint8_t>(
            g_get_info(request->response, &request->response_length));
        if (request->response_length > MAX_PAYLOAD) {
            request->response_length = 0;
            request->result = RESULT_INTERNAL;
        }
        break;

    default:
        if (!g_command) {
            request->result = RESULT_BAD_OPCODE;
            break;
        }
        request->result = static_cast<uint8_t>(g_command(
            request->opcode, request->payload, request->payload_length,
            request->response, &request->response_length));
        if (request->response_length > MAX_PAYLOAD) {
            request->response_length = 0;
            request->result = RESULT_INTERNAL;
        }
        break;
    }

    InterlockedExchange(&request->state, 2);
    SetEvent(request->completed);
}

void p131_ipc_stop(void) {
    if (!g_initialized)
        return;
    InterlockedExchange(&g_stopping, 1);
    EnterCriticalSection(&g_queue_lock);
    if (g_pending) {
        Request *queued = g_pending;
        g_pending = NULL;
        InterlockedExchange(&queued->state, 3);
        SetEvent(queued->completed);
    }
    LeaveCriticalSection(&g_queue_lock);
    if (g_worker)
        CancelSynchronousIo(g_worker);
    if (g_worker)
        WaitForSingleObject(g_worker, INFINITE);
    if (g_worker)
        CloseHandle(g_worker);
    g_worker = NULL;
    g_get_info = NULL;
    g_command = NULL;
    EnterCriticalSection(&g_queue_lock);
    g_pending = NULL;
    LeaveCriticalSection(&g_queue_lock);
    DeleteCriticalSection(&g_queue_lock);
    g_initialized = false;
}

} // extern "C"
