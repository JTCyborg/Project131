#include <string.h>
#include "zxbus.h"

namespace i486
{
namespace zxbus
{
Mailbox::Mailbox()
{
    reset();
}

void Mailbox::clear_transaction()
{
    command_ = 0;
    result_ = 0;
    sequence_ = 0;
    length_ = 0;
    request_cursor_ = 0;
    response_cursor_ = 0;
    command_taken_ = false;
    memset(request_, 0, sizeof(request_));
    memset(response_, 0, sizeof(response_));
}

void Mailbox::reset()
{
    status_ = 0;
    irq_mask_ = 0;
    clear_transaction();
}

void Mailbox::set_error(unsigned char result)
{
    result_ = result;
    status_ |= STATUS_ERROR;
}

unsigned char Mailbox::read_register(unsigned char reg)
{
    switch (reg)
    {
    case REG_STATUS:
        return status_;
    case REG_RESULT:
        return result_;
    case REG_SEQUENCE:
        return sequence_;
    case REG_LENGTH_LO:
        return (unsigned char)length_;
    case REG_LENGTH_HI:
        return (unsigned char)(length_ >> 8);
    case REG_DATA:
        if (!(status_ & STATUS_RESPONSE_READY) ||
            response_cursor_ >= length_)
        {
            set_error(0x02); // BAD_LENGTH / FIFO underrun
            return 0xFF;
        }
        return response_[response_cursor_++];
    case REG_IRQ_MASK:
        return irq_mask_;
    default:
        return 0xFF;
    }
}

void Mailbox::write_register(unsigned char reg, unsigned char value)
{
    switch (reg)
    {
    case REG_CONTROL:
        if (value & CONTROL_RESET)
        {
            reset();
            return;
        }
        if (value & CONTROL_RELEASE_RESET)
            status_ |= STATUS_READY;
        if (value & CONTROL_ACKNOWLEDGE)
        {
            status_ &= (unsigned char)~(STATUS_IRQ | STATUS_RESPONSE_READY |
                                         STATUS_ERROR);
            response_cursor_ = 0;
            request_cursor_ = 0;
            length_ = 0;
        }
        return;

    case REG_COMMAND:
        if (status_ & (STATUS_BUSY | STATUS_RESPONSE_READY))
        {
            set_error(0x03); // BUSY
            return;
        }
        if (!(status_ & STATUS_READY))
        {
            set_error(0x06); // NOT_READY
            return;
        }
        if (request_cursor_ != length_)
        {
            set_error(0x02); // BAD_LENGTH
            return;
        }
        command_ = value;
        command_taken_ = false;
        response_cursor_ = 0;
        status_ |= STATUS_BUSY;
        return;

    case REG_SEQUENCE:
        if (status_ & STATUS_BUSY) { set_error(0x03); return; }
        sequence_ = value;
        return;

    case REG_LENGTH_LO:
        if (status_ & STATUS_BUSY) { set_error(0x03); return; }
        length_ = (length_ & 0xFF00U) | value;
        if (length_ > MAX_PAYLOAD) { length_ = 0; set_error(0x02); }
        request_cursor_ = 0;
        return;

    case REG_LENGTH_HI:
        if (status_ & STATUS_BUSY) { set_error(0x03); return; }
        length_ = (length_ & 0x00FFU) | ((unsigned int)value << 8);
        if (length_ > MAX_PAYLOAD) { length_ = 0; set_error(0x02); }
        request_cursor_ = 0;
        return;

    case REG_DATA:
        if (status_ & (STATUS_BUSY | STATUS_RESPONSE_READY))
        {
            set_error(0x03);
            return;
        }
        if (request_cursor_ >= length_ || request_cursor_ >= MAX_PAYLOAD)
        {
            set_error(0x02); // FIFO overrun
            return;
        }
        request_[request_cursor_++] = value;
        return;

    case REG_IRQ_MASK:
        irq_mask_ = value;
        return;

    default:
        return;
    }
}

bool Mailbox::take_command(unsigned char &opcode, unsigned char &sequence,
                           unsigned char *payload, unsigned int capacity,
                           unsigned int &length)
{
    if (!(status_ & STATUS_BUSY) || command_taken_ || (length_ && !payload) || capacity < length_)
        return false;

    opcode = command_;
    sequence = sequence_;
    length = length_;
    if (length_)
        memcpy(payload, request_, length_);
    command_taken_ = true;
    return true;
}

bool Mailbox::complete(unsigned char sequence, unsigned char result,
                       const unsigned char *payload, unsigned int length)
{
    if (!(status_ & STATUS_BUSY) || !command_taken_ || sequence != sequence_ ||
        length > MAX_PAYLOAD || (length && !payload))
        return false;

    if (length)
        memcpy(response_, payload, length);
    length_ = length;
    response_cursor_ = 0;
    result_ = result;
    status_ &= (unsigned char)~STATUS_BUSY;
    status_ |= STATUS_RESPONSE_READY;
    if (result != 0)
        status_ |= STATUS_ERROR;
    if (irq_mask_ & 0x01)
        status_ |= STATUS_IRQ;
    return true;
}

bool Mailbox::irq_asserted() const
{
    return (status_ & STATUS_IRQ) != 0;
}

bool Mailbox::command_pending() const
{
    return (status_ & STATUS_BUSY) != 0;
}
}
}
