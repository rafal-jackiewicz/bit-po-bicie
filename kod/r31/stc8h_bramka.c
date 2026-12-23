/* Rozdział 31.6 i 31.8: pomiar częstotliwości przez zliczanie w bramce na STC8H8K64U.
   Timer 0 zlicza zbocza na pinie T0 (P3.4), a Timer 2 co 100 ms zamyka bramkę:
   liczba zboczy zebranych w 100 ms razy 10 to częstotliwość w hercach.
   Tylko do kompilacji i na płytkę: symulator s51 nie zna rejestrów Timera 2. */
#include <stdint.h>
#include "stc8h.h"
#include "start.h"

static volatile uint16_t zliczone;      /* zbocza zebrane w ostatniej bramce */
static volatile uint8_t gotowe;

void timer2_obsluga(void) __interrupt(12)       /* koniec bramki: co 100 ms */
{
    TR0 = 0;                            /* zatrzymaj licznik na czas odczytu dwóch bajtów */
    zliczone = (uint16_t)(((uint16_t)TH0 << 8) | TL0);
    TH0 = 0;
    TL0 = 0;
    TR0 = 1;
    gotowe = 1;
}

int main(void)
{
    start_init();
    P3M1 |= 0x10;                       /* P3.4 (T0): wejście o wysokiej impedancji */
    P3M0 &= ~0x10;

    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x05;        /* Timer 0: C/T = 1 (zlicza pin T0), tryb 1 (16 bitów) */
    TH0 = 0;
    TL0 = 0;
    TR0 = 1;

    P_SW2 |= EAXFR;
    TM2PS = 4 - 1;                      /* Timer 2: 24 MHz / 4 / 12 = 500 kHz */
    AUXR &= ~0x14;                      /* T2R = 0, taktowanie 12T */
    T2L = (uint8_t)((65536UL - 50000UL) & 0xFFU);       /* 50 000 zliczeń = 100 ms */
    T2H = (uint8_t)((65536UL - 50000UL) >> 8);
    IE2 |= ET2;
    AUXR |= 0x10;                       /* T2R = 1: start */
    EA = 1;

    while (1) {
        if (gotowe) {
            gotowe = 0;
            pokaz_bajt((uint8_t)(zliczone >> 2));       /* f = 10 * zliczone; diody: f / 40 Hz */
        }
    }
}
