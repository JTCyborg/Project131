#pragma once
#include <stdint.h>

// ATM3 Spectrum-side ZXBus controller.
// Z80 I/O ports D0-DF expose the mailbox, bank selector and device identity.
bool spectrum_zxbus_port_read(unsigned port, unsigned char &value);
bool spectrum_zxbus_port_write(unsigned port, unsigned char value);
void spectrum_zxbus_shutdown();
