/* Rozdział 37.7: komparator CH552 – wejście nieodwracające AIN0 (P1.1), odwracające AIN1 (P1.4).
   Wynik odczytywany w pętli. Tylko kompilacja. */
#include <stdint.h>
#include "ch552.h"

static volatile uint8_t stan;

void main(void)
{
    P1_MOD_OC &= ~0x12;                 /* P1.1 i P1.4: wejścia o wysokiej impedancji */
    P1_DIR_PU &= ~0x12;
    ADC_CFG |= bCMP_EN;                 /* włącz komparator */
    ADC_CTRL = 0x00;                    /* wejście +: AIN0; wejście -: AIN1 */
    while (1) {
        stan = (ADC_CTRL & bCMPO) ? 1 : 0;      /* 1: napięcie na AIN0 wyższe niż na AIN1 */
    }
}
