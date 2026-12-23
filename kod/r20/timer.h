/* Rozdział 20: opisy rejestrów czterech timerów przepisane z dokumentacji na stałe w C
   oraz wzory na częstotliwość przerwań odczytane ze schematów blokowych.
   Funkcje dostają zawartość rejestrów jako argumenty, więc można je testować na komputerze PC. */
#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>
#include "pamiec.h"
#include "zalozenia.h"

/* --- ATmega328P, Timer 0: rejestr TCCR0B (adres 0x45), wartość po resecie 0x00 ----------- */
#define TCCR0B_CS0_Pos      0U                  /* bity 2..0: wybór zegara i preskalera */
#define TCCR0B_CS0_Msk      (0x07U << TCCR0B_CS0_Pos)
#define TCCR0B_WGM02_Pos    3U                  /* bit 3: najstarszy bit trybu pracy */
#define TCCR0B_WGM02_Msk    (0x01U << TCCR0B_WGM02_Pos)
#define TCCR0B_FOC0B_Msk    0x40U               /* bit 6: tylko do zapisu */
#define TCCR0B_FOC0A_Msk    0x80U               /* bit 7: tylko do zapisu */
                                                /* bity 5..4: zarezerwowane, zapisywać zera */

/* --- PIC18F45K22, Timer 2: rejestr T2CON (adres 0xFBA), wartość po resecie -000 0000 ----- */
#define T2CON_T2CKPS_Pos    0U                  /* bity 1..0: preskaler */
#define T2CON_T2CKPS_Msk    (0x03U << T2CON_T2CKPS_Pos)
#define T2CON_TMR2ON_Pos    2U                  /* bit 2: włączenie timera */
#define T2CON_TMR2ON_Msk    (0x01U << T2CON_TMR2ON_Pos)
#define T2CON_T2OUTPS_Pos   3U                  /* bity 6..3: postskaler, podział przez pole + 1 */
#define T2CON_T2OUTPS_Msk   (0x0FU << T2CON_T2OUTPS_Pos)
                                                /* bit 7: niezaimplementowany, odczyt daje 0 */

/* --- Cortex-M3, SysTick: rejestr CTRL (adres 0xE000E010), wartość po resecie 0 ----------- */
#define SYST_ENABLE_Msk     0x00000001UL        /* bit 0: włączenie licznika */
#define SYST_TICKINT_Msk    0x00000002UL        /* bit 1: zezwolenie na przerwanie */
#define SYST_CLKSOURCE_Msk  0x00000004UL        /* bit 2: 1 – zegar rdzenia, 0 – zegar / 8 */
#define SYST_COUNTFLAG_Msk  0x00010000UL        /* bit 16: tylko do odczytu, kasowany odczytem */

/* --- STC8H8K64U, Timer 0: rejestr AUXR (adres 0x8E), wartość po resecie 0x01 ------------- */
#define AUXR_T0x12_Msk      0x80U               /* bit 7: 1 – zegar systemowy, 0 – zegar / 12 */
#define AUXR_T1x12_Msk      0x40U               /* bit 6: to samo dla Timera 1 */

ZALOZENIE((TCCR0B_CS0_Msk & TCCR0B_WGM02_Msk) == 0, pola_tccr0b_rozlaczne);
ZALOZENIE((T2CON_T2CKPS_Msk | T2CON_TMR2ON_Msk | T2CON_T2OUTPS_Msk) == 0x7FU, pola_t2con_pelne);

/* Timer 2: f = (f_osc / 4) / (preskaler * (PR2 + 1) * postskaler) */
static inline uint32_t pic_t2_hz(uint32_t f_osc, uint8_t t2con, uint8_t pr2)
{
    uint8_t pole = (uint8_t)((t2con & T2CON_T2CKPS_Msk) >> T2CON_T2CKPS_Pos);
    uint8_t preskaler = (pole == 0) ? 1U : (pole == 1) ? 4U : 16U;      /* 1x oznacza 16 */
    uint8_t postskaler = (uint8_t)(((t2con & T2CON_T2OUTPS_Msk) >> T2CON_T2OUTPS_Pos) + 1U);

    if ((t2con & T2CON_TMR2ON_Msk) == 0) {
        return 0;
    }
    return (f_osc / 4UL) / ((uint32_t)preskaler * ((uint32_t)pr2 + 1UL) * postskaler);
}

#ifndef __XC8      /* XC8 ostrzega o każdej nieużytej funkcji, więc dostaje tylko swoją */

/* Preskaler Timera 0 w ATmega328P: tabela z opisu pola CS0. Zero oznacza timer zatrzymany,
   wartości 6 i 7 wybierają zegar zewnętrzny (tu także zero). */
static const W_FLASH uint16_t PRESKALER_T0[8] = { 0, 1, 8, 64, 256, 1024, 0, 0 };

/* Tryb CTC: f = f_clk / (N * (OCR0A + 1)) */
static inline uint32_t avr_t0_hz(uint32_t f_clk, uint8_t tccr0b, uint8_t ocr0a)
{
    uint16_t n = PRESKALER_T0[(tccr0b & TCCR0B_CS0_Msk) >> TCCR0B_CS0_Pos];
    if (n == 0) {
        return 0;
    }
    return f_clk / ((uint32_t)n * ((uint32_t)ocr0a + 1UL));
}

/* SysTick: f = f_zegara / (LOAD + 1) */
static inline uint32_t systick_hz(uint32_t f_clk, uint32_t ctrl, uint32_t load)
{
    if ((ctrl & SYST_ENABLE_Msk) == 0) {
        return 0;
    }
    if ((ctrl & SYST_CLKSOURCE_Msk) == 0) {
        f_clk /= 8UL;
    }
    return f_clk / (load + 1UL);
}

/* Timer 0 w trybie 0 (16 bitów z przeładowaniem): f = f_zegara / (65536 - nastawa) */
static inline uint32_t stc_t0_hz(uint32_t f_sys, uint8_t auxr, uint16_t nastawa)
{
    if ((auxr & AUXR_T0x12_Msk) == 0) {
        f_sys /= 12UL;
    }
    return f_sys / (65536UL - nastawa);
}

#endif

#endif
