/* Rozdział 26: wzory na częstotliwość zegara i odczyt przyczyny resetu dla czterech rodzin.
   Funkcje dostają zawartość rejestrów jako argumenty, więc można je sprawdzić na komputerze PC.
   Każdy kompilator dostaje tylko funkcje swojej rodziny; komputer PC dostaje wszystkie. */
#ifndef ZEGAR_H
#define ZEGAR_H
#include <stdint.h>

#if defined(__SDCC)
#define ZEGAR_8051
#elif defined(__AVR__)
#define ZEGAR_AVR
#elif defined(__XC8)
#define ZEGAR_PIC
#elif defined(__arm__)
#define ZEGAR_STM32
#else
#define ZEGAR_8051
#define ZEGAR_AVR
#define ZEGAR_PIC
#define ZEGAR_STM32
#define ZEGAR_PC
#endif

/* Przyczyna resetu we wspólnym zapisie: jeden bit na przyczynę */
#define RESET_ZASILANIE     0x01U       /* włączenie zasilania (POR) */
#define RESET_SPADEK        0x02U       /* spadek napięcia zasilania (BOR, LVD) */
#define RESET_PIN           0x04U       /* pin resetu */
#define RESET_WATCHDOG      0x08U
#define RESET_PROGRAM       0x10U       /* reset wywołany przez program */
#define RESET_INNY          0x20U       /* przyczyna, której rejestr nie rozróżnia */

/* --- 8051: STC8H8K64U i CH552 ------------------------------------------------------------ */
#ifdef ZEGAR_8051

/* STC8H: zegar systemowy = zegar główny / CLKDIV; wartość 0 oznacza podział przez 1.
   Częstotliwości zegara głównego program nie odczyta: ustawia ją narzędzie wgrywające. */
static inline uint32_t stc8h_zegar_hz(uint32_t f_glowny, uint8_t clkdiv)
{
    return f_glowny / (clkdiv == 0 ? 1U : clkdiv);
}

/* STC8H: PCON bit 4 (POF) i bit 5 (LVDF), WDT_CONTR bit 7 (WDT_FLAG) */
static inline uint8_t stc8h_przyczyna(uint8_t pcon, uint8_t wdt_contr)
{
    uint8_t p = 0;

    if (pcon & 0x10U)      { p |= RESET_ZASILANIE; }   /* po włączeniu PCON = 30h: POF pierwsza */
    else if (pcon & 0x20U) { p |= RESET_SPADEK; }
    if (wdt_contr & 0x80U) { p |= RESET_WATCHDOG; }
    return p ? p : RESET_INNY;          /* pin i reset programowy nie zostawiają śladu */
}

/* CH552: f_sys = f_pll / dzielnik, f_pll = 4 * f_osc; pole MASK_SYS_CK_SEL to bity 2..0 */
static inline uint32_t ch552_zegar_hz(uint8_t clock_cfg, uint32_t f_kwarcu)
{
    static const uint16_t DZIELNIK[8] = { 512, 128, 32, 16, 8, 6, 4, 3 };
    uint32_t f_osc = (clock_cfg & 0x80U) ? 24000000UL : f_kwarcu;   /* bit 7: bOSC_EN_INT */

    return 4UL * f_osc / DZIELNIK[clock_cfg & 0x07U];
}

/* CH552: PCON bity 5..4 (bRST_FLAG1, bRST_FLAG0) to numer ostatniej przyczyny */
static inline uint8_t ch552_przyczyna(uint8_t pcon)
{
    switch ((pcon >> 4) & 0x03U) {
    case 0:  return RESET_PROGRAM;
    case 1:  return RESET_ZASILANIE;
    case 2:  return RESET_WATCHDOG;
    default: return RESET_PIN;
    }
}
#endif

/* --- ATmega328P --------------------------------------------------------------------------- */
#ifdef ZEGAR_AVR

