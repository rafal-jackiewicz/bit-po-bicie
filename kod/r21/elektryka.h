/* Rozdział 21: rachunki elektryczne w liczbach całkowitych.
   Jednostki dobrane tak, żeby wyniki mieściły się w 32 bitach bez ułamków:
   napięcie w mV, prąd w uA, rezystancja w omach, moc w uW, pojemność w nF, czas w us.
   Przydatne zależności:  mV * 1000 / om = uA,   mV * uA / 1000 = uW,   om * nF / 1000 = us. */
#ifndef ELEKTRYKA_H
#define ELEKTRYKA_H
#include <stdint.h>
#include "pamiec.h"

/* Szereg E24: 24 wartości na dekadę, tolerancja 5% */
static const W_FLASH uint8_t E24[24] = {
    10, 11, 12, 13, 15, 16, 18, 20, 22, 24, 27, 30,
    33, 36, 39, 43, 47, 51, 56, 62, 68, 75, 82, 91
};

/* Dekada: taka potęga dziesiątki m, że 10 m < r <= 100 m (dla r <= 10 wynikiem jest 1) */
static uint32_t dekada(uint32_t r)
{
    uint32_t m = 1;
    while (r > 100UL * m) {
        m *= 10UL;
    }
    return m;
}

/* Najmniejsza wartość szeregu E24 nie mniejsza od r: tak dobieramy rezystor ograniczający prąd */
static uint32_t e24_w_gore(uint32_t r)
{
    uint32_t m = dekada(r);
    uint8_t i;
    for (i = 0; i < 24; i++) {
        if ((uint32_t)E24[i] * m >= r) {
            return (uint32_t)E24[i] * m;
        }
    }
    return 100UL * m;
}

/* Największa wartość szeregu E24 nie większa od r: tak dobieramy rezystor bazy */
static uint32_t e24_w_dol(uint32_t r)
{
    uint32_t m = dekada(r);
    uint8_t i = 24;
    if (r >= 100UL * m) {
        return 100UL * m;
    }
    while (i > 0) {
        i--;
        if ((uint32_t)E24[i] * m <= r) {
            return (uint32_t)E24[i] * m;
        }
    }
    return 91UL * (m / 10UL);       /* r leży między 9,1 m a 10 m */
}

/* Prawo Ohma: I = U / R. Wynik w uA, obcięty w dół. */
static uint32_t prad_uA(uint16_t u_mV, uint32_t r_om)
{
    return (uint32_t)u_mV * 1000UL / r_om;
}

/* Prawo Ohma: R = U / I. Wynik w omach, zaokrąglony w górę: mniejszy rezystor dałby większy prąd. */
static uint32_t rezystor_om(uint16_t u_mV, uint32_t i_uA)
{
    return ((uint32_t)u_mV * 1000UL + i_uA - 1UL) / i_uA;
}

/* Moc: P = U * I. Wynik w uW. Poprawne dla u_mV * i_uA < 2^32, czyli na przykład 5 V i 850 mA. */
static uint32_t moc_uW(uint16_t u_mV, uint32_t i_uA)
{
    return (uint32_t)u_mV * i_uA / 1000UL;
}

/* Dzielnik napięcia bez obciążenia: U_wy = U_we * R_dol / (R_gora + R_dol).
   Poprawne dla u_mV * r_dol < 2^32, czyli na przykład 5 V i 850 kiloomów. */
static uint16_t dzielnik_mV(uint16_t u_mV, uint32_t r_gora, uint32_t r_dol)
{
    return (uint16_t)((uint32_t)u_mV * r_dol / (r_gora + r_dol));
}

/* Rezystor bazy tranzystora pracującego jako klucz:
   I_B = zapas * I_C / beta,   R_B = (U_ster - U_BE) / I_B,   U_BE = 0,7 V. */
static uint32_t rezystor_bazy_om(uint16_t u_ster_mV, uint32_t i_c_uA, uint16_t beta, uint8_t zapas)
{
    uint32_t i_b_uA = i_c_uA * zapas / beta;
    return (uint32_t)(u_ster_mV - 700U) * 1000UL / i_b_uA;
}

/* Stała czasowa: tau = R * C. Wynik w us. */
static uint32_t tau_us(uint32_t r_om, uint32_t c_nF)
{
    return r_om * c_nF / 1000UL;
}

#endif
