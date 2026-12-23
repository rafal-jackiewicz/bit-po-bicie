/* Rozdział 47.5: kod Hamminga (7,4) i jego rozszerzenie (8,4).
   Słowo kodowe: bit 0 to pozycja 1, bit 6 to pozycja 7. Bity kontrolne stoją na pozycjach
   1, 2, 4 (potęgi dwójki), bity danych d0..d3 na pozycjach 3, 5, 6, 7. */
#ifndef HAMMING_H
#define HAMMING_H
#include <stdint.h>

/* Wiersze macierzy kontrolnej H jako maski: wiersz k obejmuje pozycje, których numer
   ma ustawiony bit k. */
#define HAM_H0  0x55U       /* pozycje 1, 3, 5, 7 */
#define HAM_H1  0x66U       /* pozycje 2, 3, 6, 7 */
#define HAM_H2  0x78U       /* pozycje 4, 5, 6, 7 */

/* Kolumny macierzy generującej G jako maski: słowo kodowe dla pojedynczego bitu danych. */
#define HAM_G0  0x07U       /* d0: pozycje 1, 2, 3 */
#define HAM_G1  0x19U       /* d1: pozycje 1, 4, 5 */
#define HAM_G2  0x2AU       /* d2: pozycje 2, 4, 6 */
#define HAM_G3  0x4BU       /* d3: pozycje 1, 2, 4, 7 */

static inline uint8_t ham_parzystosc(uint8_t x)     /* 1, gdy jedynek jest nieparzyście wiele */
{
    x ^= (uint8_t)(x >> 4);
    x ^= (uint8_t)(x >> 2);
    x ^= (uint8_t)(x >> 1);
    return (uint8_t)(x & 1U);
}

/* Cztery bity danych -> siedem bitów słowa kodowego. */
static inline uint8_t ham74_koduj(uint8_t d)
{
    uint8_t w = 0;

    if (d & 0x01U) { w ^= HAM_G0; }
    if (d & 0x02U) { w ^= HAM_G1; }
    if (d & 0x04U) { w ^= HAM_G2; }
    if (d & 0x08U) { w ^= HAM_G3; }
    return w;
}

/* Syndrom: 0, gdy słowo jest poprawne; w przeciwnym razie numer pozycji (1..7) błędnego bitu. */
static inline uint8_t ham74_syndrom(uint8_t w)
{
    return (uint8_t)(ham_parzystosc((uint8_t)(w & HAM_H0))
                     | (uint8_t)(ham_parzystosc((uint8_t)(w & HAM_H1)) << 1)
                     | (uint8_t)(ham_parzystosc((uint8_t)(w & HAM_H2)) << 2));
}

/* Wyjmij cztery bity danych z pozycji 3, 5, 6, 7. */
static inline uint8_t ham74_dane(uint8_t w)
{
    return (uint8_t)(((w >> 2) & 0x01U) | ((w >> 3) & 0x0EU));
}

/* Popraw pojedynczy błąd i zwróć dane. *syndrom dostaje numer poprawionej pozycji albo 0. */
static inline uint8_t ham74_dekoduj(uint8_t w, uint8_t *syndrom)
{
    uint8_t s = ham74_syndrom(w);

    if (s) {
        w ^= (uint8_t)(1U << (s - 1U));
    }
    *syndrom = s;
    return ham74_dane(w);
}

/* --- kod rozszerzony (8,4): bit 7 to parzystość całego słowa -------------------------------- */

#define HAM_DOBRY       0U  /* słowo bez błędu */
#define HAM_POPRAWIONY  1U  /* jeden błąd, poprawiony */
#define HAM_PODWOJNY    2U  /* dwa błędy: wykryte, nie do poprawienia */

static inline uint8_t ham84_koduj(uint8_t d)
{
    uint8_t w = ham74_koduj(d);

    return (uint8_t)(w | (uint8_t)(ham_parzystosc(w) << 7));
}

static inline uint8_t ham84_dekoduj(uint8_t w, uint8_t *dane)
{
    uint8_t s = ham74_syndrom((uint8_t)(w & 0x7FU));
    uint8_t p = ham_parzystosc(w);          /* 0, gdy parzystość całego słowa się zgadza */

    if (s == 0U) {
        *dane = ham74_dane(w);
        return (uint8_t)(p ? HAM_POPRAWIONY : HAM_DOBRY);   /* p = 1: błędny sam bit 7 */
    }
    if (p == 0U) {
        return HAM_PODWOJNY;                /* syndrom niezerowy, a parzystość zgodna */
    }
    w ^= (uint8_t)(1U << (s - 1U));
    *dane = ham74_dane(w);
    return HAM_POPRAWIONY;
}

#endif
