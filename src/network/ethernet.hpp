
#pragma once

#include <stdint.h>

// Инициализация сетевого интерфейса lwIP.
// eth_init() и настройка RMII должны быть выполнены заранее.

bool ethernet_init(void);

// Обработка входящих Ethernet-кадров.
// Вызывать постоянно из main loop.

void ethernet_poll(void);
