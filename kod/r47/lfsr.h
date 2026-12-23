/* Rozdział 47.1–47.3: rejestry przesuwne ze sprzężeniem liniowym (LFSR). */
#ifndef LFSR_H
#define LFSR_H
#include <stdint.h>

/* Maski sprzężenia dla postaci Galois z przesuwaniem w prawo. Bit n-1 maski odpowiada
   najwyższej potędze wielomianu; każda z masek daje ciąg o okresie 2^n - 1 (wydruk w 47.2). */
#define LFSR4_MASKA     0x000CU         /* x^4 + x^3 + 1 */
#define LFSR8_MASKA     0x00B8U         /* x^8 + x^6 + x^5 + x^4 + 1 */
#define LFSR16_MASKA    0xB400U         /* x^16 + x^14 + x^13 + x^11 + 1 */
#define LFSR32_MASKA    0x80200003UL    /* x^32 + x^22 + x^2 + x + 1 */

/* Parzystość słowa: 1, gdy liczba jedynek jest nieparzysta (-> 10.6). */
static inline uint8_t lfsr_parzystosc(uint16_t x)
{
    x ^= (uint16_t)(x >> 8);
    x ^= (uint16_t)(x >> 4);
    x ^= (uint16_t)(x >> 2);
    x ^= (uint16_t)(x >> 1);
    return (uint8_t)(x & 1U);
}

/* Postać Fibonacciego: nowy bit to XOR bitów wskazanych maską; wchodzi od góry (bit n-1). */
static inline uint16_t lfsr_fib(uint16_t x, uint16_t odczepy, uint8_t n)
{
    uint16_t nowy = lfsr_parzystosc((uint16_t)(x & odczepy));

    return (uint16_t)((x >> 1) | (uint16_t)(nowy << (n - 1U)));
}

/* Postać Galois: wysuwany bit decyduje, czy do rejestru dodać (XOR) maskę. */
static inline uint16_t lfsr_galois(uint16_t x, uint16_t maska)
{
    uint8_t wysuniety = (uint8_t)(x & 1U);

    x >>= 1;
    if (wysuniety) {
        x ^= maska;
    }
    return x;
}

/* Maska odczepów postaci Fibonacciego, która daje ten sam ciąg bitów co postać Galois
   z podaną maską: kolejność bitów odwrócona w obrębie n bitów. */
static inline uint16_t lfsr_odczepy(uint16_t maska, uint8_t n)
{
    uint16_t wynik = 0;
    uint8_t i;

    for (i = 0; i < n; i++) {
        if (maska & (uint16_t)(1U << i)) {
            wynik |= (uint16_t)(1U << (n - 1U - i));
        }
    }
    return wynik;
}

/* Okres ciągu: liczba kroków, po której rejestr wraca do stanu początkowego 1. */
static inline uint32_t lfsr_okres(uint16_t maska)
{
    uint16_t x = 1;
    uint32_t n = 0;

    do {
        x = lfsr_galois(x, maska);
        n++;
    } while (x != 1U && n < 70000UL);
    return n;
}

/* --- generator pseudolosowy (47.3) ----------------------------------------------------------- */

static uint16_t los_stan = 0xACE1U;     /* dowolna wartość różna od zera */

static inline void los_ziarno(uint16_t ziarno)
{
    los_stan = (uint16_t)(ziarno | (uint16_t)(ziarno == 0U));   /* zero zamieniamy na 1 */
}

static inline uint8_t los_bit(void)     /* jeden bit: jeden krok rejestru */
{
    uint8_t bit = (uint8_t)(los_stan & 1U);

    los_stan >>= 1;
    if (bit) {
        los_stan ^= LFSR16_MASKA;
    }
    return bit;
}

static inline uint8_t los_bajt(void)    /* osiem kroków: osiem nowych bitów */
{
    uint8_t i;

    for (i = 0; i < 8U; i++) {
        (void)los_bit();
    }
    return (uint8_t)(los_stan >> 8);
}

/* Liczba z przedziału 0..n-1 bez dzielenia: mnożenie 8 x 8 i starszy bajt wyniku. */
static inline uint8_t los_ponizej(uint8_t n)
{
    return (uint8_t)(((uint16_t)los_bajt() * n) >> 8);
}

/* Rejestr 32-bitowy: okres 4 294 967 295 kroków. */
static inline uint32_t lfsr32_krok(uint32_t x)
{
    uint8_t wysuniety = (uint8_t)(x & 1U);

    x >>= 1;
    if (wysuniety) {
        x ^= LFSR32_MASKA;
    }
    return x;
}

/* Generator xorshift (użyty w rozdziale 44): trzy przesunięcia i trzy operacje XOR.
   Jeden krok wymienia wszystkie 16 bitów; okres też wynosi 65 535. */
static inline uint16_t xorshift16(uint16_t x)
{
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    return x;
}

#endif
