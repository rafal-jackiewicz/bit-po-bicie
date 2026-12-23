/* Rozdział 14: idiomy bitowe. Wspólny plik dla programu na płytkę i dla testów na PC.
   Wszystkie funkcje działają na typach bez znaku i nie zależą od szerokości typu int. */
#ifndef IDIOMY_H
#define IDIOMY_H
#include <stdint.h>

/* --- 14.1: potęga dwójki ------------------------------------------------------------------ */

static inline uint8_t czy_potega2(uint16_t x)
{
    return (uint8_t)(x != 0 && (x & (uint16_t)(x - 1U)) == 0);
}

/* --- 14.2: najmłodszy ustawiony bit --------------------------------------------------------- */

static inline uint8_t zeruj_najmlodszy(uint8_t x)   /* 0101 1000 -> 0101 0000 */
{
    return (uint8_t)(x & (uint8_t)(x - 1U));
}

static inline uint8_t izoluj_najmlodszy(uint8_t x)  /* 0101 1000 -> 0000 1000 */
{
    return (uint8_t)(x & (uint8_t)(0U - x));
}

static inline uint8_t maska_ponizej(uint8_t x)      /* 0101 1000 -> 0000 0111 */
{
    return (uint8_t)(~x & (uint8_t)(x - 1U));
}

/* --- 14.3: zliczanie jedynek ------------------------------------------------------------------ */

static inline uint8_t jedynki_petla(uint8_t x)      /* zawsze osiem obiegów */
{
    uint8_t n = 0, i;
    for (i = 0; i < 8; i++) {
        n = (uint8_t)(n + (x & 1U));
        x >>= 1;
    }
    return n;
}

static inline uint8_t jedynki_kernighan(uint8_t x)  /* tyle obiegów, ile jest jedynek */
{
    uint8_t n = 0;
    while (x != 0) {
        x = (uint8_t)(x & (uint8_t)(x - 1U));       /* skasuj najmłodszą jedynkę */
        n++;
    }
    return n;
}

static const uint8_t JEDYNKI_W_POLBAJCIE[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };

static inline uint8_t jedynki_tablica(uint8_t x)    /* dwa odczyty z tablicy 16 bajtów */
{
    return (uint8_t)(JEDYNKI_W_POLBAJCIE[x >> 4] + JEDYNKI_W_POLBAJCIE[x & 0x0F]);
}

static inline uint8_t jedynki_rownolegle(uint8_t x) /* trzy kroki, bez pętli i bez tablicy */
{
    x = (uint8_t)((x & 0x55U) + ((x >> 1) & 0x55U));        /* sumy w parach bitów */
    x = (uint8_t)((x & 0x33U) + ((x >> 2) & 0x33U));        /* sumy w półbajtach */
    x = (uint8_t)((x & 0x0FU) + (x >> 4));                  /* suma w bajcie */
    return x;
}

static inline uint8_t jedynki32(uint32_t x)         /* ta sama metoda dla 32 bitów */
{
    x = x - ((x >> 1) & 0x55555555UL);
    x = (x & 0x33333333UL) + ((x >> 2) & 0x33333333UL);
    x = (x + (x >> 4)) & 0x0F0F0F0FUL;                      /* cztery sumy, po jednej w bajcie */
    x = x + (x >> 8);
    x = x + (x >> 16);
    return (uint8_t)(x & 0x3FU);
}

/* --- 14.4: najstarszy ustawiony bit ----------------------------------------------------------- */

static inline uint8_t log2_petla(uint16_t x)        /* numer najstarszej jedynki; dla 0 wynik 0 */
{
    uint8_t n = 0;
    while (x > 1) {
        x >>= 1;
        n++;
    }
    return n;
}

static inline uint8_t log2_polowienie(uint16_t x)   /* cztery testy zamiast do piętnastu obiegów */
{
    uint8_t n = 0;
    if (x & 0xFF00U) { x >>= 8; n = 8; }
    if (x & 0x00F0U) { x >>= 4; n = (uint8_t)(n + 4); }
    if (x & 0x000CU) { x >>= 2; n = (uint8_t)(n + 2); }
    if (x & 0x0002U) {          n = (uint8_t)(n + 1); }
    return n;
}

