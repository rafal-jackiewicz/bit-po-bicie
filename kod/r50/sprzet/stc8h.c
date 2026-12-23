/* Rozdział 50.3: warstwa sprzętowa termostatu – STC8H8K64U.
     czujnik:  P1.0 (ADC0), przetwornik 12-bitowy, odniesienie = zasilanie 5 V
     grzałka:  P1.4 (PWM3P), moduł PWMA, kanał 3: 24 MHz / 24 / 1000 = 1 kHz
   Port P2 zajmuje linijka diod zestawu, Timer 0 – przerwanie 1 ms. */
#include "stc8h.h"
#include "sprzet.h"
#include "przeliczenia.h"
#include "adc.h"                        /* rozdział 36.9: adc_init, adc_czytaj */

#define PWM_OKRES   1000U
#define PIN_GRZALKI 0x10                /* P1.4 */

void sprzet_init(void)
{
    P1 &= ~PIN_GRZALKI;                 /* najpierw stan niski w zatrzasku (po resecie jest 1), */
    P1M1 &= ~PIN_GRZALKI;               /* dopiero potem wyjście przeciwsobne: M1 = 0, M0 = 1 */
    P1M0 |= PIN_GRZALKI;
    adc_init();                         /* włącza też dostęp do rejestrów rozszerzonych */
    PWMA_PS &= ~0x30;                   /* C3PS = 00: wyjście PWM3P na pinie P1.4 */
    PWMA_PSCRH = 0;
    PWMA_PSCRL = 24 - 1;                /* 24 MHz / 24 = 1 MHz */
    PWMA_ARRH = (uint8_t)((PWM_OKRES - 1U) >> 8);
    PWMA_ARRL = (uint8_t)(PWM_OKRES - 1U);
    PWMA_CCR3H = 0;                     /* wypełnienie 0: grzałka wyłączona */
    PWMA_CCR3L = 0;
    PWMA_CCER2 = 0x00;                  /* kanał wyłączony na czas zmiany trybu */
    PWMA_CCMR3 = 0x68;                  /* OC3M = 110: PWM w trybie 1; OC3PE: nastawa buforowana */
    PWMA_CCER2 = 0x01;                  /* CC3E: kanał 3 włączony, stan aktywny wysoki */
    PWMA_ENO |= 0x10;                   /* ENO3P: podłącz wyjście do pinu */
    PWMA_BKR = 0x80;                    /* MOE: główne zezwolenie wyjść */
    PWMA_CR1 = 0x81;                    /* ARPE: okres buforowany; CEN: start */
}

uint16_t sprzet_adc_q15(void)
{
    uint16_t kod = adc_czytaj(ADC_KANAL_WEJSCIE);

    return (kod == ADC_BLAD) ? SPRZET_ADC_BLAD : adc_na_q15(kod, ADC_BITY);
}

void sprzet_grzalka_q15(uint16_t moc)
{
    uint16_t nastawa = q15_na_nastawe(moc, PWM_OKRES);

    PWMA_CCR3H = (uint8_t)(nastawa >> 8);       /* najpierw starszy bajt (-> 32.7) */
    PWMA_CCR3L = (uint8_t)nastawa;
}
