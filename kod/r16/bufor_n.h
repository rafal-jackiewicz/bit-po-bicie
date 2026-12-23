/* Rozdział 16.3: bufor kołowy o dowolnym rozmiarze N (tu 10).
   Indeksy pozostają w zakresie 0..N-1; jedna komórka jest zawsze wolna,
   żeby stan "pełny" różnił się od stanu "pusty". Mieści więc N - 1 elementów. */
#ifndef BUFOR_N_H
#define BUFOR_N_H
#include <stdint.h>

#define N   10U

typedef struct {
    uint8_t dane[N];
    uint8_t zapis;                  /* indeks komórki, do której trafi następny bajt */
    uint8_t odczyt;                 /* indeks komórki, z której wyjdzie następny bajt */
} bufor_n_t;

static inline uint8_t nastepny(uint8_t i)           /* (i + 1) mod N bez dzielenia */
{
    i++;
    if (i >= N) {
        i = 0;
    }
    return i;
}

static inline uint8_t bufor_n_ile(const bufor_n_t *b)
{
    if (b->zapis >= b->odczyt) {
        return (uint8_t)(b->zapis - b->odczyt);
    }
    return (uint8_t)(b->zapis + N - b->odczyt);
}

static inline uint8_t bufor_n_wstaw(bufor_n_t *b, uint8_t x)
{
    uint8_t nast = nastepny(b->zapis);
    if (nast == b->odczyt) {                        /* pełny: zapis dogoniłby odczyt */
        return 0;
    }
    b->dane[b->zapis] = x;
    b->zapis = nast;
    return 1;
}

static inline uint8_t bufor_n_pobierz(bufor_n_t *b, uint8_t *x)
{
    if (b->zapis == b->odczyt) {                    /* pusty */
        return 0;
    }
    *x = b->dane[b->odczyt];
    b->odczyt = nastepny(b->odczyt);
    return 1;
}

#endif
