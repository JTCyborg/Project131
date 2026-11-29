#pragma once

#include <stddef.h>
#include <stdint.h>
#include "bridge_memory.h"
#include "zxbus.h"

namespace i486 {
namespace bridge {

static const uint32_t ISA_BRIDGE_DEFAULT_APERTURE_SIZE = 64U * 1024U;
static const uint8_t ISA_BRIDGE_REG_BANK = 0x09;
static const uint8_t ISA_BRIDGE_REG_ID0 = 0x0A;
static const uint8_t ISA_BRIDGE_REG_ID1 = 0x0B;
static const uint8_t ISA_BRIDGE_REG_ID2 = 0x0C;
static const uint8_t ISA_BRIDGE_REG_VERSION = 0x0D;

class IsaBridgeDevice {
public:
    IsaBridgeDevice(BridgeMemory &memory, uint32_t pc_window_base,
                    uint32_t aperture_size = ISA_BRIDGE_DEFAULT_APERTURE_SIZE,
                    uint32_t bridge_offset = 0);

    bool configured() const;
    uint8_t read_io(uint8_t register_offset);
    void write_io(uint8_t register_offset, uint8_t value);
    bool read_memory(uint32_t address, void *destination, size_t length) const;
    bool write_memory(uint32_t address, const void *source, size_t length);
    uint32_t aperture_size() const;
    uint32_t bank_count() const;

    // Runtime/controller side. Guest-visible register behavior is unchanged.
    bool take_command(uint8_t &opcode, uint8_t &sequence,
                     uint8_t *payload, uint32_t capacity, uint32_t &length);
    bool complete_command(uint8_t sequence, uint8_t result,
                          const uint8_t *payload, uint32_t length);
    bool command_pending() const;
    uint32_t mailbox_reset_generation() const;

private:
    BridgeMemory &memory_;
    zxbus::Mailbox mailbox_;
    uint32_t aperture_size_;
    bool configured_;
    uint32_t mailbox_reset_generation_;
};

} // namespace bridge
} // namespace i486
