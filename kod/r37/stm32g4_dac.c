/* Rozdział 37.10: 12-bitowy DAC w STM32G431 wyzwalany timerem TIM6 – sinus z tablicy.
   Chwilę zmiany napięcia wyznacza sprzęt (zdarzenie TRGO timera), a nie obsługa przerwania.
   Tylko kompilacja; plik sam definiuje potrzebne rejestry i nie jest przeznaczony dla Blue Pill. */
#include <stdint.h>
#include "dac_rachunki.h"
#include "sinus_tab.h"

#define REJ(adres)      (*(volatile uint32_t *)(adres))
#define RCC_AHB2ENR     REJ(0x4002104CUL)       /* bit 16: DAC1EN */
#define RCC_APB1ENR1    REJ(0x40021058UL)       /* bit 4: TIM6EN */
#define TIM6_CR1        REJ(0x40001000UL)
#define TIM6_CR2        REJ(0x40001004UL)       /* bity 6..4 (MMS): 010 – TRGO przy przepełnieniu */
#define TIM6_DIER       REJ(0x4000100CUL)
#define TIM6_SR         REJ(0x40001010UL)
#define TIM6_PSC        REJ(0x40001028UL)
#define TIM6_ARR        REJ(0x4000102CUL)
#define DAC1_CR         REJ(0x50000800UL)       /* bit 0: EN1; bit 1: TEN1; bity 5..2: TSEL1 */
#define DAC1_DHR12R1    REJ(0x50000808UL)       /* dane 12-bitowe, dosunięte do prawej */

#define F_ZEGARA        16000000UL
#define F_PROBEK        50000UL
#define F_SYGNALU       1000UL

static uint16_t faza;
static const uint16_t krok = DDS_KROK(F_SYGNALU, F_PROBEK);

void dac_init(void)
{
    RCC_AHB2ENR |= 1UL << 16;
    RCC_APB1ENR1 |= 1UL << 4;
    TIM6_PSC = 0;
    TIM6_ARR = F_ZEGARA / F_PROBEK - 1UL;       /* 320 zliczeń: 50 kHz */
    TIM6_CR2 = 2UL << 4;                        /* MMS = 010: zdarzenie TRGO przy przepełnieniu */
    TIM6_DIER = 1UL;                            /* UIE */
    DAC1_CR = (7UL << 2) | (1UL << 1) | 1UL;    /* TSEL1 = 7: TIM6_TRGO; TEN1; EN1 */
    TIM6_CR1 = 1UL;                             /* CEN */
}

/* Przerwanie tego samego przepełnienia: przygotuj próbkę na następne wyzwolenie */
void TIM6_DAC_IRQHandler(void)
{
    TIM6_SR = 0;
    faza = (uint16_t)(faza + krok);
    DAC1_DHR12R1 = (uint32_t)SINUS[faza >> 8] << 4;     /* 8 bitów tablicy na 12 bitów DAC */
}

int main(void)
{
    dac_init();
    while (1) {
    }
}
