/* Rozdział 47: nadajniki próbne. Wytwarzają tablice odstępów takie, jakie zmierzyłby timer,
   z błędem zegara i z drganiem zboczy z generatora pseudolosowego (47.3). */
#ifndef NADAJNIKI_H
#define NADAJNIKI_H
#include <stdint.h>
#include "lfsr.h"

static int8_t nad_zegar;           /* błąd zegara nadajnika w procentach, ze znakiem */
static uint8_t nad_drganie;        /* przypadkowe przesunięcie każdego odstępu: +-tyle us */

/* Odstęp taki, jaki zmierzy odbiornik: wydłużony lub skrócony o błąd zegara nadajnika
   i przesunięty losowo o najwyżej +-nad_drganie mikrosekund. */
static inline uint16_t zmierzony(uint16_t x)
{
    int32_t y = (int32_t)x + ((int32_t)x * nad_zegar) / 100L;
    uint16_t los = (uint16_t)(((uint16_t)los_bajt() * (2U * nad_drganie + 1U)) >> 8);

    return (uint16_t)(y - nad_drganie + los);
}

/* DHT22: 40 odstępów między zboczami opadającymi; 50 us + 27 us albo 50 us + 70 us. */
static inline void dht22_nadaj(const uint8_t *bajty, uint8_t *odstepy)
{
    uint8_t i;

    for (i = 0; i < 40U; i++) {
        uint8_t bit = (uint8_t)((bajty[i >> 3] >> (7U - (i & 7U))) & 1U);

        odstepy[i] = (uint8_t)zmierzony((uint16_t)(bit ? 120U : 77U));
    }
}

/* NEC: start i 32 odstępy; adres, ~adres, rozkaz, ~rozkaz, każdy bajt od najmłodszego bitu. */
static inline void nec_nadaj(uint8_t adres, uint8_t rozkaz, uint16_t *odstepy)
{
    uint32_t dane = (uint32_t)adres | ((uint32_t)(uint8_t)~adres << 8)
                    | ((uint32_t)rozkaz << 16) | ((uint32_t)(uint8_t)~rozkaz << 24);
    uint8_t i;

    odstepy[0] = zmierzony(13500U);
    for (i = 0; i < 32U; i++) {
        odstepy[i + 1U] = zmierzony((uint16_t)((dane & 1UL) ? 2250U : 1125U));
        dane >>= 1;
    }
}

/* Manchester: n bitów (najstarszy pierwszy, pierwszy musi być jedynką) -> odstępy między
   zboczami, licząc od zbocza w środku pierwszego bitu. Zwraca liczbę odstępów. */
static inline uint8_t man_nadaj(uint32_t bity, uint8_t n, uint16_t t, uint16_t *odstepy)
{
    uint8_t i, ile = 0, poprzedni = 1, bit;

    for (i = 1; i < n; i++) {
        bit = (uint8_t)((bity >> (n - 1U - i)) & 1UL);
        if (bit == poprzedni) {     /* zbocze na granicy, potem zbocze w środku */
            odstepy[ile++] = zmierzony(t);
            odstepy[ile++] = zmierzony(t);
        } else {                    /* brak zbocza na granicy */
            odstepy[ile++] = zmierzony((uint16_t)(2U * t));
        }
        poprzedni = bit;
    }
    return ile;
}

#endif
