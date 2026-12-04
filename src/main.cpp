#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <stdbool.h> //Для отработки true false для С
#include <stdint.h>

static void clock_setup(void){
	rcc_clock_setup_pll(&rcc_hse_8mhz_3v3[RCC_CLOCK_3V3_168MHZ]); //настраиваем системное тактирование
}

static void i2c_setup(void){
	rcc_periph_clock_enable(RCC_GPIOB); //Тут включается тактирование именно порта B по дефолту И2С
	rcc_periph_clock_enable(RCC_I2C1); 

gpio_mode_setup( //Тут настраиваем работу конкретного набора пинов, сейчас - стандартных для I2C1
    GPIOB,
	GPIO_MODE_AF, //Передаём управление выходами периферии для I2C
	GPIO_PUPD_NONE, //I2C требует подтяжки к питанию но она уже есть у нас на плате, тут ничего не включаем
	GPIO6 | GPIO7
); 

gpio_set_output_options(
	GPIOB,
	GPIO_OTYPE_OD,
	GPIO_OSPEED_50MHZ,
	GPIO6 | GPIO7
);

gpio_set_af(
		GPIOB,
	GPIO_AF4, // Говорим мультиплексору альтернативных функций пинов что нам на этих пинах нужна четвёртая - айТуСи
	GPIO6 | GPIO7
);

i2c_peripheral_disable(I2C1);
i2c_reset(I2C1); // 
i2c_set_speed(I2C1, i2c_speed_sm_100k, rcc_apb1_frequency / 1000000);
i2c_peripheral_enable(I2C1);
}


int main(void) {
	clock_setup();
	i2c_setup();


    uint8_t backlight_on = 0x08;
    uint8_t backlight_off = 0x00;

    while (true) {

    }
	return 0;
}