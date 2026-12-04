#pragma once

// DivMMC/DivIDE memory mapper and DivMMC SD/MMC SPI interface.
void divmmc_reset();
void divmmc_debug_mbr_post_inir_begin(unsigned pc, unsigned hl);
bool divmmc_take_mbr_field_trace_trigger();
bool divmmc_enabled();
bool divide_enabled();
void divmmc_write_control(unsigned char value);
bool divmmc_mem_read(unsigned address, unsigned char& value);
bool divmmc_mem_write(unsigned address, unsigned char value);
// Debugger-only patch of the currently visible ROM/MAPRAM/SRAM backing store.
bool divmmc_debug_mem_write(unsigned address, unsigned char value);
void divmmc_m1_pre_fetch(unsigned address);
void divmmc_m1_post_fetch();
bool divmmc_take_history_dump_request();
void divmmc_debug_trace_state(unsigned address);
void divmmc_spi_reset_clock(unsigned long long now);
void divmmc_spi_advance_time(unsigned long long now);
void divmmc_sd_select(unsigned char value, unsigned pc);
void divmmc_sd_write(unsigned char value, unsigned pc);
unsigned char divmmc_sd_read(unsigned pc);
