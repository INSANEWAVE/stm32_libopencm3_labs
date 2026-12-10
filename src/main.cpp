#include <stdint.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/syscfg.h>

static volatile uint8_t tim2_ticks = 0;


// void delay_ms(uint32_t ms) {
//     for (uint32_t i = 0; i < ms * 10000; i++) {
//         __asm__("nop");
//     }
// }

static void tim_setup(void){
    // rcc_periph_clock_enable(RCC_TIM13);   // для таймера 13
    // rcc_periph_clock_enable(RCC_TIM14);   // для таймера 14
    rcc_periph_clock_enable(RCC_TIM2);   // Включаем тактирование TIM2
    rcc_periph_reset_pulse(RST_TIM2);

    timer_set_mode(TIM2,
                   TIM_CR1_CKD_CK_INT,
                   TIM_CR1_CMS_EDGE,
                   TIM_CR1_DIR_UP);

    timer_set_prescaler(TIM2, 8400 - 1);       // Частота счётчика: 84 МГц / 8400 = 10 кГц
    timer_set_period(TIM2, 100 - 1); // Прерывание каждые 10 мс

    // Применяем настройки и сбрасываем флаг обновления
    timer_generate_event(TIM2, TIM_EGR_UG);
    timer_clear_flag(TIM2, TIM_SR_UIF);

    // Разрешаем прерывание обновления таймера
    timer_enable_irq(TIM2, TIM_DIER_UIE);

    // Разрешаем прерывание в контроллере NVIC
    nvic_enable_irq(NVIC_TIM2_IRQ);

    // Запускаем таймер
    timer_enable_counter(TIM2);
}


static void pwm_setup(void) {

    rcc_periph_clock_enable(RCC_TIM3);
    rcc_periph_reset_pulse(RST_TIM3);

    timer_set_mode(TIM3,
                   TIM_CR1_CKD_CK_INT,
                   TIM_CR1_CMS_EDGE,
                   TIM_CR1_DIR_UP);

    // Частота счётчика: 84 МГц / 84 = 1 МГц
    timer_set_prescaler(TIM3, 84 - 1);

    // Частота PWM: 1 МГц / 1000 = 1 кГц
    timer_set_period(TIM3, 250 - 1);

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


static void clock_setup(void){
    rcc_clock_setup_pll(&rcc_hse_8mhz_3v3[RCC_CLOCK_3V3_168MHZ]); //настраиваем системное тактирование
    rcc_periph_clock_enable(RCC_GPIOB); //Тут включается тактирование именно порта B по дефолту И2С
    rcc_periph_clock_enable(RCC_GPIOA);   // для пинов PA6/PA7
    rcc_periph_clock_enable(RCC_GPIOB);  //Для I2C экранчика
}


static void led_setup(void) {
    gpio_mode_setup(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO6);
    gpio_set_af(GPIOA, GPIO_AF2, GPIO6);
}


static void i2c_setup(void){
    rcc_periph_clock_enable(RCC_I2C1);

    gpio_mode_setup(
        GPIOB,
        GPIO_MODE_AF,
        GPIO_PUPD_NONE,
        GPIO6 | GPIO7
    );

    gpio_set_output_options(
        GPIOB,
        GPIO_OTYPE_OD,
        GPIO_OSPEED_50MHZ,
        GPIO6 | GPIO7
    );

    gpio_set_af(GPIOB, GPIO_AF4, GPIO6 | GPIO7);

    i2c_peripheral_disable(I2C1);
    i2c_set_speed(I2C1, i2c_speed_sm_100k, rcc_apb1_frequency / 1000000);
    i2c_peripheral_enable(I2C1);
}


static void eth_setup_rmii(void){

    rcc_periph_clock_enable(RCC_SYSCFG); // Устанавливаем бит в регистр, этот бит говорит какой режим Ethernet MAC использовать

    SYSCFG_PMC |= (1U << 23); // RMII значит 1, если бы был MII то ставили бы 0.


    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOB);
    rcc_periph_clock_enable(RCC_GPIOC);


    // PORT A: PA1, PA2, PA7
    gpio_mode_setup(
        GPIOA,
        GPIO_MODE_AF,
        GPIO_PUPD_NONE,
        GPIO1 | GPIO2 | GPIO7
    );

    gpio_set_af(GPIOA, GPIO_AF11, GPIO1 | GPIO2 | GPIO7);


    // PORT B: PB11, PB12, PB13
    gpio_mode_setup(
        GPIOB,
        GPIO_MODE_AF,
        GPIO_PUPD_NONE,
        GPIO11 | GPIO12 | GPIO13
    );

    gpio_set_af(GPIOB, GPIO_AF11, GPIO11 | GPIO12 | GPIO13);


    // PORT C: PC1, PC4, PC5
    gpio_mode_setup(
        GPIOC,
        GPIO_MODE_AF,
        GPIO_PUPD_NONE,
        GPIO1 | GPIO4 | GPIO5
    );

    gpio_set_af(GPIOC, GPIO_AF11, GPIO1 | GPIO4 | GPIO5);


    // Настраиваем скорость выходных сигналов
    gpio_set_output_options(
        GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, GPIO2
    );

    gpio_set_output_options(
        GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ,
        GPIO11 | GPIO12 | GPIO13
    );

    gpio_set_output_options(
        GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, GPIO1
    );


    // Включаем тактирование Ethernet
    rcc_periph_clock_enable(RCC_ETHMAC);
    rcc_periph_clock_enable(RCC_ETHMACTX);
    rcc_periph_clock_enable(RCC_ETHMACRX);
}


// Обработчик прерывания таймера TIM2
// extern "C" необходим, чтобы имя функции совпадало с именем обработчика в таблице векторов libopencm3.
extern "C" void tim2_isr(void){
    if (timer_get_flag(TIM2, TIM_SR_UIF)) {
        timer_clear_flag(TIM2, TIM_SR_UIF);
        tim2_ticks++;
    }
}


int main(void) {

    clock_setup();

    // Настраиваем Ethernet RMII
    eth_setup_rmii();

    while (true) {
    }

    return 0;
}