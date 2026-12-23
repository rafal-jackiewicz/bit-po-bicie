/* Rozdział 38: rachunki watchdoga i bilansu energii. Funkcje nie dotykają sprzętu. */
#ifndef ENERGIA_H
#define ENERGIA_H
#include <stdint.h>

/* ---- okres watchdoga w milisekundach (38.1) ------------------------------------------------ */

/* STC8H: t = 12 * 32768 * 2^(WDT_PS + 1) / f_sys */
static inline uint32_t stc8h_wdt_ms(uint16_t f_khz, uint8_t wdt_ps)
{
    return ((12UL * 32768UL) << (wdt_ps + 1U)) / f_khz;
}

/* CH552: licznik 8-bitowy taktowany f_sys / 65536, liczy od wpisanej wartości do przepełnienia */
static inline uint32_t ch552_wdt_ms(uint16_t f_khz, uint8_t poczatek)
{
    return 65536UL * (256UL - poczatek) / f_khz;
}

/* ATmega: generator 128 kHz, 2048 * 2^WDP taktów: 16 ms * 2^WDP (WDP = 0..9) */
static inline uint32_t avr_wdt_ms(uint8_t wdp)
{
    return 16UL << wdp;
}

/* PIC18F45K22: okres podstawowy 4 ms razy postskaler 2^WDTPS (WDTPS = 0..15) */
static inline uint32_t pic_wdt_ms(uint8_t wdtps)
{
    return 4UL << wdtps;
}

/* STM32, IWDG: t = 4 * 2^PR * (RLR + 1) / f_LSI */
static inline uint32_t iwdg_ms(uint8_t pr, uint16_t rlr, uint16_t f_lsi_hz)
{
    return (4UL << pr) * (rlr + 1UL) * 1000UL / f_lsi_hz;
}

#define IWDG_BRAK   0xFFFFU

/* Zadanie odwrotne: najmniejszy preskaler, przy którym okres nie krótszy niż żądany
   mieści się w 12 bitach RLR. Zwraca RLR, a przez wskaźnik PR; IWDG_BRAK, gdy się nie da. */
static inline uint16_t iwdg_dobierz(uint16_t t_ms, uint16_t f_lsi_hz, uint8_t *pr)
{
    uint8_t p;

    for (p = 0; p <= 6; p++) {
        uint32_t dzielnik = 1000UL * (4UL << p);
        uint32_t n = ((uint32_t)t_ms * f_lsi_hz + dzielnik - 1UL) / dzielnik;   /* w górę */

        if (n >= 1UL && n <= 4096UL) {
            *pr = p;
            return (uint16_t)(n - 1UL);
        }
    }
    return IWDG_BRAK;
}

/* Okres rzeczywisty, gdy generator ma częstotliwość f zamiast nominalnej f_nom */
static inline uint32_t okres_przy_f(uint32_t t_nom_ms, uint16_t f_nom, uint16_t f)
{
    return t_nom_ms * f_nom / f;
}

/* ---- watchdog okienkowy STM32, WWDG (38.2) -------------------------------------------------- */

/* Jeden takt licznika: 4096 * 2^WDGTB okresów zegara PCLK1, w mikrosekundach */
static inline uint32_t wwdg_takt_us(uint16_t f_pclk1_khz, uint8_t wdgtb)
{
    return (4096000UL << wdgtb) / f_pclk1_khz;
}

/* Licznik startuje od T i liczy w dół. Odświeżenie jest dozwolone, gdy licznik < W (W <= T);
   reset następuje przy przejściu z 0x40 na 0x3F. Czasy od ostatniego odświeżenia: */
static inline uint32_t wwdg_najwczesniej_us(uint32_t takt_us, uint8_t t, uint8_t w)
{
    return takt_us * (uint32_t)(t - w + 1U);
}

static inline uint32_t wwdg_najpozniej_us(uint32_t takt_us, uint8_t t)
{
    return takt_us * (uint32_t)(t - 0x3FU);
}

/* ---- bilans energii (38.4–38.6) ------------------------------------------------------------- */

/* Średni prąd urządzenia, które w każdym okresie pracuje przez t_akt, a resztę śpi.
   Prądy w dziesiątych częściach mikroampera (10 = 1 µA), czasy w milisekundach.
   I_śr = I_sen + (I_akt - I_sen) * t_akt / T; ograniczenie: I_akt * t_akt < 2^32 */
static inline uint32_t prad_sredni(uint32_t i_akt, uint32_t t_akt_ms,
                                   uint32_t i_sen, uint32_t okres_ms)
{
    return i_sen + ((i_akt - i_sen) * t_akt_ms + okres_ms / 2UL) / okres_ms;
}

/* Czas pracy w godzinach: pojemność w mAh, wykorzystana w podanym procencie,
   prąd średni w dziesiątych częściach mikroampera */
static inline uint32_t czas_pracy_h(uint16_t pojemnosc_mah, uint8_t procent, uint32_t i_sr)
{
    return (uint32_t)pojemnosc_mah * procent * 100UL / i_sr;
}

/* Ładunek zużyty na zadanie o stałej liczbie taktów zegara: Q = I * n / f.
   Prąd w mikroamperach, liczba taktów w tysiącach, częstotliwość w kHz; wynik w mikrokulombach */
static inline uint32_t ladunek_uc(uint32_t i_ua, uint32_t n_tys, uint32_t f_khz)
{
    return i_ua * n_tys / f_khz;
}

#endif
