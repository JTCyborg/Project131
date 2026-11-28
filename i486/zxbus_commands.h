#pragma once

#include <stdint.h>

#include "zxbus.h"

namespace i486
{
namespace zxbus
{
    enum Command
    {
        CMD_PING = 0x01,
        CMD_GET_INFO = 0x02
    };

    enum Result
    {
        RESULT_OK = 0x00,
        RESULT_BAD_OPCODE = 0x01,
        RESULT_BAD_LENGTH = 0x02,
        RESULT_INTERNAL = 0x08
    };

    enum Capability
    {
        CAP_PING = 1U << 0,
        CAP_GET_INFO = 1U << 1
    };

    struct MachineInfo
    {
        unsigned char cpu_family;
        unsigned char cpu_model;
        uint32_t ram_bytes;
        uint16_t machine_id;
    };

    // Executes only protocol-safe identification commands. It does not touch
    // PCem internals, guest memory, guest I/O ports, or physical ZXBus signals.
    class CommandProcessor
    {
    public:
        explicit CommandProcessor(const MachineInfo &info);

        // Processes at most one pending mailbox command.
        bool process_one(Mailbox &mailbox);

    private:
        MachineInfo info_;
    };
}
}
