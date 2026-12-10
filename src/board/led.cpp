// Базовая библиотека, написал сам без пап и мам
// Включает только GPIO и тактирование порта B, настраивает пин PB6 как альтернативную функцию для управления светодиодом на плате.
// На PB6 встроенный светодиод, который можно включать и выключать с помощью функций led_init() и led_set_bool(). Помним что он sink
#include <led.hpp> 
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>

void led_init(void){
    rcc_periph_clock_enable(RCC_GPIOB);
    gpio_clear(GPIOB, GPIO6);
    gpio_mode_setup(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO6);
    gpio_set_af(GPIOB, GPIO_AF2, GPIO6);
}

void led_set_bool(bool state){
    if(state){
        gpio_set(GPIOB, GPIO6);
    } else {
        gpio_clear(GPIOB, GPIO6);
    }
}

