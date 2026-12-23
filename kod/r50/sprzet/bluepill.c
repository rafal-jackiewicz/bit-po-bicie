/* Rozdział 50.3: warstwa sprzętowa termostatu – Blue Pill (STM32F103C8T6).
     czujnik:  PB0 (ADC1, kanał 8), przetwornik 12-bitowy, odniesienie = VDDA 3,3 V
     grzałka:  PB6 (TIM4_CH1): 8 MHz / 8 / 1000 = 1 kHz
   Piny PA0-PA7 zajmuje linijka diod zestawu, licznik SysTick – przerwanie 1 ms. */
#include "stm32f1xx.h"
#include "sprzet.h"
#include "przeliczenia.h"
#include "adc.h"                        /* rozdział 36.12: adc_init, adc_czytaj */

#define PWM_OKRES   1000U

void sprzet_init(void)
{
    adc_init();                         /* włącza też zegar portu B */
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    TIM4->PSC = 8 - 1;                          /* 8 MHz / 8 = 1 MHz */
    TIM4->ARR = PWM_OKRES - 1U;                 /* okres 1000 zliczeń: 1 kHz */
    TIM4->CCR1 = 0;                             /* wypełnienie 0: grzałka wyłączona */
    TIM4->CCMR1 = (6UL << TIM_CCMR1_OC1M_Pos)   /* OC1M = 110: PWM w trybie 1 */
                | TIM_CCMR1_OC1PE;              /* nastawa buforowana */
    TIM4->CCER = TIM_CCER_CC1E;                 /* podłącz kanał 1 do pinu */
    TIM4->EGR = TIM_EGR_UG;                     /* przepisz PSC i ARR do rejestrów roboczych */
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    /* PB6: wyjście funkcji alternatywnej, 2 MHz – na końcu, gdy timer daje już stan niski */
    GPIOB->CRL = (GPIOB->CRL & ~(0xFUL << 24)) | (0xAUL << 24);
}

uint16_t sprzet_adc_q15(void)
{
    uint16_t kod = adc_czytaj(ADC_KANAL_WEJSCIE);

    return (kod == ADC_BLAD) ? SPRZET_ADC_BLAD : adc_na_q15(kod, ADC_BITY);
}

void sprzet_grzalka_q15(uint16_t moc)
{
    TIM4->CCR1 = q15_na_nastawe(moc, PWM_OKRES);
}
