#include "../i486/zxbus.h"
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

    puts("ZXBus mailbox tests: PASS");
    return 0;
}
