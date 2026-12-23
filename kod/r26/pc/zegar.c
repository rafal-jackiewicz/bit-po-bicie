/* Rozdział 26: sprawdzenie wzorów z zegar.h na komputerze PC i tabele do rozdziału. */
#include <assert.h>
#include <stdio.h>
#include "../zegar.h"

static void dokladnosc(void)
{
    static const struct { const char *nazwa; uint32_t ppm; } ZRODLO[] = {
        { "kwarc 20 ppm", 20 },                 { "kwarc 50 ppm", 50 },
        { "rezonator ceramiczny 0,5%", 5000 },  { "generator RC 1%", 10000 },
        { "generator RC 2%", 20000 },           { "generator RC 10%", 100000 },
    };
    unsigned i;

    assert(odchylka_ppm(16000320UL, 16000000UL) == 20);
    assert(odchylka_ppm(15840000UL, 16000000UL) == -10000);
    assert(odchylka_ppm(32769UL, 32768UL) == 31);           /* 30,5 po zaokrągleniu */
    assert(ppm_na_ms_na_dobe(1) == 86);
    assert(ppm_na_ms_na_dobe(20) == 1728);
    printf("odchylka na dobe\n");
    for (i = 0; i < sizeof ZRODLO / sizeof ZRODLO[0]; i++) {
        uint32_t ms = ppm_na_ms_na_dobe(ZRODLO[i].ppm);

        printf("  %-28s %7lu ppm  %8lu.%01lu s\n", ZRODLO[i].nazwa, (unsigned long)ZRODLO[i].ppm,
               (unsigned long)(ms / 1000U), (unsigned long)(ms % 1000U / 100U));
    }
}

static void osiem_bitow(void)
{
    assert(stc8h_zegar_hz(24000000UL, 0) == 24000000UL);
    assert(stc8h_zegar_hz(24000000UL, 1) == 24000000UL);
    assert(stc8h_zegar_hz(24000000UL, 2) == 12000000UL);
    assert(stc8h_zegar_hz(22118400UL, 2) == 11059200UL);
    assert(stc8h_zegar_hz(24000000UL, 8) == 3000000UL);
    assert(stc8h_przyczyna(0x10, 0x00) == RESET_ZASILANIE);
    assert(stc8h_przyczyna(0x30, 0x00) == RESET_ZASILANIE);
    assert(stc8h_przyczyna(0x00, 0x80) == RESET_WATCHDOG);
    assert(stc8h_przyczyna(0x00, 0x00) == RESET_INNY);

    assert(ch552_zegar_hz(0x83, 0) == 6000000UL);            /* stan po resecie */
    assert(ch552_zegar_hz(0x84, 0) == 12000000UL);
    assert(ch552_zegar_hz(0x85, 0) == 16000000UL);
    assert(ch552_zegar_hz(0x86, 0) == 24000000UL);
    assert(ch552_zegar_hz(0x80, 0) == 187500UL);
    assert(ch552_zegar_hz(0x44, 12000000UL) == 6000000UL);   /* kwarc 12 MHz: Fxt / 2 */
    assert(ch552_przyczyna(0x10) == RESET_ZASILANIE);
    assert(ch552_przyczyna(0x30) == RESET_PIN);

    assert(avr_zegar_hz(16000000UL, 0x00) == 16000000UL);
    assert(avr_zegar_hz(8000000UL, 0x03) == 1000000UL);      /* fabryczny CKDIV8 */
    assert(avr_zegar_hz(16000000UL, 0x08) == 62500UL);
    assert(avr_zegar_hz(16000000UL, 0x09) == 0);
    assert(avr_przyczyna(0x01) == RESET_ZASILANIE);
    assert(avr_przyczyna(0x05) == (RESET_ZASILANIE | RESET_SPADEK));
    assert(avr_przyczyna(0x08) == RESET_WATCHDOG);

    assert(pic_zegar_hz(0x30, 0x00) == 1000000UL);           /* stan po resecie */
    assert(pic_zegar_hz(0x70, 0x00) == 16000000UL);
    assert(pic_zegar_hz(0x70, 0x40) == 64000000UL);
    assert(pic_zegar_hz(0x60, 0x40) == 32000000UL);
    assert(pic_zegar_hz(0x40, 0x40) == 2000000UL);           /* 2 MHz to za mało dla PLL */
    assert(pic_zegar_hz(0x72, 0x40) == 16000000UL);          /* SCS = 1x omija PLL */
    assert(pic_przyczyna(0x1C) == RESET_ZASILANIE);          /* POR = 0, BOR = 0 */
    assert(pic_przyczyna(0x1E) == RESET_SPADEK);
    assert(pic_przyczyna(0x17) == RESET_WATCHDOG);
    assert(pic_przyczyna(0x0F) == RESET_PROGRAM);
    assert(pic_przyczyna(0x1F) == RESET_PIN);
}

static void wypisz_f103(const char *opis, uint32_t cfgr)
{
    zegary_t z;

    f103_zegary(cfgr, 8000000UL, &z);
    printf("  %-22s CFGR=0x%08lX  SYSCLK %8lu  HCLK %8lu  PCLK1 %8lu  PCLK2 %8lu  TIM2-4 %8lu"
           "  TIM1 %8lu  ADC %8lu\n", opis, (unsigned long)cfgr, (unsigned long)z.sysclk,
           (unsigned long)z.hclk, (unsigned long)z.pclk1, (unsigned long)z.pclk2,
           (unsigned long)z.tim_apb1, (unsigned long)z.tim_apb2, (unsigned long)z.adc);
}

