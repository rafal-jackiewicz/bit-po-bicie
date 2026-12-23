/* Zestaw startowy – ATmega328P, kwarc 16 MHz (Arduino Uno, Nano).
   Diody: bity 0–1 na PB0–PB1 (Arduino 8, 9), bity 2–7 na PD2–PD7 (Arduino 2–7).
   UART: TxD = PD1.  Czas: pętla o znanej liczbie taktów. */
#include <avr/io.h>
#include <util/delay_basic.h>
#include "start.h"

void start_init(void)
{
    DDRB |= 0x03;           /* PB0, PB1: wyjścia */
    DDRD |= 0xFC;           /* PD2–PD7: wyjścia */
    pokaz_bajt(0);

    UBRR0 = 103;            /* 16 000 000 / (16 * 9600) - 1 = 103 */
    UCSR0B = 0x08;          /* włącz nadajnik; format 8N1 jest ustawiony po resecie */
}

void pokaz_bajt(uint8_t b)
{
    PORTB = (PORTB & 0xFC) | (b & 0x03);    /* bity 0–1 */
    PORTD = (PORTD & 0x03) | (b & 0xFC);    /* bity 2–7 */
}

void wyslij_znak(char c)
{
    while (!(UCSR0A & 0x20)) {              /* czekaj na wolny bufor nadajnika */
    }
    UDR0 = c;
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
        _delay_loop_2(4000);                /* 4000 obiegów po 4 takty = 16 000 taktów = 1 ms */
    }
}
