#include "std.h"
#include "i486/spectrum_zxbus.h"
#include "i486/zxbus.h"
#include "i486/zxbus.cpp"

namespace {
static const char PIPE_NAME[] = "\\\\.\\pipe\\Project131.PCem.ZXBus.v1";
static const unsigned int PORT_BASE = 0xD0;
static const unsigned int PORT_MASK = 0xF0;
static const unsigned int REG_BANK = 0x09;
static const unsigned int REG_ID0 = 0x0A;
static const unsigned int REG_ID1 = 0x0B;
static const unsigned int REG_ID2 = 0x0C;
static const unsigned int REG_VERSION = 0x0D;
static const unsigned int IPC_MAX_PAYLOAD = 256;

class SpectrumZxBus;
static SpectrumZxBus *g_device = NULL;

class SpectrumZxBus {
public:
    SpectrumZxBus()
        : pipe_(INVALID_HANDLE_VALUE), sequence_(0x60), bank_(0),
          hello_sent_(false), confirmed_generation_(0), session_ready_(false) {
        g_device = this;
        atexit(spectrum_zxbus_shutdown);
    }

    bool handles(unsigned port) const {
        return (port & 0xFFU & PORT_MASK) == PORT_BASE;
    }

    bool read(unsigned port, unsigned char &value) {
        if (!handles(port)) return false;
        ensure_session();
        const unsigned reg = port & 0x0FU;
        if (reg == REG_BANK) value = bank_;
        else if (reg == REG_ID0) value = 'Z';
        else if (reg == REG_ID1) value = 'X';
        else if (reg == REG_ID2) value = 'B';
        else if (reg == REG_VERSION) value = 1;
        else if (reg <= i486::zxbus::REG_IRQ_MASK)
            value = mailbox_.read_register((unsigned char)reg);
        else value = 0xFF;
        return true;
    }

    bool write(unsigned port, unsigned char value) {
        if (!handles(port)) return false;
        const unsigned reg = port & 0x0FU;
        if (reg == REG_BANK) {
            if (value < 16) bank_ = value;
            return true;
        }
        if (reg > i486::zxbus::REG_IRQ_MASK) return true;

        if (!(reg == i486::zxbus::REG_CONTROL && (value & i486::zxbus::CONTROL_RESET)))
            ensure_session();

        if (reg == i486::zxbus::REG_CONTROL &&
            (value & i486::zxbus::CONTROL_RESET)) {
            send_disconnect();
            mailbox_.write_register((unsigned char)reg, value);
            hello_sent_ = false;
            confirmed_generation_ = 0;
            session_ready_ = false;
            return true;
        }

        mailbox_.write_register((unsigned char)reg, value);
        if (reg == i486::zxbus::REG_COMMAND && mailbox_.command_pending())
            process_command();
        return true;
    }

    void shutdown() {
        send_disconnect();
        if (pipe_ != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe_);
            pipe_ = INVALID_HANDLE_VALUE;
        }
    }

private:
    HANDLE pipe_;
    unsigned char sequence_;
    unsigned char bank_;
    bool hello_sent_;
    uint32_t confirmed_generation_;
    bool session_ready_;
    i486::zxbus::Mailbox mailbox_;

    bool open_pipe() {
        if (pipe_ != INVALID_HANDLE_VALUE) return true;
        for (unsigned int attempt = 0; attempt < 3; ++attempt) {
            pipe_ = CreateFileA(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0,
                                NULL, OPEN_EXISTING, 0, NULL);
            if (pipe_ != INVALID_HANDLE_VALUE) return true;
            const DWORD error = GetLastError();
            if (error != ERROR_PIPE_BUSY && error != ERROR_FILE_NOT_FOUND)
                return false;
            WaitNamedPipeA(PIPE_NAME, 100);
        }
        return false;
    }

    bool transfer_exact(void *buffer, DWORD length, bool write_mode) {
        unsigned char *bytes = (unsigned char *)buffer;
        DWORD done = 0;
        while (done < length) {
            DWORD count = 0;
            BOOL ok = write_mode
                ? WriteFile(pipe_, bytes + done, length - done, &count, NULL)
                : ReadFile(pipe_, bytes + done, length - done, &count, NULL);
            if (!ok || count == 0) return false;
            done += count;
        }
        return true;
    }

    bool transact(unsigned char opcode, const unsigned char *payload,
                  unsigned int payload_length, unsigned char *response,
                  unsigned int &response_length, unsigned char &result) {
        response_length = 0;
        if (payload_length > IPC_MAX_PAYLOAD || !open_pipe()) return false;
        unsigned char request[8] = {
            'Z','B','X',1,opcode,++sequence_,
            (unsigned char)(payload_length & 0xFFU),
            (unsigned char)(payload_length >> 8)
        };
        unsigned char header[8];
        if (!transfer_exact(request, sizeof(request), true) ||
            (payload_length && !transfer_exact((void *)payload, payload_length, true)) ||
            !transfer_exact(header, sizeof(header), false) ||
            header[0] != 'Z' || header[1] != 'B' || header[2] != 'R' ||
            header[3] != 1 || header[5] != request[5]) {
            drop_pipe();
            return false;
        }
        const unsigned int length = (unsigned int)header[6] |
                                    ((unsigned int)header[7] << 8);
        if (length > IPC_MAX_PAYLOAD ||
            (length && !transfer_exact(response, length, false))) {
            drop_pipe();
            return false;
        }
        response_length = length;
        result = header[4];
        return true;
    }

