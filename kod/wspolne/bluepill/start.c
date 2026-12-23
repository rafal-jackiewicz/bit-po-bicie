/* Zestaw startowy – Blue Pill (STM32F103C8T6), zegar wewnętrzny 8 MHz.
   Diody: PA0–PA7.  USART1: TX = PA9.  Czas: licznik SysTick. */
#include "stm32f103xb.h"
#include "start.h"

void start_init(void)
{
    RCC->APB2ENR |= 0x4004;                         /* włącz zegar portu A i USART1 */

    GPIOA->CRL = 0x22222222;                        /* PA0–PA7: wyjścia przeciwsobne */
    GPIOA->ODR &= ~0xFFU;
    GPIOA->CRH = (GPIOA->CRH & ~0xF0U) | 0xA0;      /* PA9: wyjście nadajnika USART1 */

    USART1->BRR = 833;                              /* 8 000 000 / 9600 = 833 */
    USART1->CR1 = 0x2008;                           /* włącz USART i nadajnik */

    SysTick->LOAD = 8000 - 1;                       /* 8000 taktów = 1 ms */
    SysTick->VAL = 0;
    SysTick->CTRL = 5;                              /* licz takty zegara rdzenia */
}

void pokaz_bajt(uint8_t b)
{
    GPIOA->ODR = (GPIOA->ODR & ~0xFFU) | b;
}

void wyslij_znak(char c)
{
    while (!(USART1->SR & 0x80)) {                  /* czekaj na wolny bufor nadajnika */
    }
    USART1->DR = (uint8_t)c;
}

void wyslij_tekst(const char *s)
{
    while (*s) {
        wyslij_znak(*s++);
    }
}

void czekaj_ms(uint16_t ms)
{
    while (ms--) {
        while (!(SysTick->CTRL & 0x10000)) {        /* czekaj, aż licznik dojdzie do zera */
        }
    }
}
