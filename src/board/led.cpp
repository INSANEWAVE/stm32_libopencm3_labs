// Базовая библиотека, написал сам без пап и мам
// Включает только GPIO и тактирование порта B, настраивает пин PB6 как альтернативную функцию для управления светодиодом на плате.
// На PB6 встроенный светодиод, который можно включать и выключать с помощью функций led_init() и led_set_bool(). Помним что он sink
#include <board/led.hpp> 
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/timer.h>

static bool led_state = true; // true — светодиод выключен, изначальное состояние
static uint8_t pwm = 0; // Переменная для хранения значения ШИМ
static bool pwm_vector = true; // true — увеличиваем значение ШИМ, false — уменьшаем значение ШИМ
static bool led_auto = true;

void led_init_IO(void){
    rcc_periph_clock_enable(RCC_GPIOA);
    gpio_clear(GPIOA, GPIO6);
    gpio_mode_setup(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO6);
}
void pwm_setup(void) { // тестовый ШИМ для плавного мигания светодиодов, сейчас не используется

    rcc_periph_clock_enable(RCC_TIM3);
    rcc_periph_reset_pulse(RST_TIM3);

    timer_set_mode(TIM3,
                   TIM_CR1_CKD_CK_INT,
                   TIM_CR1_CMS_EDGE,
                   TIM_CR1_DIR_UP);

    timer_set_prescaler(TIM3, 84 - 1);    // Частота счётчика: 84 МГц / 84 = 1 МГц


   
    timer_set_period(TIM3, 250 - 1); // Частота PWM: 1 МГц / 1000 = 4 кГц (период 250 тактов счётчика)

    // Канал 1
    timer_set_oc_mode(TIM3, TIM_OC1, TIM_OCM_PWM1);
    timer_set_oc_polarity_low(TIM3, TIM_OC1);
    timer_enable_oc_preload(TIM3, TIM_OC1);
    timer_set_oc_value(TIM3, TIM_OC1, 0);
    timer_enable_oc_output(TIM3, TIM_OC1);

    // Канал 2
    timer_set_oc_mode(TIM3, TIM_OC2, TIM_OCM_PWM1);
    timer_set_oc_polarity_low(TIM3, TIM_OC2);
    timer_enable_oc_preload(TIM3, TIM_OC2);
    timer_set_oc_value(TIM3, TIM_OC2, 0);
    timer_enable_oc_output(TIM3, TIM_OC2);

    timer_generate_event(TIM3, TIM_EGR_UG);
    timer_clear_flag(TIM3, TIM_SR_UIF);

    timer_enable_counter(TIM3);
}

void led_init_pwm(void){
    rcc_periph_clock_enable(RCC_GPIOA);
    gpio_clear(GPIOA, GPIO6);
    gpio_mode_setup(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO6);
    gpio_set_af(GPIOA, GPIO_AF2, GPIO6);
    pwm_setup();
}

uint8_t led_get_pwm(void)
{
    return pwm;
}


void led_set_bool(bool state){
    if(state){
        gpio_set(GPIOA, GPIO6);// Выключаем светодиод, так как он подключен к земле (sink)
    } else {
        gpio_clear(GPIOA, GPIO6);//Включаем светодиод, так как он подключен к земле (sink)
    }
}

void led_set_pwm(uint16_t value)
{
    if (value > 250) {
        value = 250;
    }

    pwm = static_cast<uint8_t>(value);

    timer_set_oc_value(TIM3, TIM_OC1, pwm);
}

void led_control(bool mode){// 1 - Режим ШИМ а 0 - режим дискретный
    if(mode  == 1){
            if(pwm < 250 && pwm_vector == true){
                pwm++;
                led_set_pwm(pwm);
            }else if(pwm >= 250 && pwm_vector == true){
                pwm_vector = false;
            }else if(pwm > 0 && pwm_vector == false){
                pwm--;
                led_set_pwm(pwm);
            }else if(pwm == 0 && pwm_vector == false){
                pwm_vector = true;
            }
        
    }else if(mode == 0){
        
            led_state = !led_state; // инвертируем текущее состояние светодиода
            led_set_bool(led_state); // передаём инвертированное состояние
        }
        
}
void led_set_auto(bool enable)
{
    led_auto = enable;
}

bool led_get_auto(void)
{
    return led_auto;
}


