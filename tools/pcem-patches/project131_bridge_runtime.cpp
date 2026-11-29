#include "project131_bridge_runtime.h"

#include "isa_bridge_device.h"

#include <new>

using i486::bridge::BridgeMemory;
using i486::bridge::IsaBridgeDevice;
using i486::bridge::ISA_BRIDGE_DEFAULT_APERTURE_SIZE;
using i486::bridge::BRIDGE_RAM_SIZE;

static Project131BridgeRuntime *g_active_runtime = 0;

struct Project131BridgeRuntime {
    BridgeMemory memory;
    IsaBridgeDevice isa;

    explicit Project131BridgeRuntime(uint32_t memory_base)
        : memory(), isa(memory, memory_base, ISA_BRIDGE_DEFAULT_APERTURE_SIZE, 0) {}
};

extern "C" {

void *p131_bridge_runtime_create(uint32_t memory_base) {
    try {
        Project131BridgeRuntime *runtime =
            new (std::nothrow) Project131BridgeRuntime(memory_base);
        if (!runtime)
            return 0;
        if (!runtime->isa.configured()) {
            delete runtime;
            return 0;
        }
        g_active_runtime = runtime;
        return runtime;
    } catch (...) {
        return 0;
    }
}

void p131_bridge_runtime_destroy(void *opaque) {
    Project131BridgeRuntime *runtime = static_cast<Project131BridgeRuntime *>(opaque);
    if (g_active_runtime == runtime)
        g_active_runtime = 0;
    delete runtime;
}

uint8_t p131_bridge_runtime_read_io(void *opaque, uint8_t offset) {
    if (!opaque)
        return 0xff;
    return static_cast<Project131BridgeRuntime *>(opaque)->isa.read_io(offset);
}

void p131_bridge_runtime_write_io(void *opaque, uint8_t offset, uint8_t value) {
    if (opaque)
        static_cast<Project131BridgeRuntime *>(opaque)->isa.write_io(offset, value);
}

uint8_t p131_bridge_runtime_read_memory8(void *opaque, uint32_t address) {
    uint8_t value = 0xff;
    if (!opaque || !static_cast<Project131BridgeRuntime *>(opaque)->isa.read_memory(address, &value, sizeof(value)))
        return 0xff;
    return value;
}

uint16_t p131_bridge_runtime_read_memory16(void *opaque, uint32_t address) {
    uint8_t bytes[2] = {0xff, 0xff};
    if (!opaque || !static_cast<Project131BridgeRuntime *>(opaque)->isa.read_memory(address, bytes, sizeof(bytes)))
        return 0xffff;
    return static_cast<uint16_t>(bytes[0] | (static_cast<uint16_t>(bytes[1]) << 8));
}

uint32_t p131_bridge_runtime_read_memory32(void *opaque, uint32_t address) {
    uint8_t bytes[4] = {0xff, 0xff, 0xff, 0xff};
    if (!opaque || !static_cast<Project131BridgeRuntime *>(opaque)->isa.read_memory(address, bytes, sizeof(bytes)))
        return 0xffffffffU;
    return static_cast<uint32_t>(bytes[0]) |
           (static_cast<uint32_t>(bytes[1]) << 8) |
           (static_cast<uint32_t>(bytes[2]) << 16) |
           (static_cast<uint32_t>(bytes[3]) << 24);
}

void p131_bridge_runtime_write_memory8(void *opaque, uint32_t address, uint8_t value) {
    if (opaque)
        static_cast<Project131BridgeRuntime *>(opaque)->isa.write_memory(address, &value, sizeof(value));
}

void p131_bridge_runtime_write_memory16(void *opaque, uint32_t address, uint16_t value) {
    const uint8_t bytes[2] = {static_cast<uint8_t>(value), static_cast<uint8_t>(value >> 8)};
    if (opaque)
        static_cast<Project131BridgeRuntime *>(opaque)->isa.write_memory(address, bytes, sizeof(bytes));
}

void p131_bridge_runtime_write_memory32(void *opaque, uint32_t address, uint32_t value) {
    const uint8_t bytes[4] = {
        static_cast<uint8_t>(value),
        static_cast<uint8_t>(value >> 8),
        static_cast<uint8_t>(value >> 16),
        static_cast<uint8_t>(value >> 24)
    };
    if (opaque)
        static_cast<Project131BridgeRuntime *>(opaque)->isa.write_memory(address, bytes, sizeof(bytes));
}

int p131_bridge_runtime_ipc_command(uint8_t opcode, const uint8_t *request,
                                    uint16_t request_length, uint8_t *response,
                                    uint16_t *response_length) {
    if (!response_length)
        return 0x08;
    *response_length = 0;
    if (!g_active_runtime)
        return 0x04;
    if (!request || !response)
        return 0x02;

    if (opcode == 0x20) { // BLOCK_READ: offset:u32, length:u16
        if (request_length != 6)
            return 0x02;
        const uint32_t offset = static_cast<uint32_t>(request[0]) |
            (static_cast<uint32_t>(request[1]) << 8) |
            (static_cast<uint32_t>(request[2]) << 16) |
            (static_cast<uint32_t>(request[3]) << 24);
        const uint16_t length = static_cast<uint16_t>(request[4] |
            (static_cast<uint16_t>(request[5]) << 8));
        if (length == 0 || length > 250 || offset > BRIDGE_RAM_SIZE ||
            length > BRIDGE_RAM_SIZE - offset)
            return 0x03;
        if (!g_active_runtime->memory.read_physical(offset, response, length))
            return 0x03;
        *response_length = length;
        return 0x00;
    }

    if (opcode == 0x21) { // BLOCK_WRITE: offset:u32, length:u16, data
        if (request_length < 7)
            return 0x02;
        const uint32_t offset = static_cast<uint32_t>(request[0]) |
            (static_cast<uint32_t>(request[1]) << 8) |
            (static_cast<uint32_t>(request[2]) << 16) |
            (static_cast<uint32_t>(request[3]) << 24);
        const uint16_t length = static_cast<uint16_t>(request[4] |
            (static_cast<uint16_t>(request[5]) << 8));
        if (length == 0 || length > 250 || request_length != 6 + length)
            return 0x02;
        if (offset > BRIDGE_RAM_SIZE || length > BRIDGE_RAM_SIZE - offset)
            return 0x03;
        if (!g_active_runtime->memory.write_physical(offset, request + 6, length))
            return 0x03;
        response[0] = static_cast<uint8_t>(length);
        response[1] = static_cast<uint8_t>(length >> 8);
        *response_length = 2;
        return 0x00;
    }

    return 0x01;
}

} // extern "C"
