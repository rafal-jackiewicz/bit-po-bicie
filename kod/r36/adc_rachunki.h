/* Rozdział 36: rachunki przetwornika analogowo-cyfrowego. Funkcje nie dotykają sprzętu. */
#ifndef ADC_RACHUNKI_H
#define ADC_RACHUNKI_H
#include <stdint.h>

#define DZIEL_ZAOKR(a, b)       (((a) + (b) / 2) / (b))
#define DZIEL_W_GORE(a, b)      (((a) + (b) - 1UL) / (b))

/* Model idealnego przetwornika n-bitowego: kod = podłoga(U * 2^n / U_ref), z nasyceniem */
static inline uint16_t adc_kod(uint32_t u_mv, uint32_t u_ref_mv, uint8_t n)
{
    uint32_t kod = (u_mv << n) / u_ref_mv;
    uint32_t maks = (1UL << n) - 1UL;

    return (uint16_t)(kod > maks ? maks : kod);
}

/* Zadanie odwrotne: U = kod * U_ref / 2^n, w miliwoltach, z zaokrągleniem (-> 6.6) */
static inline uint16_t adc_na_mv(uint16_t kod, uint16_t u_ref_mv, uint8_t n)
{
    return (uint16_t)(((uint32_t)kod * u_ref_mv + (1UL << (n - 1))) >> n);
}

/* Wartość jednego kroku (LSB) w mikrowoltach */
static inline uint32_t adc_lsb_uv(uint32_t u_ref_mv, uint8_t n)
{
    return (u_ref_mv * 1000UL) >> n;
}

/* Napięcie odniesienia wyliczone z pomiaru napięcia wzorcowego: U_ref = U_wz * 2^n / kod */
static inline uint16_t adc_odniesienie_mv(uint16_t kod_wzorca, uint16_t u_wz_mv, uint8_t n)
{
    if (kod_wzorca == 0) {
        return 0;                       /* pomiar nieudany: nie dzielimy przez zero */
    }
    return (uint16_t)(DZIEL_ZAOKR((uint32_t)u_wz_mv << n, (uint32_t)kod_wzorca));
}

/* Częstotliwość pozorna (alias) sygnału f przy próbkowaniu z częstotliwością f_s */
static inline uint32_t alias_hz(uint32_t f, uint32_t f_s)
{
    uint32_t r = f % f_s;               /* odległość od najbliższej wielokrotności f_s w dół */

    if (r > f_s / 2) {
        r = f_s - r;                    /* bliżej jest do wielokrotności w górę */
    }
    return r;
}

/* Stosunek sygnału do szumu kwantyzacji w setnych decybela: 6,02 n + 1,76 */
static inline uint16_t snr_setne_db(uint8_t n)
{
    return (uint16_t)(602U * n + 176U);
}

/* Czujnik temperatury STM32F103: T = (V25 - U) / nachylenie + 25, wynik w dziesiątych stopnia.
   V25 = 1430 mV, nachylenie 4,3 mV/°C (wartości typowe z noty) */
static inline int16_t stm32_temp_dziesiate(uint16_t u_mv)
{
    int32_t roznica = 1430L - (int32_t)u_mv;            /* w miliwoltach */

    return (int16_t)(roznica * 100L / 43L + 250L);
}

/* ---- nastawy zegara przetwornika ---- */

/* ATmega: najmniejszy wykładnik p (1..7), dla którego f_clk / 2^p <= f_maks */
static inline uint8_t avr_adps(uint32_t f_clk, uint32_t f_maks)
{
    uint8_t p = 1;

    while (p < 7 && (f_clk >> p) > f_maks) {
        p++;
    }
    return p;
}

/* PIC18: najmniejszy dzielnik 2, 4, ..., 64, dla którego T_AD = dzielnik / F_osc >= t_ad_ns */
static inline uint8_t pic_dzielnik_tad(uint32_t f_osc, uint32_t t_ad_ns)
{
    uint8_t d = 2;

    while (d < 64 && (uint32_t)d * 1000000UL < (f_osc / 1000UL) * t_ad_ns) {
        d = (uint8_t)(d << 1);
    }
    return d;
}

/* STM32F103: czasy próbkowania w połówkach okresu zegara ADC dla kodów SMP = 0..7 */
#define STM32_SMP_POLOWKI   { 3, 15, 27, 57, 83, 111, 143, 479 }

/* Czas próbkowania w nanosekundach dla danej liczby połówek okresu */
static inline uint32_t stm32_t_probk_ns(uint16_t polowki, uint32_t f_adc)
{
    return (uint32_t)polowki * 500000UL / (f_adc / 1000UL);
}

/* Największa rezystancja źródła (omy) dla błędu poniżej 1/4 LSB przy 12 bitach:
   R < t_s / (C_ADC * ln(2^14)) - R_ADC, gdzie C_ADC = 8 pF, R_ADC = 1 kΩ, ln(2^14) = 9,704.
   1 / (8 pF * 9,704) = 12,881 Ω/ns */
static inline int32_t stm32_r_maks_om(uint32_t t_s_ns)
{
    return (int32_t)(t_s_ns * 12881UL / 1000UL) - 1000L;
}

/* Czas ładowania kondensatora próbkującego do 1/2 LSB przy n bitach, w nanosekundach:
   t = R * C * ln(2^(n+1)); ln 2 = 0,6931. R w omach, C w dziesiątych pikofarada */
static inline uint32_t t_ladowania_ns(uint32_t r_om, uint16_t c_dziesiate_pf, uint8_t n)
{
    uint32_t rc_ps = r_om * c_dziesiate_pf / 10UL;      /* om * pF = pikosekunda */
    uint32_t x = rc_ps * (uint32_t)(n + 1U);            /* RC * (n + 1), w pikosekundach */

    return x / 1000UL * 6931UL / 10000UL;               /* dzielenie na raty: bez przepełnienia */
}

#endif
