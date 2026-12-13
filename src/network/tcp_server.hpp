
#pragma once

#include <stdint.h>

// Создание TCP-сервера на порту 5000.
// true — сервер создан успешно.

bool server_init(void);

// Добавление данных в очередь отправки.
void send_to_buffer(
    const char *data,
    uint16_t length
);

// Отправка данных клиенту.
void send_buffer_to_client(void);

// Проверка подключения клиента.
bool server_is_connected(void);
