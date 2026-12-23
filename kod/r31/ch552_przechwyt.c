/* Rozdział 31.8: przechwytywanie w Timerze 2 układu CH552. Zbocze na pinie T2EX (P1.1)
   przepisuje stan licznika TH2:TL2 do rejestru RCAP2. Zegar 6 MHz, taktowanie Fsys / 4,
   czyli 1,5 MHz. Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"

static volatile uint16_t poprzedni, okres;
static volatile uint8_t nowy;

void timer2_obsluga(void) __interrupt(5)        /* wspólny wektor przepełnienia i zbocza */
{
    if (EXF2) {
        uint16_t stan = (uint16_t)(((uint16_t)RCAP2H << 8) | RCAP2L);
        okres = (uint16_t)(stan - poprzedni);   /* różnica modulo 2^16 */
        poprzedni = stan;
        nowy = 1;
        EXF2 = 0;                       /* flagę kasuje program */
    }
    TF2 = 0;                            /* przepełnienia nas tu nie interesują */
}

int main(void)
{
    T2CON = 0x00;
    T2MOD = (T2MOD & ~bTMR_CLK) | bT2_CLK       /* Timer 2 taktowany Fsys / 4 */
          | bT2_CAP_M1 | bT2_CAP_M0;            /* przechwytuj zbocze narastające */
    CP_RL2 = 1;                         /* tryb przechwytywania zamiast przeładowania */
    EXEN2 = 1;                          /* reaguj na pin T2EX */
    ET2 = 1;
    TR2 = 1;
    EA = 1;
    while (1) {
    }
}
