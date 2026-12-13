#pragma once // это директива препроцессора, которая предотвращает многократное включение одного и того же заголовочного файла в проекте.
#include <stdint.h> // это для использования стандартных целочисленных типов данных, таких как uint8_t, uint16_t, uint32_t и т.д.
void led_set_auto(bool enable);
bool led_get_auto(void);

void led_init_IO(void);// Дискретное для IO мигания
void led_init_pwm(void);// PWM для плавного мигания
void led_set_bool(bool state);// Управляем светодиодом на плате, который подключен к пину PB6. Если state = true, то включаем светодиод, иначе выключаем.
void led_set_pwm(uint16_t value);// Управляем светодиодом на плате, который подключен к пину PB6. Устанавливаем значение PWM.
void led_control(bool mode);// 1 - Режим ШИМ а 0 - режим дискретный
uint8_t led_get_pwm(void);