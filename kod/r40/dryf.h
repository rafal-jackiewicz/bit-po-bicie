/* Rozdział 40.5: korekcja dryfu zegara. Bez sprzętu. Rachunek ppm: rozdział 26.2. */
#ifndef DRYF_H
#define DRYF_H
#include <stdint.h>

/* Błąd zegara w milisekundach na dobę: 1 ppm to 86,4 ms */
static inline uint32_t dryf_ms_na_dobe(uint16_t ppm)
{
    return ((uint32_t)ppm * 864UL + 5UL) / 10UL;
}

/* Po ilu sekundach błąd urośnie do jednej sekundy */
static inline uint32_t sekund_do_bledu_1s(uint16_t ppm)
{
    return 1000000UL / ppm;
}

/* --- korekcja programowa ---------------------------------------------------------------------- */
/* Zegar liczy tyknięcia o częstotliwości f_tyk; sekunda to nominalnie f_tyk tyknięć.
   Przy odchyłce o 'ppm' prawdziwa sekunda trwa f_tyk * (1 +/- ppm / 10^6) tyknięć.
   Część ułamkową zbieramy w liczniku reszty, tak jak w korekcji ułamkowej timera (-> 30.4). */
typedef struct {
    uint32_t krok;                      /* ppm * f_tyk: przyrost reszty na sekundę */
    uint32_t reszta;                    /* zebrane milionowe części tyknięcia */
} korekta_t;

static inline void korekta_ustaw(korekta_t *k, uint16_t ppm, uint16_t f_tyk)
{
    k->krok = (uint32_t)ppm * f_tyk;
    k->reszta = 0;
}

/* Wywoływana raz na sekundę. Zwraca, o ile tyknięć wydłużyć (zegar spieszy) albo skrócić
   (zegar się spóźnia) następną sekundę. */
static inline uint8_t korekta_sekunda(korekta_t *k)
{
    uint8_t ile = 0;

    k->reszta += k->krok;
    while (k->reszta >= 1000000UL) {
        k->reszta -= 1000000UL;
        ile++;
    }
    return ile;
}

/* --- korekcja sprzętowa ----------------------------------------------------------------------- */
/* STM32F103 i STM32F411 pomijają zadaną liczbę impulsów kwarcu na każde 2^20 impulsów
   (32 sekundy). Jeden pominięty impuls to 10^6 / 2^20 = 0,954 ppm. */
static inline uint16_t ppm_na_impulsy(uint16_t ppm)
{
    return (uint16_t)(((uint32_t)ppm * 1048576UL + 500000UL) / 1000000UL);
}

/* STM32F411, rejestr RTC_CALR: bity 8..0 (CALM) – ile impulsów pominąć, bit 15 (CALP) – dodaj 512.
   korekta_ppm > 0 przyspiesza zegar, < 0 zwalnia. Zakres mniej więcej od -487 do +488 ppm. */
static inline uint16_t f4_calr(int16_t korekta_ppm)
{
    if (korekta_ppm > 0) {
        return (uint16_t)(0x8000U | (512U - ppm_na_impulsy((uint16_t)korekta_ppm)));
    }
    return ppm_na_impulsy((uint16_t)-korekta_ppm);
}

#endif
