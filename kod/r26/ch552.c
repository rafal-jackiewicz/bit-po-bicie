/* Rozdział 26: zmiana zegara w CH552 (układ uzupełniający; plik jest tylko kompilowany).
   Po resecie CH552 pracuje z 6 MHz: generator 24 MHz * 4 (PLL) / 16. */
#include <stdint.h>
#include "ch552.h"

/* Wpisuje nowy dzielnik (pole MASK_SYS_CK_SEL, bity 2..0 rejestru CLOCK_CFG).
   Rejestr przyjmuje zapis tylko przez kilkanaście taktów po sekwencji 0x55, 0xAA. */
static void ch552_dzielnik(uint8_t pole)
{
    uint8_t nowy = (CLOCK_CFG & 0xF8U) | (pole & 0x07U);

    SAFE_MOD = 0x55;                /* otwórz tryb bezpieczny */
    SAFE_MOD = 0xAA;
    CLOCK_CFG = nowy;
    SAFE_MOD = 0x00;                /* zamknij tryb bezpieczny */
}

void main(void)
{
    ch552_dzielnik(4);              /* 96 MHz / 8 = 12 MHz; 16 i 24 MHz wymagają zasilania 5 V */
    for (;;) {
    }
}
