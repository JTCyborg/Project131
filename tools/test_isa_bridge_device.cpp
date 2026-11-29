#include <stdio.h>
#include <stdint.h>
#include "isa_bridge_device.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

int main() {
    using namespace i486::bridge;
    BridgeMemory memory;
    WindowConfig spectrum;
    spectrum.local_base = 0;
    spectrum.aperture_size = BRIDGE_RAM_SIZE;
    spectrum.bridge_offset = 0;
    CHECK(memory.configure_window(ENDPOINT_SPECTRUM, spectrum));

    IsaBridgeDevice isa(memory, 0xD0000);
    CHECK(isa.configured());
    CHECK(isa.aperture_size() == 65536U);
    CHECK(isa.bank_count() == 16U);
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID0) == 'Z');
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID1) == 'X');
    CHECK(isa.read_io(ISA_BRIDGE_REG_ID2) == 'B');
    CHECK(isa.read_io(ISA_BRIDGE_REG_VERSION) == 1);

    // Mailbox registers are exposed through the ISA register window.
    isa.write_io(i486::zxbus::REG_CONTROL,
                 i486::zxbus::CONTROL_RELEASE_RESET);
    CHECK((isa.read_io(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_READY) != 0);

    // Controller consumes the guest mailbox command and completes it once.
    isa.write_io(i486::zxbus::REG_LENGTH_LO, 1);
    isa.write_io(i486::zxbus::REG_LENGTH_HI, 0);
    isa.write_io(i486::zxbus::REG_DATA, 0x7B);
    isa.write_io(i486::zxbus::REG_SEQUENCE, 0x2A);
    isa.write_io(i486::zxbus::REG_COMMAND, 0x55);
    uint8_t command = 0, sequence = 0, request[4] = {0};
    uint32_t request_length = 0;
    CHECK(isa.command_pending());
    CHECK(isa.take_command(command, sequence, request, sizeof(request), request_length));
    CHECK(command == 0x55 && sequence == 0x2A);
    CHECK(request_length == 1 && request[0] == 0x7B);
    const uint8_t reply[2] = {0x12, 0x34};
    CHECK(isa.complete_command(sequence, 0, reply, sizeof(reply)));
    CHECK((isa.read_io(i486::zxbus::REG_STATUS) &
           i486::zxbus::STATUS_RESPONSE_READY) != 0);
    CHECK(isa.read_io(i486::zxbus::REG_RESULT) == 0);
    CHECK(isa.read_io(i486::zxbus::REG_LENGTH_LO) == 2);
    CHECK(isa.read_io(i486::zxbus::REG_DATA) == 0x12);
    CHECK(isa.read_io(i486::zxbus::REG_DATA) == 0x34);
    isa.write_io(i486::zxbus::REG_CONTROL, i486::zxbus::CONTROL_ACKNOWLEDGE);

    const uint8_t pc_value = 0xA5;
    uint8_t observed = 0;
    CHECK(isa.write_memory(0xD0123, &pc_value, 1));
    CHECK(memory.read(ENDPOINT_SPECTRUM, 0x0123, &observed, 1));
    CHECK(observed == pc_value);

    // Bank 3 is a distinct 64 KiB slice of the same physical bridge RAM.
    isa.write_io(ISA_BRIDGE_REG_BANK, 3);
    CHECK(isa.read_io(ISA_BRIDGE_REG_BANK) == 3);
    const uint8_t bank3_value = 0x5A;
    CHECK(isa.write_memory(0xD0123, &bank3_value, 1));
    CHECK(memory.read(ENDPOINT_SPECTRUM, 0x30123, &observed, 1));
    CHECK(observed == bank3_value);

    // Invalid bank selection must not change the currently selected bank.
    isa.write_io(ISA_BRIDGE_REG_BANK, 16);
    CHECK(isa.read_io(ISA_BRIDGE_REG_BANK) == 3);
    CHECK(!isa.read_memory(0xDFFFF, &observed, 2));

    if (failures) {
        printf("ISA bridge device tests: %d failure(s)\n", failures);
        return 1;
    }
    puts("ISA bridge device tests: PASS");
    return 0;
}
