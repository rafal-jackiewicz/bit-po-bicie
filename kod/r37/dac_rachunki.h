/* Rozdział 37: rachunki przetwornika cyfrowo-analogowego. Funkcje nie dotykają sprzętu. */
#ifndef DAC_RACHUNKI_H
#define DAC_RACHUNKI_H
#include <stdint.h>

/* Model przetwornika n-bitowego: U_wy = kod * U_ref / 2^n, w miliwoltach, z zaokrągleniem */
static inline uint16_t dac_mv(uint16_t kod, uint16_t u_ref_mv, uint8_t n)
{
    return (uint16_t)(((uint32_t)kod * u_ref_mv + (1UL << (n - 1))) >> n);
}

/* Zadanie odwrotne: kod najbliższy żądanemu napięciu, ograniczony do 2^n - 1 */
static inline uint16_t dac_kod(uint16_t u_mv, uint16_t u_ref_mv, uint8_t n)
{
    uint32_t kod = (((uint32_t)u_mv << n) + u_ref_mv / 2U) / u_ref_mv;
    uint32_t maks = (1UL << n) - 1UL;

    return (uint16_t)(kod > maks ? maks : kod);
}

/* Akumulator fazy 16-bitowy: krok = f * 2^16 / f_s (z zaokrągleniem), f = f_s * krok / 2^16 */
#define DDS_KROK(f_hz, f_s)     ((uint16_t)((((uint32_t)(f_hz) << 16) + (f_s) / 2UL) / (f_s)))

/* Częstotliwość rzeczywista w setnych herca */
static inline uint32_t dds_f_setne(uint16_t krok, uint32_t f_s)
{
    uint32_t iloczyn = f_s * krok;      /* mieści się w 32 bitach dla f_s do 65 535 Hz */

    return (iloczyn >> 16) * 100UL + (((iloczyn & 0xFFFFUL) * 100UL) >> 16);
}

/* PWM z filtrem RC: tętnienia międzyszczytowe przy wypełnieniu 1/2, gdy RC >> T:
   dU = U_ref * T / (4 * RC). Czasy w mikrosekundach, wynik w miliwoltach. */
static inline uint16_t pwm_tetnienia_mv(uint16_t u_ref_mv, uint32_t t_us, uint32_t rc_us)
{
    return (uint16_t)((uint32_t)u_ref_mv * t_us / (4UL * rc_us));
}

/* Czas ustalania z dokładnością do 1/2 LSB przy n bitach: t = RC * (n + 1) * ln 2 */
static inline uint32_t rc_ustalanie_us(uint32_t rc_us, uint8_t n)
{
    return rc_us * (uint32_t)(n + 1U) * 693UL / 1000UL;
}

/* Komparator z histerezą (-> 44.8): wyjście zmienia się na 1 powyżej progu górnego,
   na 0 poniżej progu dolnego, a pomiędzy nimi zostaje bez zmian */
static inline uint8_t komparator(uint8_t stan, uint16_t u, uint16_t prog_dolny, uint16_t prog_gorny)
{
    if (u > prog_gorny) {
        return 1;
    }
    if (u < prog_dolny) {
        return 0;
    }
    return stan;
}

#endif
