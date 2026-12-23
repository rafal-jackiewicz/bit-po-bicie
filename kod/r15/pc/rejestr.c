/* Rozdział 15: test makr z rejestr.h na zwykłych zmiennych.
   Program dla komputera PC:  gcc -Wall -Wextra -I../../wspolne -o rejestr rejestr.c && ./rejestr */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "rejestr.h"

int main(void)
{
    volatile uint8_t r8 = 0;
    volatile uint32_t r32 = 0;
    uint16_t a, m;

    REJ_USTAW(r8, BIT(2));                  assert(r8 == 0x04);
    REJ_USTAW(r8, BIT(7) | BIT(6));         assert(r8 == 0xC4);
    REJ_PRZELACZ(r8, BIT(4));               assert(r8 == 0xD4);
    REJ_ZERUJ(r8, BIT(6));                  assert(r8 == 0x94);
    REJ_POLE_ZAPISZ(r8, 0x38U, 3U, 5U);     assert(r8 == 0xAC);
    assert(REJ_POLE_ODCZYTAJ(r8, 0x38U, 3U) == 5);
    assert(REJ_CZY_USTAWIONY(r8, BIT(7)) && !REJ_CZY_USTAWIONY(r8, BIT(6)));
    assert(!REJ_CZY_WSZYSTKIE(r8, BIT(7) | BIT(6)) && REJ_CZY_WSZYSTKIE(r8, BIT(7) | BIT(5)));

    r32 = 0xFFFFFFFFUL;                     /* maska 8-bitowa nie może skasować starszych bitów */
    REJ_ZERUJ(r32, BIT(3));                 assert(r32 == 0xFFFFFFF7UL);
    REJ_POLE_ZAPISZ(r32, 0x7UL << 17, 17, 2UL);
    assert(r32 == 0xFFF5FFF7UL && REJ_POLE_ODCZYTAJ(r32, 0x7UL << 17, 17) == 2);

    for (a = 0; a < 256; a++) {             /* wszystkie pary rejestr, maska */
        for (m = 0; m < 256; m++) {
            uint8_t r = (uint8_t)a;
            REJ_USTAW(r, m);    assert(r == (a | m));
            REJ_ZERUJ(r, m);    assert(r == (a & ~m));
            REJ_PRZELACZ(r, m); assert(r == ((a & ~m) | m));
        }
    }
    printf("Wszystkie testy zaliczone.\n");
    return 0;
}
