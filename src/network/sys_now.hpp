
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t sys_now(void);

#ifdef __cplusplus
}
#endif

void sys_now_tick_20ms(void);
