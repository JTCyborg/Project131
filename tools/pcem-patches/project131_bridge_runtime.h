#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void *p131_bridge_runtime_create(uint32_t memory_base);
void p131_bridge_runtime_destroy(void *runtime);
uint8_t p131_bridge_runtime_read_io(void *runtime, uint8_t offset);
void p131_bridge_runtime_write_io(void *runtime, uint8_t offset, uint8_t value);
uint8_t p131_bridge_runtime_read_memory8(void *runtime, uint32_t address);
uint16_t p131_bridge_runtime_read_memory16(void *runtime, uint32_t address);
uint32_t p131_bridge_runtime_read_memory32(void *runtime, uint32_t address);
void p131_bridge_runtime_write_memory8(void *runtime, uint32_t address, uint8_t value);
void p131_bridge_runtime_write_memory16(void *runtime, uint32_t address, uint16_t value);
void p131_bridge_runtime_write_memory32(void *runtime, uint32_t address, uint32_t value);

#ifdef __cplusplus
}
#endif
