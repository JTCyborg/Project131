#include "../i486/zxbus.h"
#include "../i486/zxbus_commands.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using i486::zxbus::Mailbox;

static void release(Mailbox &m)
{
    m.write_register(i486::zxbus::REG_CONTROL,
                     i486::zxbus::CONTROL_RELEASE_RESET);
}

static void acknowledge(Mailbox &m)
{
    m.write_register(i486::zxbus::REG_CONTROL,
                     i486::zxbus::CONTROL_ACKNOWLEDGE);
}

int main()
{
    Mailbox mailbox;
    unsigned char opcode = 0;
    unsigned char sequence = 0;
    unsigned char payload[8];
    unsigned int length = 0;

    assert(mailbox.read_register(i486::zxbus::REG_STATUS) == 0);
    release(mailbox);
    assert(mailbox.read_register(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_READY);

    // Normal request, one-shot dispatch, response and IRQ acknowledgement.
    mailbox.write_register(i486::zxbus::REG_IRQ_MASK, 1);
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x2A);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 3);
    mailbox.write_register(i486::zxbus::REG_LENGTH_HI, 0);
    mailbox.write_register(i486::zxbus::REG_DATA, 0x10);
    mailbox.write_register(i486::zxbus::REG_DATA, 0x20);
    mailbox.write_register(i486::zxbus::REG_DATA, 0x30);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0x10);

    assert(mailbox.command_pending());
    assert(mailbox.take_command(opcode, sequence, payload,
                                sizeof(payload), length));
    assert(opcode == 0x10 && sequence == 0x2A && length == 3);
    assert(payload[0] == 0x10 && payload[1] == 0x20 && payload[2] == 0x30);
    assert(!mailbox.take_command(opcode, sequence, payload,
                                 sizeof(payload), length));

    const unsigned char response[2] = { 0xA5, 0x5A };
    assert(mailbox.complete(0x2A, 0, response, sizeof(response)));
    assert(!mailbox.command_pending());
    assert(mailbox.irq_asserted());
    assert(mailbox.read_register(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_RESPONSE_READY);
    assert(mailbox.read_register(i486::zxbus::REG_LENGTH_LO) == 2);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0xA5);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0x5A);
    acknowledge(mailbox);
    assert(!mailbox.irq_asserted());
    assert(!(mailbox.read_register(i486::zxbus::REG_STATUS) &
             i486::zxbus::STATUS_RESPONSE_READY));

    // Empty-payload command is valid.
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x2B);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_LENGTH_HI, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0x01);
    assert(mailbox.take_command(opcode, sequence, 0, 0, length));
    assert(opcode == 0x01 && sequence == 0x2B && length == 0);
    assert(mailbox.complete(0x2B, 0, 0, 0));
    acknowledge(mailbox);

    // Wrong sequence must not complete the active transaction.
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x2C);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0x01);
    assert(mailbox.take_command(opcode, sequence, 0, 0, length));
    assert(!mailbox.complete(0xFF, 0, 0, 0));
    assert(mailbox.command_pending());
    assert(mailbox.complete(0x2C, 0, 0, 0));
    acknowledge(mailbox);

    // Cannot accept a second command while one is pending.
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x2D);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0x01);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0x01);
    assert(mailbox.command_pending());
    assert(mailbox.read_register(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_ERROR);
    assert(mailbox.take_command(opcode, sequence, 0, 0, length));
    assert(mailbox.complete(0x2D, 0, 0, 0));
    acknowledge(mailbox);

    // Oversized request is rejected and does not become a pending command.
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0x01);
    mailbox.write_register(i486::zxbus::REG_LENGTH_HI, 0x01);
    assert(mailbox.read_register(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_ERROR);
    mailbox.write_register(i486::zxbus::REG_CONTROL,
                           i486::zxbus::CONTROL_RESET);
    assert(mailbox.read_register(i486::zxbus::REG_STATUS) == 0);

    // Identification command processor: protocol version/capabilities.
    release(mailbox);
    i486::zxbus::MachineInfo machine_info;
    machine_info.cpu_family = 4;
    machine_info.cpu_model = 8;
    machine_info.ram_bytes = 16U * 1024U * 1024U;
    machine_info.machine_id = 0x0496;
    i486::zxbus::CommandProcessor processor(machine_info);

    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x40);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_LENGTH_HI, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, i486::zxbus::CMD_PING);
    assert(processor.process_one(mailbox));
    assert(!mailbox.command_pending());
    assert(mailbox.read_register(i486::zxbus::REG_RESULT) ==
           i486::zxbus::RESULT_OK);
    assert(mailbox.read_register(i486::zxbus::REG_LENGTH_LO) == 6);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 1);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 3);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    acknowledge(mailbox);

    // GET_INFO returns the supplied machine identity in a fixed LE layout.
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x41);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, i486::zxbus::CMD_GET_INFO);
    assert(processor.process_one(mailbox));
    assert(mailbox.read_register(i486::zxbus::REG_RESULT) ==
           i486::zxbus::RESULT_OK);
    assert(mailbox.read_register(i486::zxbus::REG_LENGTH_LO) == 8);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 4);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 8);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 1);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0x96);
    assert(mailbox.read_register(i486::zxbus::REG_DATA) == 0x04);
    acknowledge(mailbox);

    // Unknown opcodes complete with BAD_OPCODE; malformed PING completes BAD_LENGTH.
    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x42);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 0);
    mailbox.write_register(i486::zxbus::REG_COMMAND, 0xFE);
    assert(processor.process_one(mailbox));
    assert(mailbox.read_register(i486::zxbus::REG_RESULT) ==
           i486::zxbus::RESULT_BAD_OPCODE);
    acknowledge(mailbox);

    mailbox.write_register(i486::zxbus::REG_SEQUENCE, 0x43);
    mailbox.write_register(i486::zxbus::REG_LENGTH_LO, 1);
    mailbox.write_register(i486::zxbus::REG_DATA, 0xAA);
    mailbox.write_register(i486::zxbus::REG_COMMAND, i486::zxbus::CMD_PING);
    assert(processor.process_one(mailbox));
    assert(mailbox.read_register(i486::zxbus::REG_RESULT) ==
           i486::zxbus::RESULT_BAD_LENGTH);
    assert(mailbox.read_register(i486::zxbus::REG_LENGTH_LO) == 0);
    acknowledge(mailbox);

    puts("ZXBus mailbox tests: PASS");
    return 0;
}
