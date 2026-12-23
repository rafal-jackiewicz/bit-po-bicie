/* Rozdział 12: operatory bitowe i cztery wzorce podstawowe.
   Program dla komputera PC:  gcc -Wall -Wextra -o wzorce wzorce.c && ./wzorce */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define BIT(n)  (1UL << (n))                        /* maska bitu n, n od 0 do 31 */

/* --- cztery wzorce jako funkcje ------------------------------------------------------------ */

static inline uint8_t ustaw(uint8_t x, uint8_t m)    { return (uint8_t)(x | m); }
static inline uint8_t wyzeruj(uint8_t x, uint8_t m)  { return (uint8_t)(x & (uint8_t)~m); }
static inline uint8_t przelacz(uint8_t x, uint8_t m) { return (uint8_t)(x ^ m); }

static inline int ktorykolwiek(uint8_t x, uint8_t m) { return (x & m) != 0; }
static inline int wszystkie(uint8_t x, uint8_t m)    { return (x & m) == m; }
static inline int zaden(uint8_t x, uint8_t m)        { return (x & m) == 0; }

static inline uint8_t bit(uint8_t x, uint8_t n)      { return (uint8_t)((x >> n) & 1U); }

/* Nadanie bitowi n wartości v (0 albo 1): wyzeruj, a potem ustaw, jeśli trzeba. */
static inline uint8_t wpisz_bit(uint8_t x, uint8_t n, uint8_t v)
{
    x = (uint8_t)(x & (uint8_t)~(1U << n));
    return (uint8_t)(x | (uint8_t)((v & 1U) << n));
}

/* --- testy ------------------------------------------------------------------------------------ */

int main(void)
{
    unsigned x, m, n;

    for (x = 0; x < 256; x++) {
        for (m = 0; m < 256; m++) {
            uint8_t u = ustaw((uint8_t)x, (uint8_t)m);
            uint8_t z = wyzeruj((uint8_t)x, (uint8_t)m);
            uint8_t p = przelacz((uint8_t)x, (uint8_t)m);

            for (n = 0; n < 8; n++) {               /* każdy bit osobno, według tablicy prawdy */
                unsigned bx = (x >> n) & 1, bm = (m >> n) & 1;
                assert(bit(u, (uint8_t)n) == (bm ? 1U : bx));       /* ustaw: 1 albo bez zmiany */
                assert(bit(z, (uint8_t)n) == (bm ? 0U : bx));       /* wyzeruj: 0 albo bez zmiany */
                assert(bit(p, (uint8_t)n) == (bm ? !bx : bx));      /* przełącz: negacja */
            }
            assert(ustaw(u, (uint8_t)m) == u);      /* ustawienie drugi raz niczego nie zmienia */
            assert(wyzeruj(z, (uint8_t)m) == z);    /* wyzerowanie też */
            assert(przelacz(p, (uint8_t)m) == x);   /* przełączenie drugi raz przywraca stan */
            assert(wszystkie(u, (uint8_t)m) && zaden(z, (uint8_t)m));
            assert(ktorykolwiek((uint8_t)x, (uint8_t)m) == !zaden((uint8_t)x, (uint8_t)m));
        }
        for (n = 0; n < 8; n++) {
            assert(bit(wpisz_bit((uint8_t)x, (uint8_t)n, 1), (uint8_t)n) == 1);
            assert(bit(wpisz_bit((uint8_t)x, (uint8_t)n, 0), (uint8_t)n) == 0);
            assert(bit((uint8_t)x, (uint8_t)n) == (((uint8_t)x & BIT(n)) != 0));
        }
    }

    for (n = 0; n < 32; n++) {                      /* makro BIT: jeden bit na pozycji n */
        uint32_t maska = (uint32_t)BIT(n);
        assert(maska != 0 && (maska & (maska - 1)) == 0 && (maska >> n) == 1);
    }

    /* 12.8: operatory bitowe a logiczne */
    assert((1 & 2) == 0 && (1 && 2) == 1 && (1 | 2) == 3 && (1 || 2) == 1);
    assert((uint8_t)~0x08 == 0xF7 && (!0x08) == 0 && (!0) == 1 && (!!0x08) == 1);

    /* 12.10: maska węższa od rejestru, czyli to, co robi ~(1U << 3) przy int 16-bitowym */
    assert((0xFFFFFFFFUL & (uint16_t)~(uint16_t)(1U << 3)) == 0x0000FFF7UL);
    assert((0xFFFFFFFFUL & ~(1UL << 3)) == 0xFFFFFFF7UL);

    printf("Wszystkie testy zaliczone.\n");
    return 0;
}