    void drop_pipe() {
        if (pipe_ != INVALID_HANDLE_VALUE) CloseHandle(pipe_);
        pipe_ = INVALID_HANDLE_VALUE;
        hello_sent_ = false;
        confirmed_generation_ = 0;
        session_ready_ = false;
    }

    bool ensure_session() {
        unsigned char response[IPC_MAX_PAYLOAD] = {};
        unsigned int length = 0;
        unsigned char result = 0xFF;
        if (!open_pipe()) return false;

        if (!hello_sent_) {
            const unsigned char hello[9] = {
                0x50,0x53,1,0,0x0F,0,0,0,3
            };
            if (!transact(0x30, hello, sizeof(hello), response, length, result) ||
                result != 0 || length != 0)
                return false;
            hello_sent_ = true;
        }

        if (!transact(0x32, NULL, 0, response, length, result) ||
            result != 0 || length != 12)
            return false;

        unsigned int state = response[0];
        uint32_t generation = (uint32_t)response[1] |
            ((uint32_t)response[2] << 8) |
            ((uint32_t)response[3] << 16) |
            ((uint32_t)response[4] << 24);

        if (state == 2 && confirmed_generation_ != generation) {
            unsigned char confirm[5] = {
                (unsigned char)generation, (unsigned char)(generation >> 8),
                (unsigned char)(generation >> 16), (unsigned char)(generation >> 24),
                response[5]
            };
            if (!transact(0x31, confirm, sizeof(confirm), response, length, result) ||
                result != 0)
                return false;
            confirmed_generation_ = generation;
            if (!transact(0x32, NULL, 0, response, length, result) ||
                result != 0 || length != 12)
                return false;
            state = response[0];
            generation = (uint32_t)response[1] |
                ((uint32_t)response[2] << 8) |
                ((uint32_t)response[3] << 16) |
                ((uint32_t)response[4] << 24);
        }

        session_ready_ = (state == 3);
        if (!session_ready_ && state != 2 && state != 1)
            confirmed_generation_ = 0;
        return session_ready_;
    }

    void process_command() {
        unsigned char opcode = 0, sequence = 0;
        unsigned char request[256], response[256];
        unsigned int request_length = 0, response_length = 0;
        unsigned char result = 0x08;
        if (!mailbox_.take_command(opcode, sequence, request,
                                   sizeof(request), request_length))
            return;

        ensure_session();

        unsigned char wire_request[256];
        unsigned int wire_length = request_length;
        const unsigned char *wire_data = request;
        if (opcode == 0x20 && request_length == 4) {
            const unsigned int offset16 = (unsigned int)request[0] | ((unsigned int)request[1] << 8);
            const unsigned int count = (unsigned int)request[2] | ((unsigned int)request[3] << 8);
            if (!count || count > 250 || offset16 + count > 0x10000U) {
                mailbox_.complete(sequence, 0x02, NULL, 0);
                return;
            }
            const uint32_t offset = ((uint32_t)bank_ << 16) | offset16;
            wire_request[0]=(unsigned char)offset;
            wire_request[1]=(unsigned char)(offset >> 8);
            wire_request[2]=(unsigned char)(offset >> 16);
            wire_request[3]=(unsigned char)(offset >> 24);
            wire_request[4]=request[2]; wire_request[5]=request[3];
            wire_data=wire_request; wire_length=6;
        } else if (opcode == 0x21 && request_length >= 4) {
            const unsigned int offset16 = (unsigned int)request[0] | ((unsigned int)request[1] << 8);
            const unsigned int count = (unsigned int)request[2] |
                                       ((unsigned int)request[3] << 8);
            if (!count || count > 250 || request_length != 4 + count ||
                offset16 + count > 0x10000U) {
                result = 0x02;
                mailbox_.complete(sequence, result, NULL, 0);
                return;
            }
            const uint32_t offset = ((uint32_t)bank_ << 16) |
                (uint32_t)(request[0] | ((uint16_t)request[1] << 8));
            wire_request[0]=(unsigned char)offset;
            wire_request[1]=(unsigned char)(offset >> 8);
            wire_request[2]=(unsigned char)(offset >> 16);
            wire_request[3]=(unsigned char)(offset >> 24);
            wire_request[4]=request[2]; wire_request[5]=request[3];
            memcpy(wire_request + 6, request + 4, count);
            wire_data=wire_request; wire_length=6 + count;
        }

        if (!transact(opcode, wire_data, wire_length, response,
                      response_length, result))
            result = 0x08;
        mailbox_.complete(sequence, result,
                          response_length ? response : NULL, response_length);
    }

    void send_disconnect() {
        if (pipe_ == INVALID_HANDLE_VALUE) return;
        unsigned char response[IPC_MAX_PAYLOAD];
        unsigned int length = 0;
        unsigned char result = 0xFF;
        transact(0x33, NULL, 0, response, length, result);
    }
};

static SpectrumZxBus &device() {
    static SpectrumZxBus instance;
    return instance;
}
}

bool spectrum_zxbus_port_read(unsigned port, unsigned char &value) {
    return device().read(port, value);
}
bool spectrum_zxbus_port_write(unsigned port, unsigned char value) {
    return device().write(port, value);
}
void spectrum_zxbus_shutdown() {
    if (g_device) g_device->shutdown();
}
