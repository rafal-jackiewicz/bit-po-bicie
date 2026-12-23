/* hello, LED – PIC18F45K22, dioda między pinem RD0 a masą */
#include <xc.h>

#pragma config FOSC = INTIO67   /* generator wewnętrzny, RA6 i RA7 jako zwykłe piny */
#pragma config WDTEN = OFF      /* watchdog wyłączony */
#pragma config PWRTEN = ON      /* krótkie opóźnienie startu po włączeniu zasilania */
#pragma config LVP = OFF        /* bez programowania niskim napięciem */

void main(void)
{
    volatile unsigned long i;

    OSCCON = 0x70;              /* generator wewnętrzny: 16 MHz */
    TRISD &= ~0x01;             /* pin RD0: wyjście */

    while (1) {
        LATD ^= 0x01;           /* zmień stan diody na przeciwny */
        for (i = 0; i < 100000UL; i++) {
        }                       /* odczekaj */
    }
}
