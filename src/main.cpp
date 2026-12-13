#include <stdint.h> //это для использования стандартных целочисленных типов данных, таких как uint8_t, uint16_t, uint32_t и т.д.
#include <libopencm3/stm32/rcc.h> // это для настройки тактирования периферийных устройств, таких как GPIO, I2C, TIM и т.д.
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h> // это для дисплея I2C, который будет использоваться для отображения информации
#include <libopencm3/cm3/nvic.h> // это для настройки прерываний, которые будут использоваться для таймеров и других периферийных устройств
#include <libopencm3/stm32/timer.h> // это для настройки таймеров, которые будут использоваться для генерации прерываний и управления ШИМ
#include <libopencm3/stm32/syscfg.h> // это для настройки режима RMII/MII для Ethernet
#include <board/led.hpp> // это для управления светодиодом на плате, который будет использоваться для индикации состояния программы
#include <libopencm3/ethernet/mac_stm32fxx7.h>
#include <libopencm3/ethernet/mac.h>
#include <libopencm3/ethernet/phy.h>
#include <cstdio>
#include <string>
#include <network/ethernet.hpp>
#include <network/tcp_server.hpp>
#include <network/sys_now.hpp>

#include <lwip/timeouts.h>

#include <cstring>
#include <cstdio>


static volatile uint8_t tim2_ticks = 0; //volatile потому что переменная может изменяться в прерывании, и компилятор не должен оптимизировать её использование.
uint8_t PHY_LAN8720 = 0;    // Адрес PHY LAN8720, который будет использоваться для инициализации Ethernet
uint8_t pwm_value = 0; // Для функции-геттера которая позволит смотреть значение из led.cpp

// void delay_ms(uint32_t ms) {
//     for (uint32_t i = 0; i < ms * 10000; i++) { // Отказался от таймера, надо будет удалить потом
//         __asm__("nop");
//     }
// }

static void tim_setup(void){
    // rcc_periph_clock_enable(RCC_TIM13);   // для таймера 13
    // rcc_periph_clock_enable(RCC_TIM14);   // для таймера 14
    rcc_periph_clock_enable(RCC_TIM2);   // Включаем тактирование TIM2
    rcc_periph_reset_pulse(RST_TIM2);

    timer_set_mode(TIM2,TIM_CR1_CKD_CK_INT,TIM_CR1_CMS_EDGE,TIM_CR1_DIR_UP); // Режим таймера 

    timer_set_prescaler(TIM2, 8400 - 1);       // Частота счётчика: 84 МГц / 8400 = 10 кГц
    timer_set_period(TIM2, 200 - 1); // Прерывание каждые 2000 тактов счётчика, что соответствует 10 кГц / 2000 = 5 Гц (каждые 0.2 секунды)
    timer_generate_event(TIM2, TIM_EGR_UG);    // Применяем настройки и сбрасываем флаг обновления
    timer_clear_flag(TIM2, TIM_SR_UIF);
    timer_enable_irq(TIM2, TIM_DIER_UIE);    // Разрешаем прерывание обновления таймера
    nvic_enable_irq(NVIC_TIM2_IRQ);    // Разрешаем прерывание в контроллере NVIC
    timer_enable_counter(TIM2);    // Запускаем таймер
}

static void clock_setup(void){
    rcc_clock_setup_pll(&rcc_hse_8mhz_3v3[RCC_CLOCK_3V3_168MHZ]); //настраиваем системное тактирование
    rcc_periph_clock_enable(RCC_GPIOB); //Тут включается тактирование именно порта B по дефолту И2С
    rcc_periph_clock_enable(RCC_GPIOA);   // для пинов PA6/PA7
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
    //Сбросим периферию Ethernet, чтобы убедиться, что она находится в известном состоянии
    rcc_periph_reset_pulse(RST_ETHMAC);
    // инициализируем делитель тактовой частоты для PHY, чтобы он работал в правильном диапазоне частот. В данном случае мы используем делитель 102, что соответствует частоте 1.68 МГц при тактовой частоте 168 МГц.
    ETH_MACMIIAR = ETH_MACMIIAR_CR_HCLK_DIV_102;
}

bool phy_id_scan(void){
        for(uint8_t i = 0; i < 32; i++){
        uint16_t id1 = eth_smi_read(i, 2);
        uint16_t id2 = eth_smi_read(i, 3);
            if(id1 == 0x0007 && (id2 & 0xFFF0) == 0xC0F0){ // Логика проверки идентификатора PHY LAN8720: регистр 2 должен быть равен 0x0007, а регистр 3 должен иметь старшие 12 бит равными 0xC0F. Младшие 4 бита регистра 3 могут быть любыми, поэтому мы используем побитовое И с маской 0xFFF0 для сравнения только старших 12 бит.
                PHY_LAN8720 = i; // Сохраняем адрес PHY LAN8720
                return true;
            }
    }
     return false;
}

void eth_mac_init(void){
    eth_init(PHY_LAN8720, ETH_CLK_150_168MHZ); // Инициализация Ethernet с найденным адресом PHY и частотой тактирования
}

static void message_send(void)
{
    char message[96];

    uint8_t brightness = led_get_pwm();

    int length = snprintf(
        message,
        sizeof(message),
        "LED brightness: %u/250\r\n",
        brightness
    );

    if (length > 0) {

        send_to_buffer(
            message,
            static_cast<uint16_t>(length)
        );
    }
}

// Обработчик прерывания таймера TIM2
// extern "C" необходим, чтобы имя функции совпадало с именем обработчика в таблице векторов libopencm3.
extern "C" void tim2_isr(void)
{
    if (timer_get_flag(TIM2, TIM_SR_UIF)) {

        timer_clear_flag(TIM2, TIM_SR_UIF);

        tim2_ticks++;

        // Системное время lwIP.
        sys_now_tick_20ms();
    }
}




int main(void)
{
    bool led_mode = true;

    bool network_ready = false;

    // -------------------------------------------------
    // Hardware initialization
    // -------------------------------------------------

    clock_setup();

    tim_setup();

    // -------------------------------------------------
    // Ethernet initialization
    // -------------------------------------------------

    eth_setup_rmii();

    if (phy_id_scan()) {

        // Инициализация MAC и PHY.
        eth_mac_init();

        // Инициализация DMA, lwIP и netif.
        network_ready = ethernet_init();

        if (network_ready) {

            // Запуск TCP-сервера.
            if (!server_init()) {
                network_ready = false;
            }
        }
    }

    // -------------------------------------------------
    // LED initialization
    // -------------------------------------------------

    if (led_mode) {
        led_init_pwm();
    }
    else {
        led_init_IO();
    }

    // -------------------------------------------------
    // Main loop
    // -------------------------------------------------

    uint32_t last_telemetry = 0;

    while (true) {

        // ---------------------------------------------
        // LED control
        // ---------------------------------------------

        if (tim2_ticks >= 1) {

            tim2_ticks = 0;

            if (led_get_auto()) {
                led_control(led_mode);
            }
        }

        // ---------------------------------------------
        // Ethernet / lwIP
        // ---------------------------------------------

        if (network_ready) {

            // Принимаем Ethernet-кадры.
            ethernet_poll();

            // Обслуживаем таймеры lwIP.
            sys_check_timeouts();

            // Отправляем накопленные данные.
            send_buffer_to_client();

            // -----------------------------------------
            // Telemetry every 1000 ms
            // -----------------------------------------

            uint32_t now = sys_now();

            if ((uint32_t)(now - last_telemetry) >= 1000U) {

                last_telemetry = now;

                message_send();
            }
        }
    }

    return 0;
}

   
