/* Rozdział 35.4: nastawy zegara I2C w czterech rodzinach i dobór rezystorów podciągających.
   Częstotliwość SCL jest ograniczeniem z góry, więc dzielniki zaokrąglamy w górę. */
#ifndef NASTAWY_I2C_H
#define NASTAWY_I2C_H
#include <stdint.h>

#define DZIEL_W_GORE(a, b)      (((a) + (b) - 1UL) / (b))

/* ATmega: f_SCL = f_clk / (16 + 2 * TWBR), preskaler 1 */
#define TWBR_Z(f_clk, f_scl)        ((DZIEL_W_GORE((f_clk), (f_scl)) - 16UL + 1UL) / 2UL)
#define TWBR_F_SCL(f_clk, twbr)     ((f_clk) / (16UL + 2UL * (twbr)))

/* PIC18: f_SCL = F_osc / (4 * (SSPxADD + 1)) */
#define SSPADD_Z(f_osc, f_scl)      (DZIEL_W_GORE((f_osc), 4UL * (f_scl)) - 1UL)
#define SSPADD_F_SCL(f_osc, add)    ((f_osc) / (4UL * ((add) + 1UL)))

/* STC8H: f_SCL = f_clk / 2 / (2 * MSSPEED + 4) */
#define MSSPEED_Z(f_clk, f_scl)     ((DZIEL_W_GORE((f_clk), 2UL * (f_scl)) - 4UL + 1UL) / 2UL)
#define MSSPEED_F_SCL(f_clk, ms)    ((f_clk) / 2UL / (2UL * (ms) + 4UL))

/* STM32F103, tryb standardowy: T_high = T_low = CCR * T_PCLK1, czyli f_SCL = f_PCLK1 / (2 * CCR) */
#define CCR_STD_Z(f_pclk, f_scl)    DZIEL_W_GORE((f_pclk), 2UL * (f_scl))
/* tryb szybki, DUTY = 0: T_high = CCR * T, T_low = 2 * CCR * T; f_SCL = f_PCLK1 / (3 * CCR) */
#define CCR_FAST_Z(f_pclk, f_scl)   DZIEL_W_GORE((f_pclk), 3UL * (f_scl))
/* TRISE = największy dozwolony czas narastania w okresach PCLK1, plus 1 */
#define TRISE_Z(f_pclk_mhz, t_r_ns) ((f_pclk_mhz) * (t_r_ns) / 1000UL + 1UL)

/* Najmniejszy rezystor podciągający [om]: układ musi umieć ściągnąć linię do 0,4 V prądem 3 mA */
static inline uint16_t r_min_om(uint16_t u_zas_mv)
{
    return (uint16_t)DZIEL_W_GORE((uint32_t)(u_zas_mv - 400U), 3UL);
}

/* Największy rezystor [om]: czas narastania od 30% do 70% napięcia to 0,8473 * R * C */
static inline uint32_t r_max_om(uint16_t t_r_ns, uint16_t c_pf)
{
    return (uint32_t)t_r_ns * 1000000UL / (847UL * c_pf);
}

/* Temperatura z dwóch bajtów czujnika LM75 w połówkach stopnia.
   Wynik ma 9 bitów w kodzie U2, dosunięte do lewej; 7 najmłodszych bitów jest nieustalonych. */
static inline int16_t lm75_polowki(uint8_t starszy, uint8_t mlodszy)
{
    int16_t surowa = (int16_t)((((uint16_t)starszy << 8) | mlodszy) & 0xFF80U);

    return (int16_t)(surowa / 128);     /* dzielenie zamiast >> 7: znak zachowany na pewno */
}

#endif
