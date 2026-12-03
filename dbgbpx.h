#pragma once

void init_bpx();
void done_bpx();

void mon_bpdialog(unsigned address = 0x10000);
unsigned calc(const Z80 *cpu, uintptr_t *script);
