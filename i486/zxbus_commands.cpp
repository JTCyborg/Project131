#include "zxbus_commands.h"

namespace i486
{
namespace zxbus
{
static void put_u32_le(unsigned char *dst, uint32_t value)
{
    dst[0] = (unsigned char)value;
    dst[1] = (unsigned char)(value >> 8);
    dst[2] = (unsigned char)(value >> 16);
    dst[3] = (unsigned char)(value >> 24);
}

CommandProcessor::CommandProcessor(const MachineInfo &info)
    : info_(info)
{
}

bool CommandProcessor::process_one(Mailbox &mailbox)
{
    unsigned char opcode = 0;
    unsigned char sequence = 0;
    unsigned char request[MAX_PAYLOAD];
    unsigned int request_length = 0;
    unsigned char response[8];
    unsigned int response_length = 0;
    unsigned char result = RESULT_OK;

    if (!mailbox.take_command(opcode, sequence, request,
                              sizeof(request), request_length))
        return false;

    switch (opcode)
    {
    case CMD_PING:
        if (request_length != 0)
        {
            result = RESULT_BAD_LENGTH;
            break;
        }
        // Protocol version 1.0; only PING and GET_INFO are implemented here.
        response[0] = 1;
        response[1] = 0;
        put_u32_le(response + 2, CAP_PING | CAP_GET_INFO);
        response_length = 6;
        break;

    case CMD_GET_INFO:
        if (request_length != 0)
        {
            result = RESULT_BAD_LENGTH;
            break;
        }
        response[0] = info_.cpu_family;
        response[1] = info_.cpu_model;
        put_u32_le(response + 2, info_.ram_bytes);
        response[6] = (unsigned char)info_.machine_id;
        response[7] = (unsigned char)(info_.machine_id >> 8);
        response_length = 8;
        break;

    default:
        result = RESULT_BAD_OPCODE;
        break;
    }

    return mailbox.complete(sequence, result,
                            response_length ? response : 0,
                            response_length);
}
}
}
