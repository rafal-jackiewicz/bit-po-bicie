/* Rozdział 32.7: 8-bitowy PWM układu CH552. Kanał 1 na pinie P1.5, wypełnienie 25%.
   Zegar 6 MHz. Tylko do kompilacji. */
#include <stdint.h>
#include "ch552.h"

int main(void)
{
    P1_MOD_OC &= ~0x20;                 /* P1.5: wyjście przeciwsobne */
    P1_DIR_PU |= 0x20;
    PWM_CK_SE = 4;                      /* zegar PWM: 6 MHz / 4; okres to 256 jego taktów */
    PWM_CTRL &= ~bPWM_CLR_ALL;          /* zwolnij liczniki PWM */
    PWM_DATA1 = 64;                     /* wypełnienie 64 / 256 = 25% */
    PWM_CTRL |= bPWM1_OUT_EN;           /* podłącz kanał 1 do pinu */
    while (1) {
    }
}
