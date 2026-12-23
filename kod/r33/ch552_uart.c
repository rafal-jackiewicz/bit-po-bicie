/* Rozdział 33.6: UART0 układu CH552, prędkość z Timera 1 taktowanego zegarem systemowym.
   Fsys = 6 MHz. Według noty: TH1 = 256 - Fsys / 16 / B przy SMOD = 1, bT1_CLK = 1,
   bTMR_CLK = 1. Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"
#include "predkosc.h"
#include "zalozenia.h"

#define F_SYS       6000000UL
#define PREDKOSC    9600UL
#define N           UART_PODZIAL(F_SYS, 16UL, PREDKOSC)     /* 39: 9615 b/s, +0,16% */
ZALOZENIE(N >= 1UL && N <= 256UL, podzial_miesci_sie_w_TH1);

int main(void)
{
    SCON = 0x50;                        /* tryb 1, odbiornik włączony */
    PCON |= 0x80;                       /* SMOD = 1 */
    T2MOD |= bTMR_CLK | bT1_CLK;        /* Timer 1 liczy takty Fsys */
    TMOD = (TMOD & 0x0F) | 0x20;        /* Timer 1: tryb 2 */
    TH1 = (uint8_t)(256UL - N);
    TR1 = 1;
    while (1) {
        if (RI) {                       /* echo */
            RI = 0;
            SBUF = SBUF;
            while (!TI) {
            }
            TI = 0;
        }
    }
}
