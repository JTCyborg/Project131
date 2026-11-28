#pragma once

#include <stddef.h>
#include <stdint.h>
#include <mutex>

namespace i486
{
namespace bridge
{
    static const uint32_t BRIDGE_RAM_SIZE = 1024U * 1024U;

    enum Endpoint
    {
        ENDPOINT_SPECTRUM = 0,
        ENDPOINT_PC = 1
    };

    struct WindowConfig
    {
        uint32_t local_base;
        uint32_t aperture_size;
        uint32_t bridge_offset;
    };

    // Software model of the bridge-owned 1 MiB RAM and its two independent
    // address windows. The windows are aliases of one physical byte array.
    // A small aperture can expose the full RAM through a bank selector.
    class BridgeMemory
    {
    public:
        BridgeMemory();
        ~BridgeMemory();

        BridgeMemory(const BridgeMemory &) = delete;
        BridgeMemory &operator=(const BridgeMemory &) = delete;

        bool configure_window(Endpoint endpoint, const WindowConfig &config);
        WindowConfig window_config(Endpoint endpoint) const;

        bool set_bank(Endpoint endpoint, uint32_t bank);
        uint32_t selected_bank(Endpoint endpoint) const;

        bool read(Endpoint endpoint, uint32_t local_address,
                  void *destination, size_t length) const;
        bool write(Endpoint endpoint, uint32_t local_address,
                   const void *source, size_t length);

        // Test/firmware utility access by physical bridge offset.
        bool read_physical(uint32_t offset, void *destination,
                          size_t length) const;
        bool write_physical(uint32_t offset, const void *source,
                           size_t length);

        void power_on_clear();

    private:
        struct WindowState
        {
            WindowConfig config;
            uint32_t bank;
        };

        mutable std::mutex mutex_;
        uint8_t *ram_;
        WindowState windows_[2];

        static bool valid_endpoint(Endpoint endpoint);
        static bool valid_range(uint32_t offset, size_t length);
        bool translate_locked(Endpoint endpoint, uint32_t local_address,
                              size_t length, uint32_t &physical_offset) const;
    };
}
}