/* Zegar systemowy = zegar źródła / 2^CLKPS; pole CLKPS to bity 3..0 rejestru CLKPR.
   Wartości 9..15 są zarezerwowane: funkcja zwraca wtedy zero. */
static inline uint32_t avr_zegar_hz(uint32_t f_zrodla, uint8_t clkpr)
{
    uint8_t clkps = clkpr & 0x0FU;

    return (clkps <= 8U) ? (f_zrodla >> clkps) : 0;
}

/* MCUSR: bit 0 PORF, bit 1 EXTRF, bit 2 BORF, bit 3 WDRF */
static inline uint8_t avr_przyczyna(uint8_t mcusr)
{
    uint8_t p = 0;

    if (mcusr & 0x01U) { p |= RESET_ZASILANIE; }
    if (mcusr & 0x02U) { p |= RESET_PIN; }
    if (mcusr & 0x04U) { p |= RESET_SPADEK; }
    if (mcusr & 0x08U) { p |= RESET_WATCHDOG; }
    return p ? p : RESET_INNY;
}
#endif

/* --- PIC18F45K22 -------------------------------------------------------------------------- */
#ifdef ZEGAR_PIC

/* Generator wewnętrzny wybrany bitami FOSC (INTIO67). Pole IRCF to bity 6..4 rejestru OSCCON,
   pole SCS bity 1..0, bit PLLEN to bit 6 rejestru OSCTUNE. Pętla PLL mnoży przez 4 tylko
   zegar podstawowy (SCS = 00) o częstotliwości od 4 MHz. */
static inline uint32_t pic_zegar_hz(uint8_t osccon, uint8_t osctune)
{
    static const uint32_t IRCF[8] = { 31250UL, 250000UL, 500000UL, 1000000UL,
                                      2000000UL, 4000000UL, 8000000UL, 16000000UL };
    uint32_t f = IRCF[(osccon >> 4) & 0x07U];

    if ((osccon & 0x03U) == 0 && (osctune & 0x40U) && f >= 4000000UL) {
        f *= 4U;
    }
    return f;
}

/* RCON: bity mają logikę odwróconą – zero oznacza, że zdarzenie wystąpiło.
   bit 0 BOR, bit 1 POR, bit 3 TO, bit 4 RI. Po włączeniu zasilania bit BOR też jest zerem,
   dlatego POR sprawdzamy pierwszy. */
static inline uint8_t pic_przyczyna(uint8_t rcon)
{
    if (!(rcon & 0x02U)) { return RESET_ZASILANIE; }
    if (!(rcon & 0x01U)) { return RESET_SPADEK; }
    if (!(rcon & 0x08U)) { return RESET_WATCHDOG; }
    if (!(rcon & 0x10U)) { return RESET_PROGRAM; }
    return RESET_PIN;                   /* żaden bit nie jest zerem: zostaje pin MCLR */
}
#endif

/* --- STM32 -------------------------------------------------------------------------------- */
#ifdef ZEGAR_STM32

typedef struct {
    uint32_t sysclk;        /* zegar systemowy */
    uint32_t hclk;          /* magistrala AHB, rdzeń, pamięć */
    uint32_t pclk1;         /* magistrala APB1 */
    uint32_t pclk2;         /* magistrala APB2 */
    uint32_t tim_apb1;      /* zegar timerów TIM2–TIM4 */
    uint32_t tim_apb2;      /* zegar timera TIM1 */
    uint32_t adc;           /* zegar przetwornika ADC */
} zegary_t;

#define F103_HSI    8000000UL

/* Wyjście pętli PLL w STM32F103 z pól rejestru RCC_CFGR:
   bit 16 PLLSRC, bit 17 PLLXTPRE, bity 21..18 PLLMUL (mnożnik = pole + 2, najwyżej 16) */