static void stm32f103(void)
{
    static const uint32_t CEL[] = { 72000000UL, 64000000UL, 56000000UL, 48000000UL, 36000000UL,
                                    24000000UL, 20000000UL, 50000000UL };
    zegary_t z;
    unsigned i, ile = 0;
    uint32_t f;

    f103_zegary(0x00000000UL, 8000000UL, &z);                /* stan po resecie: HSI */
    assert(z.sysclk == 8000000UL && z.pclk1 == 8000000UL && z.tim_apb1 == 8000000UL);
    f103_zegary(0x001D8402UL | (2UL << 2), 8000000UL, &z);   /* HSE * 9, APB1 / 2, ADC / 6 */
    assert(z.sysclk == 72000000UL && z.hclk == 72000000UL);
    assert(z.pclk1 == 36000000UL && z.tim_apb1 == 72000000UL);
    assert(z.pclk2 == 72000000UL && z.tim_apb2 == 72000000UL && z.adc == 12000000UL);
    assert(f103_pll_hz(0x003C0000UL, 8000000UL) == 64000000UL);  /* HSI / 2 * 16 */
    assert(f103_pll_hz(0x00380000UL, 8000000UL) == 64000000UL);  /* pole 14 też znaczy 16 */
    assert(stm32_przyczyna(0x0C000000UL) == (RESET_ZASILANIE | RESET_PIN));
    assert(stm32_przyczyna(0x14000000UL) == (RESET_PROGRAM | RESET_PIN));
    assert(stm32_przyczyna(0x24000000UL) == (RESET_WATCHDOG | RESET_PIN));

    printf("STM32F103, kwarc 8 MHz: drzewo zegarow\n");
    wypisz_f103("po resecie (HSI)", 0x00000000UL);
    wypisz_f103("HSE x 9, APB1 / 2", 0x001D8402UL | (2UL << 2));
    wypisz_f103("HSI / 2 x 12", 0x00284402UL | (2UL << 2));

    printf("STM32F103, kwarc 8 MHz: dobor petli PLL\n");
    for (i = 0; i < sizeof CEL / sizeof CEL[0]; i++) {
        uint32_t cfgr = f103_dobierz_pll(8000000UL, CEL[i]);

        if (cfgr == 0xFFFFFFFFUL) {
            printf("  %8lu Hz: brak nastaw\n", (unsigned long)CEL[i]);
        } else {
            printf("  %8lu Hz: zrodlo %s, mnoznik %lu\n", (unsigned long)CEL[i],
                   !(cfgr & (1UL << 16)) ? "HSI/2" : (cfgr & (1UL << 17)) ? "HSE/2" : "HSE",
                   (unsigned long)(((cfgr >> 18) & 0x0FU) + 2U));
        }
    }
    for (f = 1000000UL; f <= 72000000UL; f += 1000000UL) {   /* ile częstotliwości co 1 MHz? */
        if (f103_dobierz_pll(8000000UL, f) != 0xFFFFFFFFUL) {
            ile++;
        }
    }
    printf("  osiagalne wielokrotnosci 1 MHz do 72 MHz: %u z 72\n", ile);
}

static void wypisz_f411(uint32_t f_we, uint32_t f_cel, uint8_t z_usb)
{
    pll411_t k;
    uint16_t ile = f411_dobierz(f_we, f_cel, z_usb, &k);

    printf("  kwarc %2lu MHz, cel %3lu MHz, USB %s: ", (unsigned long)(f_we / 1000000UL),
           (unsigned long)(f_cel / 1000000UL), z_usb ? "tak" : "nie");
    if (ile == 0) {
        printf("brak nastaw\n");
    } else {
        printf("rozwiazan %u, pierwsze M=%u N=%u P=%u Q=%u, VCO %lu MHz\n", ile,
               k.m, k.n, k.p, k.q, (unsigned long)(k.f_vco / 1000000UL));
    }
}

static void stm32f411(void)
{
    pll411_t k = { 25, 192, 2, 4, 0, 0, 0 };
    pll411_t zly = { 25, 400, 2, 4, 0, 0, 0 };

    assert(f411_pll(25000000UL, &k) && k.f_vco == 192000000UL);
    assert(k.f_sys == 96000000UL && k.f_usb == 48000000UL);
    assert(!f411_pll(25000000UL, &zly));                     /* 200 MHz to za dużo dla rdzenia */
    zly.m = 50;                                              /* wejście VCO 0,5 MHz */
    assert(!f411_pll(25000000UL, &zly));

    printf("STM32F411: dobor petli PLL\n");
    wypisz_f411(25000000UL, 100000000UL, 0);
    wypisz_f411(25000000UL, 100000000UL, 1);
    wypisz_f411(25000000UL, 96000000UL, 1);
    wypisz_f411(25000000UL, 84000000UL, 1);
    wypisz_f411(16000000UL, 96000000UL, 1);
    wypisz_f411(8000000UL, 96000000UL, 1);
    wypisz_f411(8000000UL, 72000000UL, 1);
}

int main(void)
{
    dokladnosc();
    osiem_bitow();
    stm32f103();
    stm32f411();
    printf("zegar.h: wszystkie sprawdzenia przeszly\n");
    return 0;
}
