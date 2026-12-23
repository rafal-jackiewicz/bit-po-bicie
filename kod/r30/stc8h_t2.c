/* Rozdział 30.7: Timer 2 w STC8H8K64U z 8-bitowym preskalerem TM2PS – przerwanie co 100 ms.
   Timer 0 i 1 tego nie potrafią: przy 24 MHz i taktowaniu 12T najdłuższy okres to 32,8 ms.
   Tylko do kompilacji i na płytkę: symulator s51 nie zna tych rejestrów. */
#include <stdint.h>
#include "stc8h.h"
#include "start.h"
#include "nastawy.h"
#include "zalozenia.h"

#define F_CLK       24000000UL
#define F_PRZERWAN  10UL                                    /* 10 Hz, czyli co 100 ms */
#define T2_PS       4UL                                     /* preskaler TM2PS: 1..256 */
#define T2_P        (T2_PS * 12UL)                          /* razem z taktowaniem 12T */
#define T2_N        TIMER_N(F_CLK, T2_P, F_PRZERWAN)        /* 50 000 zliczeń */
#define T2_START    (65536UL - T2_N)

ZALOZENIE(T2_N >= 1UL && T2_N <= 65536UL, n_miesci_sie_w_liczniku);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, T2_P, T2_N, F_PRZERWAN), okres_dokladny);

static volatile uint8_t dziesiate;      /* licznik dziesiątych części sekundy */

void timer2_obsluga(void) __interrupt(12)       /* wektor 12 (adres 0x0063) */
{
    dziesiate++;
}

int main(void)
{
    start_init();
    P_SW2 |= EAXFR;                     /* TM2PS leży w obszarze rejestrów rozszerzonych */
    TM2PS = (uint8_t)(T2_PS - 1UL);     /* podział przez TM2PS + 1 */
    AUXR &= ~0x14;                      /* T2R = 0: zatrzymaj; T2x12 = 0: taktowanie 12T */
    T2L = (uint8_t)(T2_START & 0xFFU);  /* zapis przy zatrzymanym timerze trafia też */
    T2H = (uint8_t)(T2_START >> 8);     /* do ukrytego rejestru przeładowania */
    IE2 |= ET2;                         /* maska źródła */
    AUXR |= 0x10;                       /* T2R = 1: start */
    EA = 1;
    while (1) {
        pokaz_bajt(dziesiate);
    }
}
