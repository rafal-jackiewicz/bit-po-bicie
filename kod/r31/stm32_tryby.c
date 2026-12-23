/* Rozdział 31.11: dwa tryby, w których timer STM32 wykonuje cały pomiar sprzętowo.
     pomiar sygnału PWM – TIM4, sygnał na PB6: CCR1 dostaje okres, CCR2 czas stanu wysokiego,
     enkoder            – TIM3, sygnały A i B na PA6 i PA7: licznik CNT śledzi położenie.
   Tylko do kompilacji i na płytkę: Renode nie modeluje tych trybów. */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "pomiar.h"

static void pwm_wejscie_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;         /* PB6 po resecie jest wejściem pływającym */
    TIM4->PSC = 4 - 1;                          /* 2 MHz */
    TIM4->ARR = 0xFFFF;
    TIM4->CCMR1 = (1UL << TIM_CCMR1_CC1S_Pos)   /* CC1S = 01: kanał 1 patrzy na pin kanału 1 */
                | (2UL << TIM_CCMR1_CC2S_Pos);  /* CC2S = 10: kanał 2 patrzy na ten sam pin */
    TIM4->CCER = TIM_CCER_CC1E                  /* kanał 1: zbocze narastające */
               | TIM_CCER_CC2E | TIM_CCER_CC2P; /* kanał 2: zbocze opadające */
    TIM4->SMCR = (5UL << TIM_SMCR_TS_Pos)       /* TS = 101: wyzwalaniem jest zbocze kanału 1 */
               | (4UL << TIM_SMCR_SMS_Pos);     /* SMS = 100: wyzwolenie zeruje licznik */
    TIM4->CR1 = TIM_CR1_CEN;
}

static void enkoder_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    GPIOA->CRL = (GPIOA->CRL & ~0xFF000000UL) | 0x88000000UL;   /* PA6, PA7: wejścia */
    GPIOA->ODR |= 0xC0;                                         /* z podciąganiem */
    TIM3->ARR = 0xFFFF;
    TIM3->CCMR1 = (1UL << TIM_CCMR1_CC1S_Pos) | (1UL << TIM_CCMR1_CC2S_Pos)    /* dwa wejścia */
                | (3UL << TIM_CCMR1_IC1F_Pos) | (3UL << TIM_CCMR1_IC2F_Pos);   /* z filtrem */
    TIM3->SMCR = 3UL << TIM_SMCR_SMS_Pos;       /* SMS = 011: licz wszystkie zbocza A i B */
    TIM3->CR1 = TIM_CR1_CEN;
}

int main(void)
{
    start_init();                       /* uwaga: PA6 i PA7 to także dwie diody zestawu */
    pwm_wejscie_init();
    enkoder_init();
    while (1) {
        uint16_t okres = (uint16_t)(TIM4->CCR1 + 1U);   /* licznik zerowany: stany 0..okres-1 */
        uint16_t wysoki = (uint16_t)TIM4->CCR2;
        int16_t polozenie = (int16_t)TIM3->CNT;         /* różnica modulo: ze znakiem (-> 16.5) */

        pokaz_bajt((uint8_t)(wypelnienie_promile(wysoki, okres) / 4U));
        (void)polozenie;
    }
}
