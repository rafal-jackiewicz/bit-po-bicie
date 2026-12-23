/* Rozdział 37.3: model drabinki R-2R. Rezystancje w jednostkach 10 Ω, napięcia w 0,1 mV.
   Drabinkę zwija się od najmłodszego bitu: po każdym szczeblu zostaje źródło zastępcze
   o napięciu u i rezystancji r (twierdzenie Thevenina). */
#ifndef R2R_H
#define R2R_H
#include <stdint.h>

#define R2R_R       1000UL              /* R = 10 kΩ */

/* Napięcie wyjściowe drabinki n-bitowej dla danego kodu.
   u_1: napięcie pinu w stanie wysokim; blad_msb: odchyłka rezystora 2R najstarszego bitu
   w promilach (0 – drabinka idealna) */
static uint32_t r2r_wyjscie(uint8_t kod, uint8_t n, uint32_t u_1, int16_t blad_msb)
{
    uint32_t u = 0, r = 2UL * R2R_R;    /* rezystor zamykający 2R do masy */
    uint8_t i;

    for (i = 0; i < n; i++) {
        uint32_t r2 = 2UL * R2R_R;
        uint32_t u_bit = ((kod >> i) & 1U) ? u_1 : 0;

        if (i == (uint8_t)(n - 1U)) {
            r2 = (uint32_t)((int32_t)r2 + (int32_t)r2 * blad_msb / 1000L);
        }
        u = (u * r2 + u_bit * r + (r + r2) / 2UL) / (r + r2);   /* dzielnik z dwóch źródeł */
        r = r * r2 / (r + r2);                                  /* połączenie równoległe */
        if (i != (uint8_t)(n - 1U)) {
            r += R2R_R;                 /* rezystor R do następnego węzła */
        }
    }
    return u;
}

#endif
