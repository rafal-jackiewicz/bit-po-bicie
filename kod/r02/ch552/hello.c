/* hello, LED – CH552, dioda między pinem P1.4 a masą */
#include "ch552.h"

void main(void)
{
    volatile unsigned long i;

    P1_MOD_OC &= ~0x10;         /* pin P1.4: wyjście przeciwsobne */
    P1_DIR_PU |= 0x10;

    while (1) {
        P1 ^= 0x10;             /* zmień stan diody na przeciwny */
        for (i = 0; i < 100000UL; i++) {
        }                       /* odczekaj */
    }
}
