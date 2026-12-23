/* Rozdział 47.7: ramki pilotów podczerwieni – kod NEC (odstęp impulsów) i RC5 (Manchester).
   Czasy w mikrosekundach; dekodery dostają odstępy między zboczami zmierzone timerem. */
#ifndef PILOT_H
#define PILOT_H
#include <stdint.h>
#include "manchester.h"

/* --- NEC: odstępy między początkami kolejnych paczek fali nośnej --------------------------- */

#define NEC_ZERO_US     1125U       /* bit 0 */
#define NEC_JEDEN_US    2250U       /* bit 1 */
#define NEC_START_US    13500U      /* paczka 9 ms i przerwa 4,5 ms */
#define NEC_POWT_US     11250U      /* powtórzenie: paczka 9 ms i przerwa 2,25 ms */

#define NEC_NIC         0U          /* ramka w toku albo cisza */
#define NEC_RAMKA       1U          /* odebrano adres i rozkaz */
#define NEC_POWTORZENIE 2U          /* klawisz nadal wciśnięty */
#define NEC_BLAD        3U          /* zły odstęp albo niezgodne bajty zanegowane */

#define NEC_CZEKA       0xFFU       /* wartość pola ile: jeszcze nie było startu */

typedef struct {
    uint8_t  ile;                   /* liczba odebranych bitów */
    uint32_t dane;                  /* pierwszy odebrany bit jest najmłodszy */
} nec_t;

static inline void nec_init(nec_t *d)
{
    d->ile = NEC_CZEKA;
    d->dane = 0;
}

/* Kolejne zbocze; odstep to czas od poprzedniego zbocza tego samego kierunku. */
static inline uint8_t nec_zbocze(nec_t *d, uint16_t odstep, uint8_t *adres, uint8_t *rozkaz)
{
    uint8_t b0, b1, b2, b3;

    if (odstep >= 12375U && odstep < 14850U) {      /* start: zaczynamy zbierać bity */
        d->ile = 0;
        d->dane = 0;
        return NEC_NIC;
    }
    if (odstep >= 10125U && odstep < 12375U) {
        d->ile = NEC_CZEKA;
        return NEC_POWTORZENIE;
    }
    if (d->ile == NEC_CZEKA) {
        return NEC_NIC;                             /* zbocza przed startem pomijamy */
    }
    if (odstep < 844U || odstep >= 2813U) {         /* 0,75 x 1125 i 1,25 x 2250 */
        d->ile = NEC_CZEKA;
        return NEC_BLAD;
    }
    d->dane >>= 1;
    if (odstep >= 1688U) {                          /* próg w połowie między 1125 a 2250 */
        d->dane |= 0x80000000UL;
    }
    if (++d->ile < 32U) {
        return NEC_NIC;
    }
    d->ile = NEC_CZEKA;
    b0 = (uint8_t)d->dane;
    b1 = (uint8_t)(d->dane >> 8);
    b2 = (uint8_t)(d->dane >> 16);
    b3 = (uint8_t)(d->dane >> 24);
    if ((uint8_t)(b0 ^ b1) != 0xFFU || (uint8_t)(b2 ^ b3) != 0xFFU) {
        return NEC_BLAD;
    }
    *adres = b0;
    *rozkaz = b2;
    return NEC_RAMKA;
}

/* --- RC5: 14 bitów w kodzie Manchester, połówka bitu 889 us ------------------------------- */

#define RC5_POLOWKA_US  889U

typedef struct {
    uint8_t przelacznik;            /* zmienia się przy każdym nowym naciśnięciu klawisza */
    uint8_t adres;                  /* 5 bitów */
    uint8_t rozkaz;                 /* 6 bitów */
} rc5_t;

/* Rozłóż 14 odebranych bitów (pierwszy odebrany jest najstarszy) na pola. */
static inline uint8_t rc5_pola(uint16_t bity, rc5_t *r)
{
    if ((bity & 0x3000U) != 0x3000U) {      /* dwa bity startu muszą być jedynkami */
        return 0;
    }
    r->przelacznik = (uint8_t)((bity >> 11) & 1U);
    r->adres = (uint8_t)((bity >> 6) & 0x1FU);
    r->rozkaz = (uint8_t)(bity & 0x3FU);
    return 1;
}

/* Zdekoduj ramkę z tablicy odstępów między kolejnymi zboczami (oboma kierunkami). */
static inline uint8_t rc5_dekoduj(const uint16_t *odstepy, uint8_t n, rc5_t *r)
{
    man_dek_t d;
    uint8_t i;

    man_start(&d, RC5_POLOWKA_US, 1);       /* pierwsze zbocze: środek pierwszego bitu startu */
    for (i = 0; i < n && d.ile < 14U; i++) {
        if (man_zbocze(&d, odstepy[i]) == MAN_BLAD) {
            return 0;
        }
    }
    if (d.ile != 14U) {
        return 0;
    }
    return rc5_pola((uint16_t)d.dane, r);
}

#endif
