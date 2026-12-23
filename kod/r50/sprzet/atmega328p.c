/* Rozdział 50.3: warstwa sprzętowa termostatu – ATmega328P.
     czujnik:  PC0 (ADC0), przetwornik 10-bitowy, odniesienie = AVCC 5 V
     grzałka:  PB2 (OC1B), Timer 1 w trybie 14 (Fast PWM, TOP = ICR1): 16 MHz / 8 / 2000 = 1 kHz
   Timer 0 zajmuje przerwanie 1 ms, piny PB0, PB1 i PD2-PD7 – linijka diod zestawu. */
#include <avr/io.h>
#include "sprzet.h"
#include "przeliczenia.h"
#include "adc.h"                        /* rozdział 36.10: adc_init, adc_czytaj */

#define PWM_OKRES   2000U

void sprzet_init(void)
{
    PORTB &= (uint8_t)~(1 << PORTB2);   /* stan pinu, gdy timer go nie prowadzi: niski */
    DDRB |= (1 << DDB2);                /* PB2 (OC1B) jako wyjście */
    adc_init();
    TCCR1A = (1 << WGM11);              /* tryb 14: WGM13:0 = 1110; wyjście jeszcze odłączone */
    TCCR1B = (1 << WGM13) | (1 << WGM12);
    ICR1 = PWM_OKRES - 1U;              /* TOP zapisujemy po wyborze trybu (-> 32.8) */
    OCR1B = 0;
    TCCR1B |= (1 << CS11);              /* preskaler 8: start */
}

uint16_t sprzet_adc_q15(void)
{
    uint16_t kod = adc_czytaj(ADC_KANAL_WEJSCIE);

    return (kod == ADC_BLAD) ? SPRZET_ADC_BLAD : adc_na_q15(kod, ADC_BITY);
}

void sprzet_grzalka_q15(uint16_t moc)
{
    uint16_t nastawa = q15_na_nastawe(moc, PWM_OKRES);

    if (nastawa == 0) {                 /* w trybie Fast PWM zero w OCR1B daje szpilkę, nie 0%: */
        TCCR1A &= (uint8_t)~(1 << COM1B1);      /* odłączamy pin od timera (-> 32.8) */
    } else {
        OCR1B = nastawa - 1U;           /* stan wysoki trwa OCR1B + 1 zliczeń */
        TCCR1A |= (1 << COM1B1);        /* COM1B = 10: wyzeruj przy zgodności, ustaw w zerze */
    }
}
