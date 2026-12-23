/* Rozdział 18: gdzie w pamięci leżą dane programu i ile zajmują struktury.
   Program wypisuje adresy pięciu obiektów różnego rodzaju, rozmiary dwóch struktur
   o tych samych polach oraz kilka wartości sinusa z tablicy. Diody rysują sinusoidę. */
#include <stddef.h>
#include "start.h"
#include "sinus.h"

typedef struct {                    /* pola w przypadkowej kolejności */
    uint8_t  a;
    uint32_t b;
    uint8_t  c;
    uint16_t d;
} rekord_luzny_t;

typedef struct {                    /* te same pola od największego do najmniejszego */
    uint32_t b;
    uint16_t d;
    uint8_t  a;
    uint8_t  c;
} rekord_ciasny_t;

static const W_FLASH uint8_t STALA[4] = { 1, 2, 3, 4 };    /* stała */
static uint8_t z_wartoscia = 5;                             /* zmienna z wartością początkową */
static uint8_t bez_wartosci;                                /* zmienna bez wartości początkowej */
static const char *napis = "napis";                         /* literał napisowy */

static void wyslij_hex(uint32_t x, uint8_t cyfr)
{
    static const char cyfry[] = "0123456789ABCDEF";
    while (cyfr > 0) {
        cyfr--;
        wyslij_znak(cyfry[(x >> (4 * cyfr)) & 0x0F]);
    }
}

static void pole(const char *opis, uint32_t x, uint8_t cyfr)
{
    wyslij_tekst(opis);
    wyslij_hex(x, cyfr);
}

#define ADRES(wsk)  ((uint32_t)(uintptr_t)(wsk))

int main(void)
{
    volatile uint8_t lokalna = 0;
    uint8_t faza = 0, i;

    start_init();

    while (1) {
        pole("stala w tablicy       ", ADRES(&STALA[0]), 8);
        pole("\r\nzmienna z wartoscia   ", ADRES(&z_wartoscia), 8);
        pole("\r\nzmienna bez wartosci  ", ADRES(&bez_wartosci), 8);
        pole("\r\nzmienna lokalna       ", ADRES(&lokalna), 8);
        pole("\r\nliteral napisowy      ", ADRES(napis), 8);

        pole("\r\nrekord luzny:  rozmiar ", sizeof(rekord_luzny_t), 2);
        pole("  b ", offsetof(rekord_luzny_t, b), 2);
        pole("  c ", offsetof(rekord_luzny_t, c), 2);
        pole("  d ", offsetof(rekord_luzny_t, d), 2);
        pole("\r\nrekord ciasny: rozmiar ", sizeof(rekord_ciasny_t), 2);
        pole("  d ", offsetof(rekord_ciasny_t, d), 2);
        pole("  a ", offsetof(rekord_ciasny_t, a), 2);
        pole("  c ", offsetof(rekord_ciasny_t, c), 2);

        wyslij_tekst("\r\nsinus8:");
        for (i = 0; i < 8; i++) {
            pole(" ", sinus8((uint8_t)(i * 32U)), 2);
        }
        pole("\r\nstale i zmienne: ", (uint32_t)STALA[3] + z_wartoscia + bez_wartosci + lokalna, 2);
        wyslij_tekst("\r\n\r\n");

        for (i = 0; i < 128; i++) {                 /* dwa okresy: dioda kreśli sinusoidę */
            pokaz_bajt((uint8_t)(1U << (sinus8(faza) >> 5)));
            faza = (uint8_t)(faza + 4U);
            czekaj_ms(20);
        }
    }
}
