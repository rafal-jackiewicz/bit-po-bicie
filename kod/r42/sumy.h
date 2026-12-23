/* Rozdział 42: odległość Hamminga i proste sumy kontrolne. */
#ifndef SUMY_H
#define SUMY_H
#include <stdint.h>

/* Waga: liczba jedynek w bajcie. Pętla wykonuje się tyle razy, ile jest jedynek. */
static inline uint8_t waga(uint8_t x)
{
    uint8_t n = 0;

    while (x) {
        x &= (uint8_t)(x - 1U);         /* gasi najmłodszą jedynkę */
        n++;
    }
    return n;
}

/* Odległość Hamminga: na ilu pozycjach różnią się dwa słowa. XOR zaznacza różnice jedynkami. */
static inline uint8_t odleglosc(uint8_t a, uint8_t b)
{
    return waga((uint8_t)(a ^ b));
}

/* Bit parzystości: 1, gdy liczba jedynek jest nieparzysta. */
static inline uint8_t parzystosc(uint8_t x)
{
    return (uint8_t)(waga(x) & 1U);
}

/* Suma arytmetyczna modulo 256. */
static inline uint8_t suma8(const uint8_t *dane, uint8_t n)
{
    uint8_t s = 0;

    while (n--) {
        s = (uint8_t)(s + *dane++);
    }
    return s;
}

/* Suma XOR: osiem niezależnych bitów parzystości, po jednym na kolumnę. */
static inline uint8_t suma_xor(const uint8_t *dane, uint8_t n)
{
    uint8_t s = 0;

    while (n--) {
        s ^= *dane++;
    }
    return s;
}

/* Suma Fletchera: dwie sumy modulo 255. Druga sumuje kolejne wartości pierwszej,
   więc każdy bajt wchodzi do niej z wagą zależną od położenia.
   Wynik: starszy bajt to suma druga, młodszy to pierwsza. */
static inline uint16_t fletcher16(const uint8_t *dane, uint8_t n)
{
    uint16_t a = 0, b = 0;

    while (n--) {
        a = (uint16_t)((a + *dane++) % 255U);
        b = (uint16_t)((b + a) % 255U);
    }
    return (uint16_t)((b << 8) | a);
}

#endif
