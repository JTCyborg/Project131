#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*p131_ipc_get_info_fn)(uint8_t *response, uint16_t *response_length);

int p131_ipc_start(p131_ipc_get_info_fn get_info);
void p131_ipc_service(void);
void p131_ipc_stop(void);

#ifdef __cplusplus
}
#endif
