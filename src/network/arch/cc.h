#pragma once

#include <stdint.h>
#include <stddef.h>

#ifndef LITTLE_ENDIAN
#define LITTLE_ENDIAN 1234
#endif

#ifndef BIG_ENDIAN
#define BIG_ENDIAN 4321
#endif

#define BYTE_ORDER LITTLE_ENDIAN

#define LWIP_PLATFORM_DIAG(x) \
    do { (void)0; } while (0)

#define LWIP_PLATFORM_ASSERT(x) \
    do { (void)(x); for (;;) {} } while (0)

// Упаковка структур протокола
#define PACK_STRUCT_FIELD(x) x
#define PACK_STRUCT_BEGIN
#define PACK_STRUCT_END
#define PACK_STRUCT_STRUCT __attribute__((packed))

#ifdef __cplusplus
extern "C" {
#endif

uint32_t sys_now(void);

#ifdef __cplusplus
}
#endif

// Временное значение для генератора начальных TCP-последовательностей.
// Для нашего изолированного стенда достаточно.
// Временное значение для генератора начальных TCP-последовательностей.
#define LWIP_RAND() ((uint32_t)(sys_now() * 1103515245UL + 12345UL))