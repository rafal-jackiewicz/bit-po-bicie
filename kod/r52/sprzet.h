/* Rozdział 52.6: warstwa sprzętowa węzła – łącze szeregowe i zegar 1 ms. Magistralę czujnika
   opisuje osobny plik magistrala.h.
       sprzet/trzy_rodziny.c   STC8H8K64U, ATmega328P i Blue Pill: UART z rozdziału 33
                               i przerwanie 1 ms zestawu
       sprzet/pic18f45k22.c    PIC18F45K22: jedna procedura przerwań dla UART i Timera 2 */
#ifndef SPRZET_H
#define SPRZET_H
#include <stdint.h>

void sprzet_init(void);                 /* UART 9600 b/s 8N1 na przerwaniach, przerwanie 1 ms */
uint8_t sprzet_odbierz(uint8_t *bajt);  /* 1 – pobrano bajt z bufora odbiornika, 0 – pusto */
void sprzet_nadaj(uint8_t bajt);        /* wstaw bajt do bufora nadajnika */
uint8_t sprzet_tyki(void);              /* licznik milisekund modulo 256 */

#if defined(__SDCC) && !defined(SPRZET_WNETRZE)
/* SDCC wymaga, żeby deklaracje procedur obsługi przerwań widział plik z funkcją main() */
#include "tyk.h"                        /* przerwanie 1 ms: Timer 0, wektor 1 */
void uart_obsluga(void) __interrupt(4);
#endif

#endif
