/* Rozdział 19: testy na komputerze PC.
   Uruchamia te same testy co mikrokontroler (plik testy.h), a potem to, na co układ
   jest za wolny: test wyczerpujący średniej dla wszystkich 2^32 par argumentów.
   Wywołanie:  weryfikacja          – testy szybkie
               weryfikacja pelny    – także test wszystkich par (kilka sekund) */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "zalozenia.h"
#include "../testy.h"

ZALOZENIE(CHAR_BIT == 8, bajt_ma_8_bitow);
ZALOZENIE(sizeof(int) == 4, test_zaklada_32_bitowy_int);

/* Wzorzec średniej: zapis najprostszy z możliwych, w typie, w którym nic się nie przepełni. */
static uint16_t srednia_wzorzec(uint16_t a, uint16_t b)
{
    uint64_t suma = (uint64_t)a + (uint64_t)b;
    return (uint16_t)(suma / 2);
}

static unsigned long long wszystkie_pary(void)
{
    unsigned long long bledy = 0;
    uint32_t a, b;

    for (a = 0; a < 65536; a++) {
        for (b = 0; b < 65536; b++) {
            if (srednia16((uint16_t)a, (uint16_t)b) != srednia_wzorzec((uint16_t)a, (uint16_t)b)) {
                bledy++;
            }
        }
    }
    return bledy;
}

int main(int argc, char **argv)
{
    uint16_t b1, b2, b3, n1, n2;

    printf("bitow w typie int:         %u\n", (unsigned)(sizeof(int) * CHAR_BIT));
    suma_wynikow = 0;
    b1 = test_srednia(0);
    b2 = test_promile(0);
    b3 = test_dziel10();
    printf("srednia16, bledow:         %u\n", b1);
    printf("na_promile, bledow:        %u\n", b2);
    printf("dziel10, bledow:           %u\n", b3);
    printf("suma kontrolna wynikow:    %04X\n", suma_wynikow);
    n1 = test_srednia(1);
    n2 = test_promile(1);
    printf("srednia16 naiwna, bledow:  %u\n", n1);
    printf("na_promile naiwna, bledow: %u\n", n2);
    assert(b1 == 0 && b2 == 0 && b3 == 0);
    assert(n1 == 0 && n2 == 0);         /* na PC wersje naiwne przechodzą: int ma 32 bity */

    if (argc > 1 && strcmp(argv[1], "pelny") == 0) {
        clock_t t0 = clock();
        unsigned long long bledy = wszystkie_pary();
        printf("srednia16, wszystkie 2^32 par: bledow %llu, czas %.1f s\n",
               bledy, (double)(clock() - t0) / CLOCKS_PER_SEC);
        assert(bledy == 0);
    }
    printf("rozdzial 19: testy przeszly\n");
    return 0;
}