static inline uint32_t f103_pll_hz(uint32_t cfgr, uint32_t f_hse)
{
    uint32_t mnoznik = ((cfgr >> 18) & 0x0FU) + 2U;
    uint32_t f_we;

    if (mnoznik > 16U) {
        mnoznik = 16U;
    }
    if (cfgr & (1UL << 16)) {
        f_we = (cfgr & (1UL << 17)) ? f_hse / 2U : f_hse;
    } else {
        f_we = F103_HSI / 2U;
    }
    return f_we * mnoznik;
}

/* Całe drzewo zegarów STM32F103 z jednego rejestru RCC_CFGR.
   Pola: SWS bity 3..2, HPRE 7..4, PPRE1 10..8, PPRE2 13..11, ADCPRE 15..14. */
static inline void f103_zegary(uint32_t cfgr, uint32_t f_hse, zegary_t *z)
{
    static const uint8_t AHB_PRZESUNIECIE[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9 };
    static const uint8_t APB_PRZESUNIECIE[8] = { 0, 0, 0, 0, 1, 2, 3, 4 };
    uint8_t ppre1 = (uint8_t)((cfgr >> 8) & 0x07U);
    uint8_t ppre2 = (uint8_t)((cfgr >> 11) & 0x07U);

    switch ((cfgr >> 2) & 0x03U) {
    case 0:  z->sysclk = F103_HSI; break;
    case 1:  z->sysclk = f_hse; break;
    default: z->sysclk = f103_pll_hz(cfgr, f_hse); break;
    }
    z->hclk = z->sysclk >> AHB_PRZESUNIECIE[(cfgr >> 4) & 0x0FU];
    z->pclk1 = z->hclk >> APB_PRZESUNIECIE[ppre1];
    z->pclk2 = z->hclk >> APB_PRZESUNIECIE[ppre2];
    z->tim_apb1 = (ppre1 < 4U) ? z->pclk1 : 2U * z->pclk1;     /* preskaler inny niż 1: razy 2 */
    z->tim_apb2 = (ppre2 < 4U) ? z->pclk2 : 2U * z->pclk2;
    z->adc = z->pclk2 / (2U * (((cfgr >> 14) & 0x03U) + 1U));  /* podział przez 2, 4, 6 albo 8 */
}

/* RCC_CSR: bit 26 PINRSTF, 27 PORRSTF, 28 SFTRSTF, 29 IWDGRSTF, 30 WWDGRSTF, 31 LPWRRSTF */
static inline uint8_t stm32_przyczyna(uint32_t csr)
{
    uint8_t p = 0;

    if (csr & (1UL << 27)) { p |= RESET_ZASILANIE; }
    if (csr & (1UL << 26)) { p |= RESET_PIN; }
    if (csr & (3UL << 29)) { p |= RESET_WATCHDOG; }
    if (csr & (1UL << 28)) { p |= RESET_PROGRAM; }
    if (csr & (1UL << 31)) { p |= RESET_INNY; }
    return p ? p : RESET_INNY;
}

/* Zadanie odwrotne dla STM32F103: znajdź pola PLLSRC, PLLXTPRE i PLLMUL, które dają dokładnie
   żądaną częstotliwość. Zwraca gotowe bity rejestru RCC_CFGR albo 0xFFFFFFFF, gdy się nie da.
   Kwarc ma pierwszeństwo przed generatorem RC, bo jest dokładniejszy. */
static inline uint32_t f103_dobierz_pll(uint32_t f_hse, uint32_t f_cel)
{
    static const uint32_t ZRODLO[3] = { 1UL << 16, (1UL << 16) | (1UL << 17), 0 };
    uint8_t z, pole;

    for (z = 0; z < 3U; z++) {
        for (pole = 0; pole <= 14U; pole++) {
            uint32_t cfgr = ZRODLO[z] | ((uint32_t)pole << 18);

            if (f103_pll_hz(cfgr, f_hse) == f_cel) {
                return cfgr;
            }
        }
    }
    return 0xFFFFFFFFUL;
}

