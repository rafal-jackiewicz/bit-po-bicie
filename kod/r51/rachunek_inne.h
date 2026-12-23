/* Rozdział 51.3: dwa inne sposoby policzenia f = 1000 * dn * F_LICZNIKA / dt.
   Do porównania kosztów (koszt.c) i wyników (rachunki.c, pc/testy.c); miernik ich nie używa. */
#ifndef RACHUNEK_INNE_H
#define RACHUNEK_INNE_H
#include <stdint.h>
#include "rachunek.h"

/* Sposób pierwszy: wynik pośredni w 64 bitach. Jedna linijka, ale kompilator dołącza
   procedurę dzielenia 64-bitowego. */
static inline uint32_t czest_mhz_64(uint16_t dn, uint32_t dt)
{
    uint64_t licznik = (uint64_t)dn * (F_LICZNIKA * 1000ULL);

    if (dt == 0) {
        return 0;
    }
    return (uint32_t)((licznik + dt / 2U) / dt);
}

/* Sposób drugi: dzielenie pisemne jak w czest_mhz(), ale każda cyfra z instrukcji dzielenia. */
static inline uint32_t czest_mhz_dziel(uint16_t dn, uint32_t dt)
{
    uint32_t a = (uint32_t)dn * F_LICZNIKA;
    uint32_t q, r, c;
    uint8_t i;

    if (dt == 0) {
        return 0;
    }
    q = a / dt;
    r = a - q * dt;
    if (q > 4294966UL) {
        return MHZ_ZA_DUZO;
    }
    for (i = 0; i < 3; i++) {
        r *= 10UL;
        c = r / dt;
        r -= c * dt;
        q = q * 10UL + c;
    }
    if (r >= dt - r) {
        q++;
    }
    return q;
}

#endif
