#pragma once

// Transport-independent ZXBus mailbox state machine.
// Physical register addresses and bus timing belong to the hardware adapter.

namespace i486
{
namespace zxbus
{
    enum Register
    {
        REG_CONTROL = 0,
        REG_STATUS = 1,
        REG_COMMAND = 2,
        REG_RESULT = 3,
        REG_SEQUENCE = 4,
        REG_LENGTH_LO = 5,
        REG_LENGTH_HI = 6,
        REG_DATA = 7,
        REG_IRQ_MASK = 8
    };

    enum StatusBits
    {
        STATUS_READY = 0x01,
        STATUS_BUSY = 0x02,
        STATUS_RESPONSE_READY = 0x04,
        STATUS_ERROR = 0x08,
        STATUS_IRQ = 0x10
    };

    enum ControlBits
    {
        CONTROL_RESET = 0x01,
        CONTROL_RELEASE_RESET = 0x02,
        CONTROL_ACKNOWLEDGE = 0x04
    };

    static const unsigned int MAX_PAYLOAD = 256;

    class Mailbox
    {
    public:
        Mailbox();

        void reset();
        unsigned char read_register(unsigned char reg);
        void write_register(unsigned char reg, unsigned char value);

        // Controller-side API. A command remains BUSY until complete() is called.
        bool take_command(unsigned char &opcode, unsigned char &sequence,
                          unsigned char *payload, unsigned int capacity,
                          unsigned int &length);
        bool complete(unsigned char sequence, unsigned char result,
                      const unsigned char *payload, unsigned int length);

        bool irq_asserted() const;
        bool command_pending() const;

    private:
        unsigned char status_;
        unsigned char command_;
        unsigned char result_;
        unsigned char sequence_;
        unsigned char irq_mask_;
        unsigned int length_;
        unsigned int request_cursor_;
        unsigned int response_cursor_;
        bool command_taken_;
        unsigned char request_[MAX_PAYLOAD];
        unsigned char response_[MAX_PAYLOAD];

        void set_error(unsigned char result);
        void clear_transaction();
    };
}
}
