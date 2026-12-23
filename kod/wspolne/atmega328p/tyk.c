/* Przerwanie co 1 ms – ATmega328P: Timer 0 w trybie CTC (16 MHz / 64 / 250 = 1 kHz). */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "tyk.h"

void tyk_init(void)
{
    TCCR0A = 0x02;          /* tryb CTC: licznik zeruje się po dojściu do OCR0A */
    OCR0A = 249;            /* 250 zliczeń */
    TCCR0B = 0x03;          /* preskaler 64, start */
    TIMSK0 = 0x02;          /* zezwól na przerwanie zgodności z OCR0A */
    sei();                  /* włącz przerwania */
}

ISR(TIMER0_COMPA_vect)      /* flagę OCF0A sprzęt kasuje sam przy wejściu do obsługi */
{
    tyk_przerwanie();
}
