/* Rozdział 19: funkcje poddawane testom. Każda ma dwie wersje: przenośną i „naiwną”,
   która daje dobre wyniki tylko tam, gdzie typ int ma 32 bity. */
#ifndef FUNKCJE_H
#define FUNKCJE_H
#include <stdint.h>

/* Średnia dwóch liczb 16-bitowych, zaokrąglona w dół. */
static inline uint16_t srednia16(uint16_t a, uint16_t b)
{
    return (uint16_t)(((uint32_t)a + b) / 2U);
}

static inline uint16_t srednia16_naiwna(uint16_t a, uint16_t b)
{
    return (uint16_t)((a + b) / 2);             /* suma liczona w typie int */
}

/* Wynik przetwornika 10-bitowego (0..1023) przeliczony na promile zakresu (0..1000). */
static inline uint16_t na_promile(uint16_t x)
{
    return (uint16_t)(((uint32_t)x * 1000U + 511U) / 1023U);
}

static inline uint16_t na_promile_naiwna(uint16_t x)
{
    return (uint16_t)((x * 1000U + 511U) / 1023U);      /* iloczyn liczony w typie int */
}

/* Dzielenie przez 10 mnożeniem przez odwrotność (→ 7.7). */
static inline uint16_t dziel10(uint16_t x)
{
    return (uint16_t)(((uint32_t)x * 52429UL) >> 19);
}

#endif
