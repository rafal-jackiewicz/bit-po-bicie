/* Rozdział 40.6 i 40.10: czas zapisany polami BCD – układ DS3231/DS1307 i RTC w STM32F411.
   Same przeliczenia, bez sprzętu. */
#ifndef RTC_POLA_H
#define RTC_POLA_H
#include <stdint.h>
#include "kalendarz.h"

/* --- DS3231 i DS1307: siedem rejestrów od adresu 0 ------------------------------------------- */
/* 0: sekundy, 1: minuty, 2: godziny, 3: dzień tygodnia 1..7, 4: dzień, 5: miesiąc, 6: rok 00..99.
   Wszystko w BCD. Zakładamy tryb 24-godzinny i lata 2000–2099. */

static inline void ds_na_date(const uint8_t *rej, data_t *d)
{
    d->sekunda = bcd_na_bin(rej[0] & 0x7FU);            /* bit 7 w DS1307: zegar zatrzymany */
    d->minuta = bcd_na_bin(rej[1] & 0x7FU);
    d->godzina = bcd_na_bin(rej[2] & 0x3FU);            /* bit 6: tryb 12-godzinny */
    d->dzien = bcd_na_bin(rej[4] & 0x3FU);
    d->miesiac = bcd_na_bin(rej[5] & 0x1FU);            /* bit 7 w DS3231: wiek */
    d->rok = (uint16_t)(2000U + bcd_na_bin(rej[6]));
}

static inline void data_na_ds(const data_t *d, uint8_t *rej)
{
    uint8_t dt = dzien_tygodnia(data_na_dni(d->rok, d->miesiac, d->dzien));

    rej[0] = bin_na_bcd(d->sekunda);
    rej[1] = bin_na_bcd(d->minuta);
    rej[2] = bin_na_bcd(d->godzina);
    rej[3] = (uint8_t)(dt + 1U);                        /* 1..7; znaczenie nadaje program */
    rej[4] = bin_na_bcd(d->dzien);
    rej[5] = bin_na_bcd(d->miesiac);
    rej[6] = bin_na_bcd((uint8_t)(d->rok % 100U));
}

/* --- STM32F411: rejestry RTC_TR i RTC_DR ----------------------------------------------------- */
/* RTC_TR: bity 21..16 godziny, 14..8 minuty, 6..0 sekundy.
   RTC_DR: bity 23..16 rok, 15..13 dzień tygodnia (1 – poniedziałek, 7 – niedziela),
           12..8 miesiąc, 5..0 dzień. */

static inline uint32_t f4_tr(const data_t *d)
{
    return ((uint32_t)bin_na_bcd(d->godzina) << 16)
         | ((uint32_t)bin_na_bcd(d->minuta) << 8)
         | bin_na_bcd(d->sekunda);
}

static inline uint32_t f4_dr(const data_t *d)
{
    uint8_t dt = dzien_tygodnia(data_na_dni(d->rok, d->miesiac, d->dzien));

    if (dt == 0) {
        dt = 7;                                         /* niedziela ma tu numer 7 */
    }
    return ((uint32_t)bin_na_bcd((uint8_t)(d->rok % 100U)) << 16)
         | ((uint32_t)dt << 13)
         | ((uint32_t)bin_na_bcd(d->miesiac) << 8)
         | bin_na_bcd(d->dzien);
}

static inline void f4_na_date(uint32_t tr, uint32_t dr, data_t *d)
{
    d->sekunda = bcd_na_bin((uint8_t)(tr & 0x7FU));
    d->minuta = bcd_na_bin((uint8_t)((tr >> 8) & 0x7FU));
    d->godzina = bcd_na_bin((uint8_t)((tr >> 16) & 0x3FU));
    d->dzien = bcd_na_bin((uint8_t)(dr & 0x3FU));
    d->miesiac = bcd_na_bin((uint8_t)((dr >> 8) & 0x1FU));
    d->rok = (uint16_t)(2000U + bcd_na_bin((uint8_t)(dr >> 16)));
}

#endif
