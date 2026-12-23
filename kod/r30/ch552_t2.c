/* Rozdział 30.7: Timer 2 w CH552 – 16 bitów z przeładowaniem z rejestru RCAP2, przerwanie 1 kHz.
   Zegar systemowy 6 MHz (stan po resecie, -> 26.5), taktowanie Fsys/4. Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"
#include "nastawy.h"
#include "zalozenia.h"

#define F_CLK       6000000UL
#define F_PRZERWAN  1000UL
#define T2_P        4UL                                     /* bT2_CLK = 1, bTMR_CLK = 0 */
#define T2_N        TIMER_N(F_CLK, T2_P, F_PRZERWAN)        /* 1500 zliczeń */
#define T2_START    (65536UL - T2_N)

ZALOZENIE(T2_N >= 1UL && T2_N <= 65536UL, n_miesci_sie_w_liczniku);
ZALOZENIE(TIMER_DOKLADNY(F_CLK, T2_P, T2_N, F_PRZERWAN), okres_dokladny);

static volatile uint16_t licznik_ms;

void timer2_obsluga(void) __interrupt(5)        /* wektor 5 (adres 0x002B) */
{
    TF2 = 0;                            /* flagę Timera 2 kasuje program */
    licznik_ms++;
}

int main(void)
{
    T2CON = 0x00;                       /* zatrzymany, zegar wewnętrzny, przeładowanie z RCAP2 */
    T2MOD = (T2MOD & ~bTMR_CLK) | bT2_CLK;      /* Timer 2 taktowany Fsys / 4 */
    RCAP2L = (uint8_t)(T2_START & 0xFFU);       /* wartość przeładowania */
    RCAP2H = (uint8_t)(T2_START >> 8);
    TL2 = RCAP2L;                       /* pierwszy okres taki sam jak następne */
    TH2 = RCAP2H;
    ET2 = 1;                            /* maska źródła */
    TR2 = 1;                            /* start */
    EA = 1;
    while (1) {
    }
}
