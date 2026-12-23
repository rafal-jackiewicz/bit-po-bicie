/* Rozdział 36.7: nadpróbkowanie. Model przetwornika 10-bitowego z opcjonalnym szumem. */
#ifndef NADPROBKOWANIE_H
#define NADPROBKOWANIE_H
#include <stdint.h>

/* Generator liczb pseudolosowych: x = (a * x + c) mod 2^16 (-> 16.1) */
static uint16_t los_stan = 1;

static uint16_t los16(void)
{
    los_stan = (uint16_t)(los_stan * 25173U + 13849U);
    return los_stan;
}

/* Model przetwornika. Wejście w szesnastych częściach LSB (4 bity ułamka), wynik: kod całkowity.
   szum = 0: przetwornik idealny.
   szum = 1: do wejścia dodany szum równomierny o rozpiętości 1 LSB. */
static uint16_t adc_model(uint16_t wejscie_x16, uint8_t szum)
{
    uint16_t x = wejscie_x16;

    if (szum) {
        x = (uint16_t)(x + ((los16() >> 12) & 0x0FU));  /* 0..15 szesnastych: szum 1 LSB */
        x = (uint16_t)(x - 8U);                         /* wyśrodkowany wokół zera */
    }
    return (uint16_t)(x >> 4);                          /* kwantyzacja: odrzucenie ułamka */
}

/* Nadpróbkowanie: suma 4^k próbek przesunięta o k bitów w prawo ma k dodatkowych bitów */
static uint16_t nadprobkuj(uint16_t wejscie_x16, uint8_t k, uint8_t szum)
{
    uint32_t suma = 0;
    uint16_t i, ile = (uint16_t)(1U << (2U * k));       /* 4^k */

    for (i = 0; i < ile; i++) {
        suma += adc_model(wejscie_x16, szum);
    }
    return (uint16_t)((suma + (1UL << (k - 1))) >> k);  /* z zaokrągleniem */
}

#endif
