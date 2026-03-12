#include <stm32f4xx.h>
#include <system_clock_config.h>
#include "gpio.h"
#include "main.h"

// Init function required by __libc_init_array
void _init(void) {}

void delay(unsigned int n){
    while (n--){
        __asm__ volatile ("nop");
    }
}

int main(void){
    SystemClock_Config();

    // enable GPIOD clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    
    gpio_config_output_opendrain(FRONT_LED);

    while(1){
        delay(SystemCoreClock/16); //SystemCoreClock = 16 000 000 us
        gpio_toggle(FRONT_LED);
    }
    //qsdkuihvqsdiuhqsvbdljqhdsvqdslijbqdsdlsqhjbqsdkjbdsqijqbsdp 
}