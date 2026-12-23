/* Rozdział 43: budżet błędu – składanie niezależnych składników. */
#ifndef BUDZET_H
#define BUDZET_H
#include <stdint.h>

/* Pierwiastek całkowity metodą bit po bicie (-> 45.4): największe r, dla którego r * r <= x. */
static inline uint16_t pierwiastek32(uint32_t x)
{
    uint32_t r = 0, bit = 1UL << 30;

    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)r;
}

/* Najgorszy przypadek: wszystkie błędy naraz i w tę samą stronę. */
static inline uint32_t budzet_suma(const uint16_t *skladniki, uint8_t n)
{
    uint32_t s = 0;

    while (n--) {
        s += *skladniki++;
    }
    return s;
}

/* Składniki niezależne: pierwiastek z sumy kwadratów. */
static inline uint16_t budzet_rss(const uint16_t *skladniki, uint8_t n)
{
    uint32_t s = 0;

    while (n--) {
        s += (uint32_t)*skladniki * *skladniki;
        skladniki++;
    }
    return pierwiastek32(s);
}

#endif
