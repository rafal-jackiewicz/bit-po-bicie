/* Rozdział 49.2: trzy sposoby zapisania numeru stanu w bitach.
   Kod dwójkowy to numery 0, 1, 2, 3; kod 1 z n ma jeden bit na stan; kod Graya (-> 10.3)
   zmienia jeden bit między sąsiednimi numerami. */
#ifndef KODY_H
#define KODY_H
#include <stdint.h>
#include "schody.h"

/* Stany automatu schodowego w kodzie 1 z n: bit o numerze równym numerowi stanu. */
#define H_WYLACZONE     (1U << ST_WYLACZONE)    /* 0001 */
#define H_SWIECI        (1U << ST_SWIECI)       /* 0010 */
#define H_OSTRZEGA      (1U << ST_OSTRZEGA)     /* 0100 */
#define H_STALE         (1U << ST_STALE)        /* 1000 */
#define H_WSZYSTKIE     0x0FU

static inline uint8_t na_1zn(uint8_t stan)      /* numer stanu -> kod 1 z n */
{
    return (uint8_t)(1U << stan);
}

static inline uint8_t na_gray(uint8_t stan)     /* numer stanu -> kod Graya (-> 10.4) */
{
    return (uint8_t)(stan ^ (stan >> 1));
}

/* Pytanie o grupę stanów: "czy lampa świeci pełną mocą", czyli SWIECI albo STALE. */
static inline uint8_t pelna_moc_bin(uint8_t stan)
{
    return (uint8_t)(stan == ST_SWIECI || stan == ST_STALE);    /* dwa porównania */
}

static inline uint8_t pelna_moc_1zn(uint8_t h)
{
    return (uint8_t)((h & (H_SWIECI | H_STALE)) != 0U);         /* jedna maska */
}

/* Kod 1 z n jest poprawny, gdy ma dokładnie jedną jedynkę w dozwolonych bitach (-> 14.1). */
static inline uint8_t poprawny_1zn(uint8_t h)
{
    return (uint8_t)(h != 0U && (h & (uint8_t)(h - 1U)) == 0U && (h & (uint8_t)~H_WSZYSTKIE) == 0U);
}

/* Ile bitów różni dwa kody: liczba jedynek w a XOR b (odległość Hamminga, -> 42.1). */
static inline uint8_t rozne_bity(uint8_t a, uint8_t b)
{
    uint8_t x = (uint8_t)(a ^ b), n = 0;

    while (x != 0U) {
        x &= (uint8_t)(x - 1U);         /* zeruje najmłodszą jedynkę (-> 14.2) */
        n++;
    }
    return n;
}

#endif
