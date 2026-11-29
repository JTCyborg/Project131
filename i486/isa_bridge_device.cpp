#include "isa_bridge_device.h"

namespace i486 {
namespace bridge {

IsaBridgeDevice::IsaBridgeDevice(BridgeMemory &memory, uint32_t pc_window_base,
                                 uint32_t aperture_size, uint32_t bridge_offset)
    : memory_(memory), aperture_size_(aperture_size), configured_(false), mailbox_reset_generation_(0) {
    WindowConfig config;
    config.local_base = pc_window_base;
    config.aperture_size = aperture_size;
    config.bridge_offset = bridge_offset;
    configured_ = memory_.configure_window(ENDPOINT_PC, config);
}

bool IsaBridgeDevice::configured() const { return configured_; }

uint8_t IsaBridgeDevice::read_io(uint8_t offset) {
    if (!configured_) return 0xFF;
    if (offset <= zxbus::REG_IRQ_MASK) return mailbox_.read_register(offset);
    switch (offset) {
    case ISA_BRIDGE_REG_BANK: return static_cast<uint8_t>(memory_.selected_bank(ENDPOINT_PC));
    case ISA_BRIDGE_REG_ID0: return 'Z';
    case ISA_BRIDGE_REG_ID1: return 'X';
    case ISA_BRIDGE_REG_ID2: return 'B';
    case ISA_BRIDGE_REG_VERSION: return 1;
    default: return 0xFF;
    }
}

void IsaBridgeDevice::write_io(uint8_t offset, uint8_t value) {
    if (!configured_) return;
    if (offset == ISA_BRIDGE_REG_BANK) { memory_.set_bank(ENDPOINT_PC, value); return; }
    if (offset <= zxbus::REG_IRQ_MASK) {
        if (offset == zxbus::REG_CONTROL && (value & zxbus::CONTROL_RESET)) {
            ++mailbox_reset_generation_;
            if (mailbox_reset_generation_ == 0) ++mailbox_reset_generation_;
        }
        mailbox_.write_register(offset, value);
    }
}

bool IsaBridgeDevice::read_memory(uint32_t address, void *destination, size_t length) const {
    return configured_ && memory_.read(ENDPOINT_PC, address, destination, length);
}

bool IsaBridgeDevice::write_memory(uint32_t address, const void *source, size_t length) {
    return configured_ && memory_.write(ENDPOINT_PC, address, source, length);
}

uint32_t IsaBridgeDevice::aperture_size() const { return aperture_size_; }
uint32_t IsaBridgeDevice::bank_count() const {
    return aperture_size_ ? BRIDGE_RAM_SIZE / aperture_size_ : 0;
}

bool IsaBridgeDevice::take_command(uint8_t &opcode, uint8_t &sequence,
                                   uint8_t *payload, uint32_t capacity,
                                   uint32_t &length) {
    unsigned int mailbox_length = 0;
    const bool ok = mailbox_.take_command(opcode, sequence, payload,
                                           static_cast<unsigned int>(capacity),
                                           mailbox_length);
    length = mailbox_length;
    return ok;
}

bool IsaBridgeDevice::complete_command(uint8_t sequence, uint8_t result,
                                       const uint8_t *payload, uint32_t length) {
    return mailbox_.complete(sequence, result, payload,
                              static_cast<unsigned int>(length));
}

bool IsaBridgeDevice::command_pending() const { return mailbox_.command_pending(); }
uint32_t IsaBridgeDevice::mailbox_reset_generation() const { return mailbox_reset_generation_; }

} // namespace bridge
} // namespace i486
