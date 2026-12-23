/* hello, LED – STC8H8K64U, dioda między pinem P1.0 a masą */
#include "stc8h.h"

void main(void)
{
    volatile unsigned long i;

    P1M1 &= ~0x01;              /* pin P1.0: wyjście przeciwsobne */
    P1M0 |= 0x01;

    while (1) {
        P1 ^= 0x01;             /* zmień stan diody na przeciwny */
        for (i = 0; i < 100000UL; i++) {
        }                       /* odczekaj */
    }
}
