/* Rozdział 36.9: 8-bitowy przetwornik CH552, wejście AIN0 (P1.1). Tylko kompilacja.
   Odniesieniem jest napięcie zasilania; wynik to jeden bajt. */
#include <stdint.h>
#include "ch552.h"

static volatile uint8_t wynik;

static void adc_init(void)
{
    P1_MOD_OC &= ~0x02;                 /* P1.1: wejście o wysokiej impedancji, bez podciągania */
    P1_DIR_PU &= ~0x02;
    ADC_CFG = bADC_EN | bADC_CLK;       /* włącz przetwornik; szybki zegar: 96 taktów na pomiar */
}

static uint8_t adc_czytaj(uint8_t kanal)
{
    uint16_t limit = 20000;

    ADC_CTRL = (uint8_t)(kanal & 0x03U);    /* wybór kanału; flagi wyzerowane */
    ADC_START = 1;                          /* sprzęt zeruje bit po zakończeniu pomiaru */
    while (ADC_START && --limit != 0) {
    }
    return ADC_DATA;
}

/* 8 bitów: kod * U_ref / 256, z zaokrągleniem; wynik w miliwoltach */
static uint16_t kod8_na_mv(uint8_t kod, uint16_t u_ref_mv)
{
    return (uint16_t)(((uint32_t)kod * u_ref_mv + 128UL) >> 8);
}

void main(void)
{
    adc_init();
    while (1) {
        wynik = (uint8_t)(kod8_na_mv(adc_czytaj(0), 3300) >> 4);
    }
}
