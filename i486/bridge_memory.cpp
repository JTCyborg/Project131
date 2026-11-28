#include "bridge_memory.h"

#include <string.h>

namespace i486
{
namespace bridge
{
BridgeMemory::BridgeMemory()
    : ram_(new uint8_t[BRIDGE_RAM_SIZE])
{
    memset(ram_, 0, BRIDGE_RAM_SIZE);
    for (unsigned int i = 0; i != 2; ++i)
    {
        windows_[i].config.local_base = 0;
        windows_[i].config.aperture_size = BRIDGE_RAM_SIZE;
        windows_[i].config.bridge_offset = 0;
        windows_[i].bank = 0;
    }
}

BridgeMemory::~BridgeMemory()
{
    delete[] ram_;
}

bool BridgeMemory::valid_endpoint(Endpoint endpoint)
{
    return endpoint == ENDPOINT_SPECTRUM || endpoint == ENDPOINT_PC;
}

bool BridgeMemory::valid_range(uint32_t offset, size_t length)
{
    if (offset > BRIDGE_RAM_SIZE)
        return false;
    return length <= (size_t)(BRIDGE_RAM_SIZE - offset);
}

bool BridgeMemory::configure_window(Endpoint endpoint,
                                    const WindowConfig &config)
{
    if (!valid_endpoint(endpoint) || config.aperture_size == 0 ||
        config.bridge_offset >= BRIDGE_RAM_SIZE ||
        config.aperture_size > BRIDGE_RAM_SIZE - config.bridge_offset ||
        (uint64_t)config.local_base + config.aperture_size >
            (uint64_t)UINT32_MAX + 1U)
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    windows_[(unsigned int)endpoint].config = config;
    windows_[(unsigned int)endpoint].bank = 0;
    return true;
}

WindowConfig BridgeMemory::window_config(Endpoint endpoint) const
{
    WindowConfig empty = { 0, 0, 0 };
    if (!valid_endpoint(endpoint))
        return empty;

    std::lock_guard<std::mutex> guard(mutex_);
    return windows_[(unsigned int)endpoint].config;
}

bool BridgeMemory::set_bank(Endpoint endpoint, uint32_t bank)
{
    if (!valid_endpoint(endpoint))
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    const WindowConfig &config = windows_[(unsigned int)endpoint].config;
    const uint32_t bank_count = (BRIDGE_RAM_SIZE - config.bridge_offset +
                                 config.aperture_size - 1) /
                                config.aperture_size;
    if (bank >= bank_count)
        return false;

    windows_[(unsigned int)endpoint].bank = bank;
    return true;
}

uint32_t BridgeMemory::selected_bank(Endpoint endpoint) const
{
    if (!valid_endpoint(endpoint))
        return 0;

    std::lock_guard<std::mutex> guard(mutex_);
    return windows_[(unsigned int)endpoint].bank;
}

bool BridgeMemory::translate_locked(Endpoint endpoint,
                                    uint32_t local_address,
                                    size_t length,
                                    uint32_t &physical_offset) const
{
    if (!valid_endpoint(endpoint))
        return false;

    const WindowState &window = windows_[(unsigned int)endpoint];
    const WindowConfig &config = window.config;
    if (local_address < config.local_base)
        return false;

    const uint32_t aperture_offset = local_address - config.local_base;
    if (aperture_offset > config.aperture_size ||
        length > (size_t)(config.aperture_size - aperture_offset))
        return false;

    const uint64_t translated = (uint64_t)config.bridge_offset +
        (uint64_t)window.bank * config.aperture_size + aperture_offset;
    if (translated > BRIDGE_RAM_SIZE ||
        length > (size_t)(BRIDGE_RAM_SIZE - translated))
        return false;

    physical_offset = (uint32_t)translated;
    return true;
}

bool BridgeMemory::read(Endpoint endpoint, uint32_t local_address,
                        void *destination, size_t length) const
{
    if (length && !destination)
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    uint32_t offset = 0;
    if (!translate_locked(endpoint, local_address, length, offset))
        return false;
    if (length)
        memcpy(destination, ram_ + offset, length);
    return true;
}

bool BridgeMemory::write(Endpoint endpoint, uint32_t local_address,
                         const void *source, size_t length)
{
    if (length && !source)
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    uint32_t offset = 0;
    if (!translate_locked(endpoint, local_address, length, offset))
        return false;
    if (length)
        memcpy(ram_ + offset, source, length);
    return true;
}

bool BridgeMemory::read_physical(uint32_t offset, void *destination,
                                 size_t length) const
{
    if ((length && !destination) || !valid_range(offset, length))
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    if (length)
        memcpy(destination, ram_ + offset, length);
    return true;
}

bool BridgeMemory::write_physical(uint32_t offset, const void *source,
                                  size_t length)
{
    if ((length && !source) || !valid_range(offset, length))
        return false;

    std::lock_guard<std::mutex> guard(mutex_);
    if (length)
        memcpy(ram_ + offset, source, length);
    return true;
}

void BridgeMemory::power_on_clear()
{
    std::lock_guard<std::mutex> guard(mutex_);
    memset(ram_, 0, BRIDGE_RAM_SIZE);
    windows_[ENDPOINT_SPECTRUM].bank = 0;
    windows_[ENDPOINT_PC].bank = 0;
}
}
}
