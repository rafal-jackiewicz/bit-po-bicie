/* hello, LED – Blue Pill (STM32F103C8T6), dioda na pinie PC13, świeci stanem niskim */
#include "stm32f103xb.h"

int main(void)
{
    volatile unsigned long i;

    RCC->APB2ENR |= 0x10;               /* włącz zegar portu C */
    GPIOC->CRH &= ~0x00F00000;          /* pin PC13: wyczyść 4 bity konfiguracji */
    GPIOC->CRH |= 0x00200000;           /* pin PC13: wyjście przeciwsobne */

    while (1) {
        GPIOC->ODR ^= 0x2000;           /* zmień stan diody na przeciwny */
        for (i = 0; i < 100000UL; i++) {
        }                               /* odczekaj */
    }
}
