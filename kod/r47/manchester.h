/* Rozdział 47.4: kod Manchester. Konwencja IEEE 802.3: jedynka to zbocze narastające
   w środku bitu (połówki 0, 1), zero to zbocze opadające (połówki 1, 0). */
#ifndef MANCHESTER_H
#define MANCHESTER_H
#include <stdint.h>

/* Rozsuń 8 bitów na parzyste pozycje słowa 16-bitowego: abcdefgh -> 0a0b0c0d0e0f0g0h. */
static inline uint16_t man_rozsun(uint8_t b)
{
    uint16_t x = b;

    x = (uint16_t)((x | (x << 4)) & 0x0F0FU);
    x = (uint16_t)((x | (x << 2)) & 0x3333U);
    x = (uint16_t)((x | (x << 1)) & 0x5555U);
    return x;
}

/* Operacja odwrotna: zbierz bity z parzystych pozycji. */
static inline uint8_t man_zsun(uint16_t x)
{
    x &= 0x5555U;
    x = (uint16_t)((x | (x >> 1)) & 0x3333U);
    x = (uint16_t)((x | (x >> 2)) & 0x0F0FU);
    x = (uint16_t)((x | (x >> 4)) & 0x00FFU);
    return (uint8_t)x;
}

/* Bajt -> 16 połówek. Para (starsza połówka, młodsza połówka) = (negacja bitu, bit);
   nadajemy od najstarszego bitu słowa, więc pierwsza połówka jedynki jest zerem. */
static inline uint16_t man_koduj(uint8_t b)
{
    uint16_t r = man_rozsun(b);

    return (uint16_t)(r | (uint16_t)((uint16_t)(~r & 0x5555U) << 1));
}

/* 16 połówek -> bajt. Zwraca 0, gdy któraś para ma dwie jednakowe połówki (błąd odbioru). */
static inline uint8_t man_dekoduj(uint16_t w, uint8_t *b)
{
    if (((w ^ (w >> 1)) & 0x5555U) != 0x5555U) {
        return 0;
    }
    *b = man_zsun(w);
    return 1;
}

/* --- dekoder ze zboczy (odstępy mierzy przechwytywanie timera, -> 31.3) ---------------------- */

#define MAN_TRWA    0U      /* ramka w toku */
#define MAN_BIT     1U      /* odebrano kolejny bit */
#define MAN_BLAD    2U      /* odstęp spoza obu okien albo zbocze w złym miejscu */

typedef struct {
    uint16_t t;             /* czas połówki bitu w jednostkach timera */
    uint8_t  bit;           /* wartość ostatnio odebranego bitu */
    uint8_t  na_granicy;    /* 1: ostatnie zbocze wypadło na granicy bitów, nie w środku */
    uint8_t  ile;           /* liczba odebranych bitów */
    uint32_t dane;          /* odebrane bity, pierwszy odebrany najstarszy */
} man_dek_t;

/* Początek ramki: pierwsze zbocze to środek bitu startu o znanej wartości. */
static inline void man_start(man_dek_t *d, uint16_t t, uint8_t bit_startu)
{
    d->t = t;
    d->bit = bit_startu;
    d->na_granicy = 0;
    d->ile = 1;
    d->dane = bit_startu;
}

/* Kolejne zbocze; odstep to czas od poprzedniego zbocza. Okna: T +-50% i 2T +-25%. */
static inline uint8_t man_zbocze(man_dek_t *d, uint16_t odstep)
{
    uint16_t pol = (uint16_t)(d->t >> 1);
    uint8_t dlugi;

    if (odstep < pol || odstep >= (uint16_t)(2U * d->t + pol)) {
        return MAN_BLAD;
    }
    dlugi = (uint8_t)(odstep >= (uint16_t)(d->t + pol));
    if (d->na_granicy) {
        if (dlugi) {
            return MAN_BLAD;            /* z granicy do środka bitu jest zawsze T */
        }
        d->na_granicy = 0;              /* środek bitu o tej samej wartości co poprzedni */
    } else if (dlugi) {
        d->bit ^= 1U;                   /* 2T: od środka do środka, bit przeciwny */
    } else {
        d->na_granicy = 1;              /* T: zbocze na granicy, bit będzie taki sam */
        return MAN_TRWA;
    }
    d->dane = (d->dane << 1) | d->bit;
    d->ile++;
    return MAN_BIT;
}

#endif