static inline uint16_t w_gore_do_potegi2(uint16_t x)        /* 5 -> 8, 8 -> 8, 9 -> 16 */
{
    x--;
    x |= x >> 1;                                    /* rozsmaruj najstarszą jedynkę w prawo */
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    return (uint16_t)(x + 1U);
}

/* --- 14.5: odwracanie bitów i zamiana bajtów -------------------------------------------------- */

static inline uint8_t odwroc_petla(uint8_t x)
{
    uint8_t wynik = 0, i;
    for (i = 0; i < 8; i++) {
        wynik = (uint8_t)(((unsigned)wynik << 1) | (x & 1U));   /* bit z x wchodzi do wyniku */
        x >>= 1;
    }
    return wynik;
}

static inline uint8_t odwroc_rownolegle(uint8_t x)
{
    x = (uint8_t)(((x & 0xF0U) >> 4) | ((x & 0x0FU) << 4));     /* zamień półbajty */
    x = (uint8_t)(((x & 0xCCU) >> 2) | ((x & 0x33U) << 2));     /* zamień pary bitów */
    x = (uint8_t)(((x & 0xAAU) >> 1) | ((x & 0x55U) << 1));     /* zamień sąsiednie bity */
    return x;
}

static const uint8_t ODWROCONY_POLBAJT[16] = {
    0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF
};

static inline uint8_t odwroc_tablica(uint8_t x)
{
    return (uint8_t)((ODWROCONY_POLBAJT[x & 0x0F] << 4) | ODWROCONY_POLBAJT[x >> 4]);
}

static inline uint16_t zamien_bajty16(uint16_t x)
{
    return (uint16_t)((x << 8) | (x >> 8));
}

static inline uint32_t zamien_bajty32(uint32_t x)
{
    return (x << 24) | ((x << 8) & 0x00FF0000UL) | ((x >> 8) & 0x0000FF00UL) | (x >> 24);
}

/* --- 14.6: rotacje ---------------------------------------------------------------------------- */

static inline uint8_t rotl8(uint8_t x, uint8_t n)   /* n dowolne; liczy się n modulo 8 */
{
    n &= 7;
    return (uint8_t)((x << n) | (x >> ((8U - n) & 7U)));
}

static inline uint32_t rotl32(uint32_t x, uint8_t n)
{
    n &= 31;
    return (x << n) | (x >> ((32U - n) & 31U));
}

/* --- 14.7: kod bez rozgałęzień ---------------------------------------------------------------- */

static inline uint16_t modul_bez_skoku(int16_t x)
{
    uint16_t u = (uint16_t)x;
    uint16_t m = (uint16_t)(0U - (u >> 15));        /* 0x0000 albo, dla ujemnych, 0xFFFF */
    return (uint16_t)((u ^ m) - m);                 /* dla ujemnych: zaneguj i dodaj 1 */
}

static inline uint16_t wybierz(uint16_t a, uint16_t b, uint8_t warunek)     /* warunek ? a : b */
{
    uint16_t m = (uint16_t)(warunek != 0);          /* 1 albo 0 */
    m = (uint16_t)(0U - m);                         /* same jedynki albo same zera */
    return (uint16_t)((a & m) | (b & (uint16_t)~m));
}

static inline uint16_t minimum_bez_skoku(uint16_t a, uint16_t b)
{
    return wybierz(a, b, (uint8_t)(a < b));
}

/* --- 14.8: zamiana przez XOR ------------------------------------------------------------------ */

/* Uwaga: zeruje zmienną, gdy a i b wskazują to samo miejsce. */
static inline void zamien_xor(uint8_t *a, uint8_t *b)
{
    *a ^= *b;
    *b ^= *a;
    *a ^= *b;
}

/* --- 14.9: kilka pól naraz (SWAR) ------------------------------------------------------------- */

static inline uint8_t ma_bajt_zerowy(uint32_t x)    /* czy któryś z czterech bajtów jest zerem */
{
    return (uint8_t)(((x - 0x01010101UL) & ~x & 0x80808080UL) != 0);
}

/* Cztery dodawania modulo 256 naraz, bez przeniesień między bajtami. */
static inline uint32_t dodaj_bajtami(uint32_t a, uint32_t b)
{
    uint32_t mlodsze = (a & 0x7F7F7F7FUL) + (b & 0x7F7F7F7FUL);     /* po 7 bitów każdego bajtu */
    return mlodsze ^ ((a ^ b) & 0x80808080UL);                      /* najstarsze bity osobno */
}

#endif
