/* Rozdział 19: testy funkcji z pliku funkcje.h.
   Ten sam plik kompilujemy na komputerze PC i na każdym z czterech układów.
   Każdy test zwraca liczbę błędnych wyników, a przy okazji dolicza wyniki do sumy kontrolnej. */
#ifndef TESTY_H
#define TESTY_H
#include "funkcje.h"
#include "pamiec.h"

static uint16_t suma_wynikow;                   /* suma kontrolna wszystkich sprawdzonych wyników */

static void dolicz(uint16_t x)                  /* suma zależna od kolejności składników */
{
    suma_wynikow = (uint16_t)((suma_wynikow << 1) | (suma_wynikow >> 15));
    suma_wynikow = (uint16_t)(suma_wynikow + x);
}

/* Wartości brzegowe: okolice zera, połowy zakresu i końca zakresu oraz kilka ze środka. */
static const W_FLASH uint16_t BRZEGOWE[16] = {
    0, 1, 2, 255, 256, 1000, 32766, 32767, 32768, 32769, 40000, 50000, 65279, 65534, 65535, 12345
};
#define ILE_BRZEGOWYCH  16U

/* Test na wartościach brzegowych: 16 * 16 = 256 par. Wzorzec: suma w typie 32-bitowym.
   Parametr wybiera badaną wersję funkcji: 0 – przenośna, 1 – naiwna. */
static uint16_t test_srednia(uint8_t naiwna)
{
    uint16_t bledy = 0;
    uint8_t i, j;

    for (i = 0; i < ILE_BRZEGOWYCH; i++) {
        for (j = 0; j < ILE_BRZEGOWYCH; j++) {
            uint16_t a = BRZEGOWE[i], b = BRZEGOWE[j];
            uint32_t suma = (uint32_t)a + (uint32_t)b;
            uint16_t wynik = naiwna ? srednia16_naiwna(a, b) : srednia16(a, b);
            if ((uint32_t)wynik * 2UL != suma && (uint32_t)wynik * 2UL + 1UL != suma) {
                bledy++;
            }
            dolicz(wynik);
        }
    }
    return bledy;
}

/* Test wyczerpujący: wszystkie 1024 wyniki przetwornika.
   Wzorzec nie dzieli: sprawdza, czy wynik jest najbliższy wartości dokładnej. */
static uint16_t test_promile(uint8_t naiwna)
{
    uint16_t bledy = 0, x;

    for (x = 0; x < 1024U; x++) {
        uint16_t wynik = naiwna ? na_promile_naiwna(x) : na_promile(x);
        int32_t reszta = (int32_t)x * 1000L - (int32_t)wynik * 1023L;   /* błąd razy 1023 */
        if (reszta > 511L || reszta < -511L) {
            bledy++;
        }
        dolicz(wynik);
    }
    return bledy;
}

/* Test wyczerpujący: wszystkie 65 536 argumentów. Wzorzec: wynik * 10 <= x < wynik * 10 + 10. */
static uint16_t test_dziel10(void)
{
    uint16_t bledy = 0, x = 0;

    do {
        uint16_t wynik = dziel10(x);
        uint32_t dol = (uint32_t)wynik * 10UL;
        if (x < dol || x >= dol + 10UL) {
            bledy++;
        }
        dolicz(wynik);
        x++;
    } while (x != 0);                           /* po 65 535 licznik wraca do zera */
    return bledy;
}

#endif