/* Pętla PLL w STM32F411: f_vco = f_we / M * N, f_sys = f_vco / P, f_usb = f_vco / Q */
typedef struct {
    uint16_t m, n, p, q;
    uint32_t f_vco, f_sys, f_usb;
} pll411_t;

/* Sprawdza ograniczenia z podręcznika RM0383 i wylicza częstotliwości. Zwraca 1, gdy nastawy
   są dozwolone i wszystkie dzielenia wychodzą bez reszty. */
static inline uint8_t f411_pll(uint32_t f_we, pll411_t *k)
{
    uint32_t f_we_vco;

    if (k->m < 2U || k->m > 63U || k->n < 50U || k->n > 432U || k->q < 2U || k->q > 15U) {
        return 0;
    }
    if (k->p != 2U && k->p != 4U && k->p != 6U && k->p != 8U) {
        return 0;
    }
    if (f_we % k->m != 0) {
        return 0;
    }
    f_we_vco = f_we / k->m;
    if (f_we_vco < 1000000UL || f_we_vco > 2000000UL) {     /* wejście VCO: 1–2 MHz */
        return 0;
    }
    k->f_vco = f_we_vco * k->n;
    if (k->f_vco < 100000000UL || k->f_vco > 432000000UL) { /* wyjście VCO: 100–432 MHz */
        return 0;
    }
    if (k->f_vco % k->p != 0 || k->f_vco % k->q != 0) {
        return 0;
    }
    k->f_sys = k->f_vco / k->p;
    k->f_usb = k->f_vco / k->q;
    return (uint8_t)(k->f_sys <= 100000000UL);
}

/* Zadanie odwrotne dla STM32F411: przegląd wszystkich nastaw. Gdy z_usb jest różne od zera,
   wymagane jest dokładnie 48 MHz dla USB. Zwraca liczbę znalezionych rozwiązań, a w *k
   zostawia pierwsze, czyli to o największej częstotliwości na wejściu VCO. */
static inline uint16_t f411_dobierz(uint32_t f_we, uint32_t f_cel, uint8_t z_usb, pll411_t *k)
{
    pll411_t proba;
    uint16_t ile = 0;

    for (proba.m = 2; proba.m <= 63U; proba.m++) {
        for (proba.n = 50; proba.n <= 432U; proba.n++) {
            for (proba.p = 2; proba.p <= 8U; proba.p += 2U) {
                for (proba.q = 2; proba.q <= 15U; proba.q++) {
                    if (!f411_pll(f_we, &proba) || proba.f_sys != f_cel) {
                        continue;
                    }
                    if (z_usb ? (proba.f_usb != 48000000UL) : (proba.q != 4U)) {
                        continue;       /* bez USB dzielnik Q jest obojętny: liczymy raz */
                    }
                    if (ile++ == 0) {
                        *k = proba;
                    }
                }
            }
        }
    }
    return ile;
}
#endif

/* --- Rachunek dokładności (tylko komputer PC) -------------------------------------------- */
#ifdef ZEGAR_PC

/* Odchyłka w ppm: (f_rzeczywista - f_nominalna) / f_nominalna * 10^6, zaokrąglona do całości */
static inline int32_t odchylka_ppm(uint32_t f_rzeczywista, uint32_t f_nominalna)
{
    int64_t licznik = ((int64_t)f_rzeczywista - (int64_t)f_nominalna) * 1000000LL;
    int64_t pol = (int64_t)(f_nominalna / 2U);

    return (int32_t)((licznik >= 0 ? licznik + pol : licznik - pol) / (int64_t)f_nominalna);
}

/* Doba ma 86 400 s, więc 1 ppm to 86,4 ms na dobę */
static inline uint32_t ppm_na_ms_na_dobe(uint32_t ppm)
{
    return (uint32_t)(((uint64_t)ppm * 864U + 5U) / 10U);
}
#endif

#endif
