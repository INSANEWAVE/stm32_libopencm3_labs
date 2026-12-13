#pragma once // это директива препроцессора, которая предотвращает многократное включение одного и того же заголовочного файла в проекте.
#include <stdint.h> // это для использования стандартных целочисленных типов данных, таких как uint8_t, uint16_t, uint32_t и т.д.

void server_init(void);//

void send_to_buffer(const char *data, uint16_t lenght);

void send_buffer_to_client(void);