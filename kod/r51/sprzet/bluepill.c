/* Rozdział 51.5: warstwa sprzętowa miernika – Blue Pill (STM32F103C8T6), zegar 8 MHz.
     sygnał:    PA8 (TIM1_CH1) i PB6 (TIM4_CH1), połączone
     TIM1:      licznik zboczy – zegarem jest zbocze narastające na wejściu TI1
                (tryb zegara zewnętrznego 1)
     TIM4:      licznik czasu 8 MHz / 4 = 2 MHz; kanał 1 przechwytuje zbocza narastające
     SysTick:   przerwanie 1 ms (plik tyk.c zestawu)
     segmenty:  PA0–PA7 (linijka diod zestawu);  cyfry: PB12–PB15
     diody:     PB10 (kHz), PB11 (MHz) */
#include "stm32f103xb.h"
#include "sprzet.h"
#include "tyk.h"

void sprzet_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_TIM1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    /* PB10–PB15: pole 0010 (wyjście 2 MHz, przeciwsobne); PA8 i PB6 zostają wejściami
       pływającymi, jak po resecie */
    GPIOB->CRH = (GPIOB->CRH & 0x000000FFUL) | 0x22222200UL;
    GPIOB->BRR = 0xFC00;

    TIM1->CCMR1 = (1UL << TIM_CCMR1_CC1S_Pos);          /* CC1S = 01: kanał 1 wejściem z TI1 */
    TIM1->SMCR = (5UL << TIM_SMCR_TS_Pos)               /* TS = 101: wyzwalaniem jest TI1FP1 */
               | (7UL << TIM_SMCR_SMS_Pos);             /* SMS = 111: licz zbocza wyzwalania */
    TIM1->ARR = 0xFFFF;                 /* licznik biegnie przez cały zakres */
    TIM1->CR1 = TIM_CR1_CEN;

    TIM4->PSC = 4 - 1;                  /* 8 MHz / 4 = 2 MHz */
    TIM4->ARR = 0xFFFF;
    TIM4->CCMR1 = (1UL << TIM_CCMR1_CC1S_Pos);          /* CC1S = 01: kanał 1 wejściem z TI1 */
    TIM4->CCER = TIM_CCER_CC1E;         /* CC1P = 0: zbocze narastające */
    TIM4->EGR = TIM_EGR_UG;             /* przepisz preskaler do rejestru roboczego (-> 30.10) */
    TIM4->SR = 0;
    NVIC_EnableIRQ(TIM4_IRQn);
    TIM4->CR1 = TIM_CR1_CEN;

    tyk_init();                         /* SysTick: przerwanie 1 ms */
}

void TIM4_IRQHandler(void)              /* zbocze sygnału */
{
    if (TIM4->SR & TIM_SR_CC1IF) {
        miernik_zbocze((uint16_t)TIM4->CCR1);   /* odczyt CCR1 kasuje flagę CC1IF */
    }
}

uint16_t sprzet_licznik_zboczy(void)
{
    return (uint16_t)TIM1->CNT;
}

uint16_t sprzet_licznik_czasu(void)
{
    return (uint16_t)TIM4->CNT;
}

void sprzet_przechwyt(uint8_t wlacz)
{
    if (wlacz) {
        TIM4->SR = ~TIM_SR_CC1IF;       /* stare zgłoszenie: flagę kasuje zapis zera */
        TIM4->DIER |= TIM_DIER_CC1IE;
    } else {
        TIM4->DIER &= ~TIM_DIER_CC1IE;
    }
}

void sprzet_segmenty(uint8_t kod)
{
    GPIOA->BSRR = 0x00FF0000UL | kod;   /* jeden zapis: zeruj osiem bitów i ustaw wybrane */
}

void sprzet_cyfra(uint8_t maska)
{
    GPIOB->BSRR = 0xF0000000UL | ((uint32_t)(maska & 0x0FU) << 12);
}

void sprzet_przedrostek(uint8_t p)
{
    uint32_t diody = 0;

    if (p == 1U) {
        diody = 1UL << 10;              /* PB10: kHz */
    } else if (p >= 2U) {
        diody = 1UL << 11;              /* PB11: MHz */
    }
    GPIOB->BSRR = 0x0C000000UL | diody;
}
