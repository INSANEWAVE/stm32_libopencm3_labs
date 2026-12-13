
#include "sys_now.hpp"

// Системное время в миллисекундах.
// Изменяется из обработчика TIM2.

static volatile uint32_t system_millis = 0;

// Функция, которую ожидает lwIP.
// C linkage обязателен, поскольку lwIP написан на C.

extern "C" uint32_t sys_now(void)
{
    return system_millis;
}

// Вызывается из TIM2 ISR каждые 20 мс.

void sys_now_tick_20ms(void)
{
    system_millis += 20U;
}
