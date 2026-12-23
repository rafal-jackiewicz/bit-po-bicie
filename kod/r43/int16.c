/* Rozdział 43: ten sam wiersz C, różne wyniki. Iloczyn dwóch liczb 16-bitowych jest liczony
   w typie int, a ten ma 16 bitów na 8051, AVR i PIC18, 32 bity na Cortex-M (-> 11.4). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

static volatile uint16_t kod = 3000;    /* volatile: kompilator nie policzy wyniku sam */

int main(void)
{
    uint32_t mv;

    start_init();
    mv = kod * 3300U / 4096U;           /* pułapka: iloczyn w typie unsigned int */
    wyslij_tekst("kod * 3300U / 4096U           = ");
    wyslij_liczbe(mv);
    mv = (uint32_t)kod * 3300U / 4096U; /* poprawnie: jeden czynnik rozszerzony przed mnożeniem */
    wyslij_tekst("\r\n(uint32_t)kod * 3300U / 4096U = ");
    wyslij_liczbe(mv);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
