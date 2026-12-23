/* Rozdział 52.6: warstwa sprzętowa węzła dla STC8H8K64U, ATmega328P i Blue Pill.
   Całą pracę wykonują pliki z wcześniejszych rozdziałów: uart.h (33.5) – UART z buforami
   kołowymi i przerwaniami, tyk.c zestawu – przerwanie co 1 ms. */
#include <stdint.h>
#define BUFOR_ROZMIAR   32U             /* cała ramka mieści się w buforze */
#include "uart.h"
#include "tyk.h"
#define SPRZET_WNETRZE                  /* procedurę przerwania UART definiuje uart.h */
#include "sprzet.h"

static volatile uint8_t tyki;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    tyki++;
}

void sprzet_init(void)
{
    uart_init();
    tyk_init();
}

uint8_t sprzet_odbierz(uint8_t *bajt)
{
    return uart_odbierz(bajt);
}

void sprzet_nadaj(uint8_t bajt)
{
    while (!uart_wyslij(bajt)) {        /* bufor pełny: przerwanie nadajnika zaraz go opróżni */
    }
}

uint8_t sprzet_tyki(void)
{
    return tyki;                        /* jeden bajt: odczyt jest atomowy (-> 17.3) */
}
