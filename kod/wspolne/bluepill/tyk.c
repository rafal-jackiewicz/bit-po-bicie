/* Przerwanie co 1 ms – Blue Pill: licznik SysTick (8 MHz / 8000 = 1 kHz). */
#include "stm32f103xb.h"
#include "tyk.h"

void tyk_init(void)
{
    SysTick->LOAD = 8000 - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = 7;      /* licz takty zegara rdzenia i zgłaszaj przerwanie */
    __enable_irq();         /* po resecie przerwania są włączone; dla porządku */
}

void SysTick_Handler(void)  /* nazwa z tablicy wektorów w start_rdzenia.c */
{
    tyk_przerwanie();
}
