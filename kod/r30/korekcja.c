/* Rozdział 30.4: błąd skumulowany i korekcja ułamkowa – dwa rachunki bez udziału sprzętu.
   1. Zegar 11,0592 MHz / 12 = 921 600 Hz, przerwanie co 1 ms: potrzeba 921,6 zliczenia.
   2. Przerwanie co 1,024 ms (16 MHz / 64 / 256) i zegar liczący pełne milisekundy.
   Wydruk jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "ulamek.h"

static void wyslij_liczbe(uint32_t x)       /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[10];
    uint8_t ile = 0;

    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

static void wyslij_ze_znakiem(int32_t x)
{
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x);
}

/* Punkty kontrolne: po tylu okresach wypisujemy stan */
static const W_FLASH uint16_t PUNKTY[] = { 1, 2, 3, 4, 5, 10, 100, 1000, 5000 };
#define ILE_PUNKTOW     (sizeof(PUNKTY) / sizeof(PUNKTY[0]))

int main(void)
{
    ulamek_t u;
    uint32_t stale, zmienne;        /* suma zliczeń: stałe N = 922 i N = 921 z korekcją */
    uint32_t ms_bez, ms_z;          /* zegar w milisekundach bez korekcji i z korekcją */
    uint16_t okres;
    uint8_t p;

    start_init();

    /* --- 1. okres 921,6 zliczenia = 921 + 3/5 -------------------------------------------- */
    wyslij_tekst("okresy: blad w dziesiatych czesciach zliczenia (N=922 stale; 921 + 3/5)\r\n");
    u.reszta = 0;
    u.r = 3;
    u.d = 5;
    stale = 0;
    zmienne = 0;
    p = 0;
    for (okres = 1; okres <= 5000 && p < ILE_PUNKTOW; okres++) {
        stale += 922UL;
        zmienne += 921UL + ulamek_krok(&u);
        if (okres == PUNKTY[p]) {
            uint32_t wzor = (uint32_t)okres * 9216UL;       /* 10 * 921,6 * liczba okresów */
            wyslij_liczbe(okres);
            wyslij_tekst(": ");
            wyslij_ze_znakiem((int32_t)(stale * 10UL - wzor));
            wyslij_tekst("; ");
            wyslij_ze_znakiem((int32_t)(zmienne * 10UL - wzor));
            wyslij_tekst("\r\n");
            p++;
        }
    }

    /* --- 2. przerwanie co 1,024 ms = 1 ms + 3/125 ms ------------------------------------- */
    wyslij_tekst("zegar: przerwan, uplynelo us, zegar bez korekcji, z korekcja [ms]\r\n");
    u.reszta = 0;
    u.r = 3;
    u.d = 125;
    ms_bez = 0;
    ms_z = 0;
    p = 0;
    for (okres = 1; okres <= 5000 && p < ILE_PUNKTOW; okres++) {
        ms_bez += 1UL;
        ms_z += 1UL + ulamek_krok(&u);
        if (okres == PUNKTY[p]) {
            wyslij_liczbe(okres);
            wyslij_tekst(": ");
            wyslij_liczbe((uint32_t)okres * 1024UL);
            wyslij_tekst("; ");
            wyslij_liczbe(ms_bez);
            wyslij_tekst("; ");
            wyslij_liczbe(ms_z);
            wyslij_tekst("\r\n");
            p++;
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
