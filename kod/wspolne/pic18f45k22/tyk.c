/* Przerwanie co 1 ms – PIC18F45K22: Timer 2 (16 MHz / 4 / 16 / 250 = 1 kHz). */
#include <xc.h>
#include "tyk.h"

void tyk_init(void)
{
    PR2 = 249;              /* 250 zliczeń */
    T2CON = 0x06;           /* preskaler 16, postskaler 1, start */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;    /* zezwól na przerwanie Timera 2 */
    INTCONbits.PEIE = 1;    /* zezwól na przerwania układów peryferyjnych */
    INTCONbits.GIE = 1;     /* włącz przerwania */
}

void __interrupt() tyk_obsluga(void)
{
    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;        /* flagę trzeba skasować programowo */
        tyk_przerwanie();
    }
}
