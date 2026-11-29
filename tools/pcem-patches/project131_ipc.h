#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*p131_ipc_get_info_fn)(uint8_t *response, uint16_t *response_length);
typedef int (*p131_ipc_command_fn)(uint8_t opcode, const uint8_t *request,
                                   uint16_t request_length, uint8_t *response,
                                   uint16_t *response_length);

int p131_ipc_start(p131_ipc_get_info_fn get_info, p131_ipc_command_fn command);
void p131_ipc_service(void);
void p131_ipc_stop(void);

#ifdef __cplusplus
}
#endif
