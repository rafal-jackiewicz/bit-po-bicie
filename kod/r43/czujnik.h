/* Rozdział 43: termistor NTC – od kodu ADC do temperatury, z wykrywaniem uszkodzeń. */
#ifndef CZUJNIK_H
#define CZUJNIK_H
#include <stdint.h>
#include "tablica.h"
#include "ntc_tablica.h"

typedef enum {
    NTC_DOBRY,
    NTC_ZWARCIE,                        /* kod bliski zera: termistor zwarty do masy */
    NTC_PRZERWA,                        /* kod bliski pełnej skali: termistor odłączony */
    NTC_POZA_ZAKRESEM                   /* czujnik działa, ale temperatura jest poza tablicą */
} ntc_stan_t;

#define NTC_KOD_ZWARCIE     8           /* poniżej: rezystancja < 80 omów, czyli ponad 190 st. C */
#define NTC_KOD_PRZERWA     1016        /* powyżej: rezystancja > 1,3 megaoma, poniżej -60 st. C */
#define NTC_KOD_MIN         38          /* 120 st. C */
#define NTC_KOD_MAX         994         /* -40 st. C */

/* Temperatura w dziesiątych częściach stopnia. Gdy stan nie jest NTC_DOBRY,
   *t dostaje skrajną wartość tablicy (poza zakresem) albo zostaje bez zmian (zwarcie, przerwa). */
static inline ntc_stan_t ntc_temperatura(uint16_t kod, int16_t *t)
{
    if (kod < NTC_KOD_ZWARCIE) {
        return NTC_ZWARCIE;
    }
    if (kod > NTC_KOD_PRZERWA) {
        return NTC_PRZERWA;
    }
    *t = interp_punkty(ntc_wezel_kod, ntc_wezel_temp, NTC_WEZLOW, (int16_t)kod);
    if (kod < NTC_KOD_MIN || kod > NTC_KOD_MAX) {
        return NTC_POZA_ZAKRESEM;
    }
    return NTC_DOBRY;
}

#endif
